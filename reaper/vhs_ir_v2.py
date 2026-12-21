"""Verified, bounded execution for the initial VHS-IR v2 scalar/CFG profile."""
from __future__ import annotations

from dataclasses import dataclass
import time
from typing import Any, Iterable, Mapping

OPS = {"const.int", "const.bool", "value.copy", "arith.add.checked"}
EFFECTS = {
    "panic", "filesystem.read", "filesystem.write", "database.read",
    "database.write", "database.transaction", "process.spawn",
    "network.connect", "clock.read", "entropy.read", "hardware.read",
    "hardware.write", "memory.unsafe", "ffi.unsafe", "audio.offline",
    "audio.realtime",
}
MEMORY_MODELS = {
    "value", "affine", "borrow-checked", "arc", "tracing-gc",
    "region", "manual", "mixed", "opaque-foreign",
}
OWNERSHIP = {"trivial", "owned", "borrowed", "shared", "weak", "raw", "target-defined"}


class VHSIRDiagnostic(ValueError):
    """Stable verifier diagnostic."""

    def __init__(self, code: str, message: str):
        super().__init__(message)
        self.code = code
        self.message = message


class VHSIRExecutionError(RuntimeError):
    """Stable reference execution diagnostic."""

    def __init__(self, code: str, message: str):
        super().__init__(message)
        self.code = code
        self.message = message


@dataclass(frozen=True, slots=True)
class VerificationReport:
    module_id: str
    function_count: int
    block_count: int
    instruction_count: int
    supported_opcodes: tuple[str, ...]


@dataclass(frozen=True, slots=True)
class ExecutionResult:
    value: Any
    function_id: str
    steps: int
    elapsed_ms: float


def _fail(code: str, message: str) -> None:
    raise VHSIRDiagnostic(code, message)


def _object(value: Any, where: str) -> Mapping[str, Any]:
    if not isinstance(value, Mapping):
        _fail("VHS-IR-E0001", f"{where} must be an object")
    return value


def _array(value: Any, where: str) -> list:
    if not isinstance(value, list):
        _fail("VHS-IR-E0002", f"{where} must be an array")
    return value


def _text(value: Any, where: str) -> str:
    if not isinstance(value, str) or not value:
        _fail("VHS-IR-E0003", f"{where} must be non-empty text")
    return value


def _set(value: Any, where: str) -> set[str]:
    items = _array(value, where)
    if any(not isinstance(x, str) or not x for x in items) or len(items) != len(set(items)):
        _fail("VHS-IR-E0004", f"{where} must contain unique strings")
    return set(items)


def _integer_bounds(type_record: Mapping[str, Any]) -> tuple[int, int]:
    width, signed = type_record.get("width"), type_record.get("signed")
    if type_record.get("kind") != "integer" or type(width) is not int or not 1 <= width <= 128 or type(signed) is not bool:
        _fail("VHS-IR-E0101", "invalid fixed-width integer type")
    return (-(1 << (width - 1)), (1 << (width - 1)) - 1) if signed else (0, (1 << width) - 1)


def _check_runtime_type(value: Any, type_record: Mapping[str, Any], where: str) -> None:
    kind = type_record.get("kind")
    if kind == "integer":
        low, high = _integer_bounds(type_record)
        if type(value) is not int or not low <= value <= high:
            raise VHSIRExecutionError("VHS-XR0101", f"{where}: integer type/range mismatch")
    elif kind == "boolean" and type(value) is not bool:
        raise VHSIRExecutionError("VHS-XR0102", f"{where}: expected boolean")
    elif kind == "unit" and value is not None:
        raise VHSIRExecutionError("VHS-XR0103", f"{where}: expected unit")


def verify_module(module: Mapping[str, Any]) -> VerificationReport:
    """Verify the conservative executable VHS-IR v2 profile."""
    m = _object(module, "module")
    if m.get("schema") != "vhs.ir.v2" or m.get("version") != "2.0.0":
        _fail("VHS-IR-E0005", "unsupported VHS-IR schema/version")
    module_id = _text(m.get("module_id"), "module_id")
    origin = _object(m.get("origin"), "origin")
    for key in ("language_id", "language_version", "adapter_id", "adapter_version"):
        _text(origin.get(key), f"origin.{key}")
    digest = origin.get("source_digest")
    if not isinstance(digest, str) or len(digest) != 64 or any(c not in "0123456789abcdef" for c in digest):
        _fail("VHS-IR-E0006", "invalid module source digest")

    sources: dict[str, Mapping[str, Any]] = {}
    for source in _array(m.get("source_maps"), "source_maps"):
        source = _object(source, "source map")
        source_id = _text(source.get("source_id"), "source_id")
        if (source_id in sources or source.get("encoding") != "utf8-byte-half-open-v1"
                or source.get("source_digest") != digest
                or type(source.get("byte_length")) is not int
                or source["byte_length"] < 0):
            _fail("VHS-IR-E0201", "invalid source map")
        sources[source_id] = source
    if not sources:
        _fail("VHS-IR-E0202", "module needs source maps")

    def check_span(span_value: Any) -> None:
        span = _object(span_value, "source span")
        source_id = span.get("source_id")
        start, end = span.get("start_byte"), span.get("end_byte")
        if (source_id not in sources or type(start) is not int or type(end) is not int
                or start < 0 or end < start or end > sources[source_id]["byte_length"]):
            _fail("VHS-IR-E0203", "source span is out of bounds")

    effects = _set(m.get("declared_effects"), "declared_effects")
    _set(m.get("requested_capabilities"), "requested_capabilities")
    if effects - EFFECTS:
        _fail("VHS-IR-E0204", "unknown declared effect")
    budget = _object(m.get("budget"), "budget")
    bounds = {
        "source_bytes": 1, "memory_bytes": 0, "steps": 1,
        "recursion_depth": 0, "wall_time_ms": 1,
        "output_bytes": 0, "open_handles": 0,
    }
    for key, minimum in bounds.items():
        if type(budget.get(key)) is not int or budget[key] < minimum:
            _fail("VHS-IR-E0205", f"invalid budget.{key}")
    if sum(s["byte_length"] for s in sources.values()) > budget["source_bytes"]:
        _fail("VHS-IR-E0206", "source byte budget exceeded")

    types: dict[str, Mapping[str, Any]] = {}
    for record in _array(m.get("types"), "types"):
        record = _object(record, "type")
        type_id = _text(record.get("id"), "type.id")
        if type_id in types or record.get("ownership_model") not in MEMORY_MODELS:
            _fail("VHS-IR-E0301", "duplicate type or invalid memory model")
        if record.get("kind") == "integer":
            _integer_bounds(record)
        types[type_id] = record
    if not types:
        _fail("VHS-IR-E0302", "empty type table")

    functions: dict[str, Mapping[str, Any]] = {}
    blocks_total = instructions_total = 0
    for function in _array(m.get("functions"), "functions"):
        function = _object(function, "function")
        function_id = _text(function.get("id"), "function.id")
        if function_id in functions or function.get("result_type") not in types:
            _fail("VHS-IR-E0303", "duplicate function or unknown result type")
        if function.get("memory_model") not in MEMORY_MODELS:
            _fail("VHS-IR-E0303", "invalid function memory model")
        function_effects = _set(function.get("effects"), "function.effects")
        if function_effects - effects:
            _fail("VHS-IR-E0304", "function effects exceed module declarations")

        blocks: dict[str, Mapping[str, Any]] = {}
        for block in _array(function.get("blocks"), "blocks"):
            block = _object(block, "block")
            block_id = _text(block.get("id"), "block.id")
            if block_id in blocks:
                _fail("VHS-IR-E0305", "duplicate block")
            blocks[block_id] = block
        entry = _text(function.get("entry_block"), "entry_block")
        if entry not in blocks:
            _fail("VHS-IR-E0306", "missing function entry block")

        definitions: dict[str, tuple[str, int]] = {}
        value_types: dict[str, str] = {}
        value_owners: dict[str, str] = {}
        instruction_ids: set[str] = set()
        successors = {block_id: set() for block_id in blocks}
        predecessors = {block_id: set() for block_id in blocks}
        edges: list[tuple[str, str, list[str]]] = []

        def define(record: Any, block_id: str, index: int) -> None:
            record = _object(record, "value")
            value_id = _text(record.get("id"), "value.id")
            type_id = record.get("type_id")
            owner = record.get("ownership")
            if value_id in definitions or type_id not in types or owner not in OWNERSHIP:
                _fail("VHS-IR-E0307", f"invalid value {value_id}")
            definitions[value_id] = (block_id, index)
            value_types[value_id] = type_id
            value_owners[value_id] = owner

        for index, parameter in enumerate(_array(function.get("parameters"), "parameters")):
            define(parameter, entry, -index - 1)

        for block_id, block in blocks.items():
            for index, parameter in enumerate(_array(block.get("parameters"), "block parameters")):
                define(parameter, block_id, -index - 1)
            for index, instruction in enumerate(_array(block.get("instructions"), "instructions")):
                instruction = _object(instruction, "instruction")
                instruction_id = _text(instruction.get("id"), "instruction.id")
                opcode = _text(instruction.get("opcode"), "opcode")
                if instruction_id in instruction_ids or opcode not in OPS:
                    _fail("VHS-IR-E0308", f"duplicate instruction or unsupported opcode {opcode}")
                instruction_ids.add(instruction_id)
                instruction_effects = _set(instruction.get("effects"), "instruction effects")
                if instruction_effects - effects or instruction_effects - function_effects:
                    _fail("VHS-IR-E0309", "instruction effects exceed declarations")
                if opcode == "arith.add.checked" and "panic" not in instruction_effects:
                    _fail("VHS-IR-E0310", "checked addition must declare panic")
                check_span(instruction.get("source_span"))
                _array(instruction.get("operands"), "operands")
                if instruction.get("result") is None:
                    _fail("VHS-IR-E0311", "initial executable subset requires instruction results")
                define(instruction["result"], block_id, index)

            terminator = _object(block.get("terminator"), "terminator")
            kind = terminator.get("kind")
            if kind not in {"return", "branch", "conditional_branch", "unreachable"}:
                _fail("VHS-IR-E0312", "unsupported terminator")
            check_span(terminator.get("source_span"))
            _array(terminator.get("operands"), "terminator operands")
            term_edges = _array(terminator.get("successors"), "successors")
            expected_edges = {"return": 0, "branch": 1, "conditional_branch": 2, "unreachable": 0}[kind]
            if len(term_edges) != expected_edges:
                _fail("VHS-IR-E0313", "wrong successor count")
            for edge in term_edges:
                edge = _object(edge, "edge")
                destination = _text(edge.get("block_id"), "edge target")
                if destination not in blocks:
                    _fail("VHS-IR-E0314", "edge targets missing block")
                arguments = _array(edge.get("arguments"), "edge arguments")
                successors[block_id].add(destination)
                predecessors[destination].add(block_id)
                edges.append((block_id, destination, arguments))

        reachable: set[str] = set()
        pending = [entry]
        while pending:
            current = pending.pop()
            if current not in reachable:
                reachable.add(current)
                pending.extend(successors[current] - reachable)
        if reachable != set(blocks):
            _fail("VHS-IR-E0315", "unreachable basic block")

        dominators = {b: ({entry} if b == entry else set(reachable)) for b in blocks}
        changed = True
        while changed:
            changed = False
            for block_id in reachable - {entry}:
                if not predecessors[block_id]:
                    _fail("VHS-IR-E0316", "reachable block has no predecessor")
                updated = set.intersection(*(dominators[p] for p in predecessors[block_id])) | {block_id}
                if updated != dominators[block_id]:
                    dominators[block_id] = updated
                    changed = True

        def use(value_id: Any, block_id: str, index: int) -> str:
            if value_id not in definitions:
                _fail("VHS-IR-E0317", f"undefined value {value_id}")
            definition_block, definition_index = definitions[value_id]
            if ((definition_block == block_id and definition_index >= index)
                    or (definition_block != block_id and definition_block not in dominators[block_id])):
                _fail("VHS-IR-E0318", f"value {value_id} does not dominate use")
            return value_types[value_id]

        for block_id, block in blocks.items():
            for index, instruction in enumerate(block["instructions"]):
                opcode, operands = instruction["opcode"], instruction["operands"]
                operand_types = [use(value, block_id, index) for value in operands]
                result = instruction["result"]
                result_type, result_id = result["type_id"], result["id"]
                if opcode == "const.int":
                    low, high = _integer_bounds(types[result_type])
                    value = instruction.get("attrs", {}).get("value")
                    if (operands or type(value) is not int or not low <= value <= high
                            or value_owners[result_id] != "trivial"
                            or types[result_type]["ownership_model"] != "value"):
                        _fail("VHS-IR-E0319", "invalid integer constant")
                elif opcode == "const.bool":
                    if (operands or types[result_type]["kind"] != "boolean"
                            or type(instruction.get("attrs", {}).get("value")) is not bool):
                        _fail("VHS-IR-E0320", "invalid boolean constant")
                elif opcode == "value.copy":
                    if (len(operand_types) != 1 or operand_types[0] != result_type
                            or value_owners[operands[0]] != "trivial"
                            or value_owners[result_id] != "trivial"
                            or types[result_type]["ownership_model"] != "value"):
                        _fail("VHS-IR-E0321", "copy requires a trivial value of matching type")
                elif opcode == "arith.add.checked":
                    if (len(operand_types) != 2 or operand_types[0] != operand_types[1]
                            or operand_types[0] != result_type or types[result_type]["kind"] != "integer"
                            or any(value_owners[v] != "trivial" for v in operands + [result_id])):
                        _fail("VHS-IR-E0322", "checked add requires matching trivial integer values")

            terminator = block["terminator"]
            operands, kind = terminator["operands"], terminator["kind"]
            if kind == "return":
                if len(operands) > 1 or (operands and use(operands[0], block_id, len(block["instructions"])) != function["result_type"]):
                    _fail("VHS-IR-E0323", "return type mismatch")
                if not operands and types[function["result_type"]]["kind"] != "unit":
                    _fail("VHS-IR-E0324", "non-unit function must return a value")
            elif kind == "conditional_branch":
                if len(operands) != 1 or types[use(operands[0], block_id, len(block["instructions"]))]["kind"] != "boolean":
                    _fail("VHS-IR-E0325", "conditional branch requires a boolean")
            elif operands:
                _fail("VHS-IR-E0326", "branch has unexpected operands")

        for source_block, destination, arguments in edges:
            parameters = blocks[destination]["parameters"]
            if len(arguments) != len(parameters):
                _fail("VHS-IR-E0327", "block argument count mismatch")
            for argument, parameter in zip(arguments, parameters):
                if use(argument, source_block, len(blocks[source_block]["instructions"])) != parameter["type_id"]:
                    _fail("VHS-IR-E0328", "block argument type mismatch")

        functions[function_id] = function
        blocks_total += len(blocks)
        instructions_total += sum(len(b["instructions"]) for b in blocks.values())

    entry_points = _set(m.get("entry_points"), "entry_points")
    if not entry_points or entry_points - set(functions):
        _fail("VHS-IR-E0329", "unknown module entry point")
    return VerificationReport(module_id, len(functions), blocks_total, instructions_total, tuple(sorted(OPS)))


def execute_module(
    module: Mapping[str, Any], *, entry_point: str | None = None,
    arguments: Iterable[Any] = (), host_capabilities: Iterable[str] = (),
    max_steps: int | None = None, timeout_ms: int | None = None,
) -> ExecutionResult:
    """Execute the verified scalar/CFG subset with explicit host authority."""
    verify_module(module)
    missing = set(module["requested_capabilities"]) - set(host_capabilities)
    if missing:
        raise VHSIRExecutionError("VHS-XR0201", f"capabilities not granted: {', '.join(sorted(missing))}")
    function_id = entry_point or module["entry_points"][0]
    if function_id not in module["entry_points"]:
        raise VHSIRExecutionError("VHS-XR0202", "not a module entry point")
    function = next(f for f in module["functions"] if f["id"] == function_id)
    types = {t["id"]: t for t in module["types"]}
    if len(arguments) != len(function["parameters"]):
        raise VHSIRExecutionError("VHS-XR0203", "entry argument count mismatch")
    values: dict[str, Any] = {}
    for parameter, value in zip(function["parameters"], arguments):
        _check_runtime_type(value, types[parameter["type_id"]], parameter["id"])
        values[parameter["id"]] = value

    blocks = {b["id"]: b for b in function["blocks"]}
    current_block = function["entry_block"]
    incoming: list[Any] = []
    budget = module["budget"]
    step_limit = budget["steps"] if max_steps is None else min(max_steps, budget["steps"])
    timeout = budget["wall_time_ms"] if timeout_ms is None else min(timeout_ms, budget["wall_time_ms"])
    if type(step_limit) is not int or step_limit < 1 or type(timeout) is not int or timeout < 1:
        raise VHSIRExecutionError("VHS-XR0204", "invalid execution limit")
    start = time.monotonic()
    deadline = start + timeout / 1000
    steps = 0

    while True:
        block = blocks[current_block]
        parameters = block["parameters"]
        if len(incoming) != len(parameters):
            raise VHSIRExecutionError("VHS-XR0205", "block argument count mismatch")
        for parameter, value in zip(parameters, incoming):
            _check_runtime_type(value, types[parameter["type_id"]], parameter["id"])
            values[parameter["id"]] = value
        incoming = []

        for instruction in block["instructions"]:
            steps += 1
            if steps > step_limit:
                raise VHSIRExecutionError("VHS-XR0206", "step budget exceeded")
            if time.monotonic() > deadline:
                raise VHSIRExecutionError("VHS-XR0207", "wall-time budget exceeded")
            opcode, operands = instruction["opcode"], instruction["operands"]
            result = instruction["result"]
            if opcode in {"const.int", "const.bool"}:
                value = instruction["attrs"]["value"]
            elif opcode == "value.copy":
                value = values[operands[0]]
            elif opcode == "arith.add.checked":
                value = values[operands[0]] + values[operands[1]]
                low, high = _integer_bounds(types[result["type_id"]])
                if not low <= value <= high:
                    raise VHSIRExecutionError("VHS-XR0301", "checked integer addition overflow")
            else:
                raise VHSIRExecutionError("VHS-XR0302", f"unsupported opcode {opcode}")
            _check_runtime_type(value, types[result["type_id"]], result["id"])
            values[result["id"]] = value

        steps += 1
        if steps > step_limit:
            raise VHSIRExecutionError("VHS-XR0206", "step budget exceeded")
        if time.monotonic() > deadline:
            raise VHSIRExecutionError("VHS-XR0207", "wall-time budget exceeded")
        terminator = block["terminator"]
        kind, operands = terminator["kind"], terminator["operands"]
        if kind == "return":
            value = values[operands[0]] if operands else None
            _check_runtime_type(value, types[function["result_type"]], "return")
            return ExecutionResult(value, function_id, steps, (time.monotonic() - start) * 1000)
        if kind == "unreachable":
            raise VHSIRExecutionError("VHS-XR0303", "unreachable terminator reached")
        if kind == "branch":
            edge = terminator["successors"][0]
        elif kind == "conditional_branch":
            edge = terminator["successors"][0 if values[operands[0]] else 1]
        else:
            raise VHSIRExecutionError("VHS-XR0304", f"unsupported terminator {kind}")
        incoming = [values[value_id] for value_id in edge["arguments"]]
        current_block = edge["block_id"]
