"""Checked dependent/refinement witnesses for boundary and native layouts.

A witness is issued only after validating actual values. This is useful at FFI
and resource boundaries; it is not a theorem prover for arbitrary programs.
"""
from __future__ import annotations

import ast
import hashlib
import json
import sys
from dataclasses import dataclass
from typing import Any, Mapping

MAX_USIZE = sys.maxsize
_PROOF = object()


class RefinementError(ValueError):
    """A dependent/refinement contract could not be established."""


@dataclass(frozen=True, slots=True, repr=False)
class RefinementWitness:
    contract_id: str
    contract_digest: str
    values_digest: str
    _proof: object

    def __post_init__(self) -> None:
        if self._proof is not _PROOF:
            raise TypeError("refinement witnesses are issued by a contract validator")


@dataclass(frozen=True, slots=True)
class RefinementContract:
    contract_id: str
    predicate: str
    max_expression_bytes: int = 1024
    max_depth: int = 32

    def __post_init__(self) -> None:
        if not isinstance(self.contract_id, str) or not self.contract_id or len(self.contract_id) > 128:
            raise RefinementError("contract ID must be non-empty and bounded")
        if not isinstance(self.predicate, str) or not self.predicate or len(self.predicate.encode("utf-8")) > self.max_expression_bytes:
            raise RefinementError("refinement predicate must be non-empty and bounded")
        tree = ast.parse(self.predicate, mode="eval")
        _validate_ast(tree, self.max_depth)

    @property
    def digest(self) -> str:
        payload = json.dumps(
            {"id": self.contract_id, "predicate": self.predicate},
            sort_keys=True, separators=(",", ":"),
        ).encode("utf-8")
        return hashlib.sha256(payload).hexdigest()

    def prove(self, values: Mapping[str, Any]) -> RefinementWitness:
        if not isinstance(values, Mapping) or len(values) > 64:
            raise RefinementError("refinement values must be a bounded mapping")
        if any(not isinstance(key, str) or not key.isidentifier() for key in values):
            raise RefinementError("refinement variable names must be identifiers")
        tree = ast.parse(self.predicate, mode="eval")
        try:
            result = _evaluate(tree.body, values)
        except (ArithmeticError, KeyError, TypeError, ValueError) as error:
            raise RefinementError(f"{self.contract_id} proof could not be evaluated") from error
        if result is not True:
            raise RefinementError(f"{self.contract_id} refinement is not satisfied")
        encoded = json.dumps(values, sort_keys=True, separators=(",", ":"), default=repr).encode("utf-8")
        return RefinementWitness(
            self.contract_id, self.digest, hashlib.sha256(encoded).hexdigest(), _PROOF
        )


def _validate_ast(node: ast.AST, max_depth: int, depth: int = 0) -> None:
    if depth > max_depth:
        raise RefinementError("refinement expression nesting limit exceeded")
    allowed = (
        ast.Expression, ast.BoolOp, ast.And, ast.Or, ast.UnaryOp, ast.Not,
        ast.USub, ast.UAdd, ast.BinOp, ast.Add, ast.Sub, ast.Mult, ast.Mod,
        ast.Compare, ast.Eq, ast.NotEq, ast.Lt, ast.LtE, ast.Gt, ast.GtE,
        ast.Name, ast.Load, ast.Constant, ast.Call,
    )
    if not isinstance(node, allowed):
        raise RefinementError(f"unsupported refinement expression node: {type(node).__name__}")
    if isinstance(node, ast.Call):
        if not isinstance(node.func, ast.Name) or node.func.id != "len" or len(node.args) != 1 or node.keywords:
            raise RefinementError("only len(value) is permitted in a refinement")
    for child in ast.iter_child_nodes(node):
        _validate_ast(child, max_depth, depth + 1)


def _evaluate(node: ast.AST, values: Mapping[str, Any]) -> Any:
    if isinstance(node, ast.Constant):
        if isinstance(node.value, bool) or not isinstance(node.value, (int, str)):
            raise RefinementError("only integer and text constants are permitted")
        return node.value
    if isinstance(node, ast.Name):
        if node.id not in values:
            raise KeyError(node.id)
        return values[node.id]
    if isinstance(node, ast.BoolOp):
        results = [_evaluate(value, values) for value in node.values]
        return all(results) if isinstance(node.op, ast.And) else any(results)
    if isinstance(node, ast.UnaryOp):
        value = _evaluate(node.operand, values)
        if isinstance(node.op, ast.Not): return not value
        return -value if isinstance(node.op, ast.USub) else +value
    if isinstance(node, ast.BinOp):
        left, right = _evaluate(node.left, values), _evaluate(node.right, values)
        if isinstance(node.op, ast.Add): return left + right
        if isinstance(node.op, ast.Sub): return left - right
        if isinstance(node.op, ast.Mult): return left * right
        if isinstance(node.op, ast.Mod): return left % right
    if isinstance(node, ast.Compare):
        left = _evaluate(node.left, values)
        for operation, comparator in zip(node.ops, node.comparators):
            right = _evaluate(comparator, values)
            accepted = (
                left == right if isinstance(operation, ast.Eq) else
                left != right if isinstance(operation, ast.NotEq) else
                left < right if isinstance(operation, ast.Lt) else
                left <= right if isinstance(operation, ast.LtE) else
                left > right if isinstance(operation, ast.Gt) else
                left >= right if isinstance(operation, ast.GtE) else False
            )
            if not accepted: return False
            left = right
        return True
    if isinstance(node, ast.Call):
        return len(_evaluate(node.args[0], values))
    raise RefinementError("unsupported refinement expression")


SLICE_CONTRACT = RefinementContract(
    "memory.slice.v1",
    f"0 <= offset and 0 <= length and offset <= {MAX_USIZE} and "
    f"length <= {MAX_USIZE} and offset + length <= {MAX_USIZE} and "
    "offset + length <= extent",
)


def prove_slice(offset: int, length: int, extent: int) -> RefinementWitness:
    for name, value in (("offset", offset), ("length", length), ("extent", extent)):
        if isinstance(value, bool) or not isinstance(value, int):
            raise RefinementError(f"{name} must be an integer")
    return SLICE_CONTRACT.prove({"offset": offset, "length": length, "extent": extent})
