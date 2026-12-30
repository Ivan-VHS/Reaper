from __future__ import annotations

import argparse
import importlib.util
import struct
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "targets" / "dak" / "systems_abi_v1.rpr"
ASSEMBLER_SCRIPT = ROOT / "scripts" / "dak_assemble.py"


def load_assembler_module():
    spec = importlib.util.spec_from_file_location("reaper_dak_assemble", ASSEMBLER_SCRIPT)
    if spec is None or spec.loader is None:
        raise RuntimeError("cannot load the DAK ELF assembler helper")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--compiler", required=True)
    parser.add_argument("--cc", required=True)
    args = parser.parse_args()

    with tempfile.TemporaryDirectory(prefix="reaper-dak-systems-") as temp_dir:
        temp = Path(temp_dir)
        assembly = temp / "systems-v1.s"
        obj = temp / "systems-v1.o"
        subprocess.run(
            [args.compiler, "--emit-asm", "--target", "dak-dabi64-v1", str(SOURCE), "-o", str(assembly)],
            cwd=ROOT,
            check=True,
            text=True,
            capture_output=True,
        )
        if not assembly.is_file() or assembly.stat().st_size == 0:
            raise RuntimeError("reaper-c did not produce the DAK target assembly")
        assembler = load_assembler_module()
        assembler.run([args.cc, "-c", str(assembly), "-o", str(obj)])
        raw = bytearray(obj.read_bytes())
        _, sections = assembler.read_elf_sections(raw)
        if raw[7] != 0:
            raise RuntimeError("unexpected EI_OSABI before DAK object finalization")
        if struct.unpack_from("<H", raw, 16)[0] != 1:
            raise RuntimeError("expected ELF ET_REL")
        if struct.unpack_from("<H", raw, 18)[0] != 62:
            raise RuntimeError("expected x86-64 ELF object")
        if ".note.dak.abi" not in sections:
            raise RuntimeError("missing .note.dak.abi in the assembly output")
        raw[7] = 0xD5
        obj.write_bytes(raw)
        verified = bytearray(obj.read_bytes())
        _, verified_sections = assembler.read_elf_sections(verified)
        if verified[7] != 0xD5 or ".note.dak.abi" not in verified_sections:
            raise RuntimeError("DAK ELF identity verification failed")
        print("native DAK systems target: ELF64 ET_REL / x86-64 / EI_OSABI=0xD5 / .note.dak.abi")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
