"""Typed intermediate representation for Reaper Instruction Language."""
from __future__ import annotations

from dataclasses import dataclass, field
from typing import Optional


@dataclass(frozen=True)
class Parameter:
    name: str
    type_name: str


@dataclass
class Instruction:
    opcode: str
    result: Optional[str]
    args: tuple[str, ...]
    line: int


@dataclass
class BasicBlock:
    name: str
    instructions: list[Instruction] = field(default_factory=list)
    line: int = 0


@dataclass
class Function:
    name: str
    parameters: list[Parameter]
    return_type: str
    blocks: list[BasicBlock]
    external: bool = False
    line: int = 0


@dataclass
class Module:
    name: str
    functions: list[Function]
    source_path: str = "<memory>"
