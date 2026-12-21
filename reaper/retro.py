"""Typed Python host adapter for the native Reaper Retro ABI."""
from __future__ import annotations
import ctypes
import ctypes.util
import os
import sys
from dataclasses import dataclass
from pathlib import Path

ABI_VERSION = 1
CHIP8_WIDTH = 64
CHIP8_HEIGHT = 32
CHIP8_PIXELS = CHIP8_WIDTH * CHIP8_HEIGHT
CHIP8_MAX_ROM_SIZE = 4096 - 0x200

class RetroError(RuntimeError):
    """A native Retro ABI call failed or rejected input."""

class _RunReport(ctypes.Structure):
    _fields_ = [("abi_version", ctypes.c_uint32), ("instructions_executed", ctypes.c_uint32),
                ("last_opcode", ctypes.c_uint16), ("waiting_for_key", ctypes.c_uint8),
                ("halted", ctypes.c_uint8), ("fault", ctypes.c_uint8), ("reserved", ctypes.c_uint8 * 3)]

class _DebugInfo(ctypes.Structure):
    _fields_ = [("abi_version", ctypes.c_uint32), ("registers", ctypes.c_uint8 * 16),
                ("index_register", ctypes.c_uint16), ("program_counter", ctypes.c_uint16),
                ("stack_depth", ctypes.c_uint16), ("last_opcode", ctypes.c_uint16),
                ("delay_timer", ctypes.c_uint8), ("sound_timer", ctypes.c_uint8),
                ("waiting_for_key", ctypes.c_uint8), ("halted", ctypes.c_uint8),
                ("fault", ctypes.c_uint8), ("reserved", ctypes.c_uint8 * 3),
                ("total_instructions", ctypes.c_uint64)]

@dataclass(frozen=True)
class RetroRun:
    instructions: int
    opcode: int
    waiting_for_key: bool
    halted: bool
    fault: int

@dataclass(frozen=True)
class RetroDebug:
    registers: tuple[int, ...]
    index: int
    pc: int
    stack_depth: int
    opcode: int
    delay_timer: int
    sound_timer: int
    waiting_for_key: bool
    halted: bool
    fault: int
    total_instructions: int

SYSTEMS = (
    {"id":"chip8","name":"CHIP-8","state":"ready","detail":"Native C17 core · 64×32 · 16-key keypad"},
    {"id":"gameboy-dmg","name":"Nintendo Game Boy / DMG","state":"planned","detail":"LR35902 CPU, bus, timer, PPU, input and APU"},
    {"id":"gameboy-color","name":"Nintendo Game Boy Color","state":"planned","detail":"CGB banks, color video and double-speed profile"},
    {"id":"nes","name":"Nintendo Entertainment System / Famicom","state":"planned","detail":"2A03 CPU, PPU, APU and cartridge mappers"},
    {"id":"snes","name":"Super Nintendo / Super Famicom","state":"planned","detail":"65C816, PPU, SPC700/APU and coprocessors"},
    {"id":"sms","name":"Sega Master System","state":"planned","detail":"Z80, VDP, PSG and mapper profiles"},
    {"id":"megadrive","name":"Sega Mega Drive / Genesis","state":"planned","detail":"68000, Z80, VDP, YM2612 and PSG"},
    {"id":"atari2600","name":"Atari 2600","state":"planned","detail":"6507, TIA, RIOT and timed display"},
    {"id":"gba","name":"Nintendo Game Boy Advance","state":"planned","detail":"ARM7TDMI, memory bus, video, DMA and sound"},
    {"id":"arcade","name":"Arcade systems","state":"planned","detail":"Per-board CPU, video, sound, input and ROM manifests"},
    {"id":"dos","name":"MS-DOS / early PC games","state":"external","detail":"Explicit host runtime profile, not an in-process core"},
)

def _candidates() -> list[Path]:
    override = os.environ.get("REAPER_RETRO_LIBRARY", "").strip()
    found = [Path(override).expanduser()] if override else []
    root = Path(__file__).resolve().parent.parent
    if sys.platform == "win32":
        names = ("reaper_retro.dll", "libreaper_retro.dll")
    elif sys.platform == "darwin":
        names = ("libreaper_retro.dylib", "reaper_retro.dylib")
    else:
        names = ("libreaper_retro.so",)
    for folder in (root/"build", root/"build"/"Release", root/"build"/"Debug", root/"lib", Path(sys.prefix)/"lib"):
        found.extend(folder/name for name in names)
    located = ctypes.util.find_library("reaper_retro")
    if located:
        found.append(Path(located))
    return found

class RetroLibrary:
    """Loads the C ABI and rejects incompatible library versions."""
    def __init__(self, library_path: str | Path | None = None) -> None:
        candidates = [Path(library_path).expanduser()] if library_path else _candidates()
        errors: list[str] = []
        self._library: ctypes.CDLL | None = None
        for candidate in candidates:
            try:
                lib = ctypes.CDLL(str(candidate))
                self._bind(lib)
                version = int(lib.reaper_retro_abi_version())
                if version != ABI_VERSION:
                    raise RetroError(f"ABI mismatch: expected {ABI_VERSION}, got {version}")
                self._library, self.path = lib, str(candidate)
                break
            except (OSError, AttributeError, RetroError) as error:
                errors.append(f"{candidate}: {error}")
        if self._library is None:
            detail = "; ".join(errors[-3:]) if errors else "no native library candidate was found"
            raise RetroError(f"Reaper Retro native library unavailable. Build reaper_retro first. {detail}")

    @staticmethod
    def _bind(lib: ctypes.CDLL) -> None:
        signatures = {
            "reaper_retro_abi_version": ([], ctypes.c_uint32),
            "reaper_retro_create": ([ctypes.c_uint32], ctypes.c_void_p),
            "reaper_retro_destroy": ([ctypes.c_void_p], None),
            "reaper_retro_reset": ([ctypes.c_void_p, ctypes.c_uint32], ctypes.c_int),
            "reaper_retro_load_chip8": ([ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t], ctypes.c_int),
            "reaper_retro_run_cycles": ([ctypes.c_void_p, ctypes.c_uint32, ctypes.POINTER(_RunReport)], ctypes.c_int),
            "reaper_retro_step": ([ctypes.c_void_p, ctypes.POINTER(_RunReport)], ctypes.c_int),
            "reaper_retro_advance_timers": ([ctypes.c_void_p, ctypes.c_uint32], ctypes.c_int),
            "reaper_retro_set_key": ([ctypes.c_void_p, ctypes.c_uint8, ctypes.c_uint8], ctypes.c_int),
            "reaper_retro_copy_framebuffer": ([ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)], ctypes.c_int),
            "reaper_retro_copy_debug_info": ([ctypes.c_void_p, ctypes.POINTER(_DebugInfo)], ctypes.c_int),
            "reaper_retro_read_memory": ([ctypes.c_void_p, ctypes.c_uint16, ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)], ctypes.c_int),
            "reaper_retro_status_name": ([ctypes.c_int], ctypes.c_char_p),
        }
        for name, (arguments, result) in signatures.items():
            function = getattr(lib, name)
            function.argtypes, function.restype = arguments, result

    @property
    def native(self) -> ctypes.CDLL:
        assert self._library is not None
        return self._library

    def error_text(self, status: int) -> str:
        raw = self.native.reaper_retro_status_name(int(status))
        return raw.decode("utf-8", errors="replace") if raw else f"native status {status}"

    def create_session(self, seed: int = 0x4D595DF4) -> "RetroSession":
        pointer = self.native.reaper_retro_create(ctypes.c_uint32(seed & 0xFFFFFFFF))
        if not pointer:
            raise RetroError("native machine allocation failed")
        return RetroSession(self, pointer)

class RetroSession:
    """One deterministic CHIP-8 machine instance."""
    def __init__(self, library: RetroLibrary, pointer: int) -> None:
        self._library, self._machine = library, ctypes.c_void_p(pointer)
        self._closed = False
        self.rom_name: str | None = None

    def _open(self) -> None:
        if self._closed:
            raise RetroError("Retro session is closed")

    def _check(self, status: int) -> None:
        if int(status) != 0:
            raise RetroError(self._library.error_text(int(status)))

    def load_bytes(self, payload: bytes, name: str = "untitled.ch8") -> None:
        self._open()
        if not isinstance(payload, bytes):
            raise TypeError("ROM payload must be bytes")
        if not payload or len(payload) > CHIP8_MAX_ROM_SIZE or len(payload) & 1:
            raise RetroError(f"CHIP-8 ROM must be even and 1..{CHIP8_MAX_ROM_SIZE} bytes")
        data = (ctypes.c_uint8 * len(payload)).from_buffer_copy(payload)
        self._check(self._library.native.reaper_retro_load_chip8(self._machine, data, len(payload)))
        self.rom_name = name

    def load_file(self, path: str | Path) -> None:
        source = Path(path).expanduser()
        if source.suffix.casefold() not in {".ch8", ".c8"}:
            raise RetroError("This build runs CHIP-8 .ch8/.c8 images only")
        if source.is_symlink() or not source.is_file():
            raise RetroError("ROM path must be a regular, non-symlink file")
        size = source.stat().st_size
        if size <= 0 or size > CHIP8_MAX_ROM_SIZE:
            raise RetroError(f"ROM must be 1..{CHIP8_MAX_ROM_SIZE} bytes")
        self.load_bytes(source.read_bytes(), source.name)

    def run_cycles(self, cycles: int = 9) -> RetroRun:
        self._open()
        report = _RunReport()
        self._check(self._library.native.reaper_retro_run_cycles(self._machine, int(cycles), ctypes.byref(report)))
        return RetroRun(report.instructions_executed, report.last_opcode, bool(report.waiting_for_key), bool(report.halted), report.fault)

    def step(self) -> RetroRun:
        self._open()
        report = _RunReport()
        self._check(self._library.native.reaper_retro_step(self._machine, ctypes.byref(report)))
        return RetroRun(report.instructions_executed, report.last_opcode, bool(report.waiting_for_key), bool(report.halted), report.fault)

    def advance_timers(self, ticks: int = 1) -> None:
        self._open()
        self._check(self._library.native.reaper_retro_advance_timers(self._machine, int(ticks)))

    def set_key(self, key: int, pressed: bool) -> None:
        self._open()
        self._check(self._library.native.reaper_retro_set_key(self._machine, int(key), int(bool(pressed))))

    def framebuffer(self) -> bytes:
        self._open()
        pixels = (ctypes.c_uint8 * CHIP8_PIXELS)()
        written = ctypes.c_size_t()
        self._check(self._library.native.reaper_retro_copy_framebuffer(self._machine, pixels, CHIP8_PIXELS, ctypes.byref(written)))
        if written.value != CHIP8_PIXELS:
            raise RetroError("Framebuffer does not match the ABI dimension contract")
        return bytes(pixels)

    def debug_info(self) -> RetroDebug:
        self._open()
        info = _DebugInfo()
        self._check(self._library.native.reaper_retro_copy_debug_info(self._machine, ctypes.byref(info)))
        if info.abi_version != ABI_VERSION:
            raise RetroError("Debug structure ABI mismatch")
        return RetroDebug(tuple(info.registers), info.index_register, info.program_counter,
                          info.stack_depth, info.last_opcode, info.delay_timer, info.sound_timer,
                          bool(info.waiting_for_key), bool(info.halted), info.fault, info.total_instructions)

    def read_memory(self, address: int, size: int) -> bytes:
        self._open()
        if address < 0 or address > 0xFFFF or size < 0 or size > 4096:
            raise ValueError("Memory range outside inspection bounds")
        buffer = (ctypes.c_uint8 * max(size, 1))()
        written = ctypes.c_size_t()
        self._check(self._library.native.reaper_retro_read_memory(self._machine, address, buffer,
                          max(size, 1), size, ctypes.byref(written)))
        return bytes(buffer[:written.value])

    def reset(self, seed: int = 0x4D595DF4) -> None:
        self._open()
        self._check(self._library.native.reaper_retro_reset(self._machine, ctypes.c_uint32(seed & 0xFFFFFFFF)))
        self.rom_name = None

    def close(self) -> None:
        if not self._closed:
            self._library.native.reaper_retro_destroy(self._machine)
            self._machine, self._closed = ctypes.c_void_p(), True

    def __enter__(self) -> "RetroSession":
        self._open()
        return self

    def __exit__(self, exc_type: object, exc: object, traceback: object) -> None:
        self.close()
