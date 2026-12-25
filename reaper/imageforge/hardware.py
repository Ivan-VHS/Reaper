"""Hardware inventory and conservative ImageForge resource recommendations."""
from __future__ import annotations

import os
import platform
import shutil
import subprocess
import sys
from dataclasses import asdict, dataclass
from pathlib import Path
from typing import Any

GIB = 1024 ** 3


@dataclass(frozen=True)
class HardwareReport:
    system: str
    machine: str
    cpu: str
    cpu_cores: int
    ram_bytes: int
    accelerator: str
    gpu_name: str | None
    vram_total_bytes: int | None
    vram_free_bytes: int | None
    torch_available: bool
    torch_version: str | None
    disk_free_bytes: int

    def to_dict(self) -> dict[str, Any]:
        result = asdict(self)
        result["ram_gib"] = round(self.ram_bytes / GIB, 1)
        result["vram_total_gib"] = (
            round(self.vram_total_bytes / GIB, 1) if self.vram_total_bytes is not None else None
        )
        result["vram_free_gib"] = (
            round(self.vram_free_bytes / GIB, 1) if self.vram_free_bytes is not None else None
        )
        result["disk_free_gib"] = round(self.disk_free_bytes / GIB, 1)
        return result


def _ram_bytes() -> int:
    if sys.platform == "win32":
        try:
            import ctypes

            class MemoryStatus(ctypes.Structure):
                _fields_ = [
                    ("length", ctypes.c_ulong),
                    ("memory_load", ctypes.c_ulong),
                    ("total_phys", ctypes.c_ulonglong),
                    ("avail_phys", ctypes.c_ulonglong),
                    ("total_page_file", ctypes.c_ulonglong),
                    ("avail_page_file", ctypes.c_ulonglong),
                    ("total_virtual", ctypes.c_ulonglong),
                    ("avail_virtual", ctypes.c_ulonglong),
                    ("avail_extended", ctypes.c_ulonglong),
                ]

            value = MemoryStatus()
            value.length = ctypes.sizeof(MemoryStatus)
            if ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(value)):
                return int(value.total_phys)
        except (AttributeError, OSError):
            pass
    if hasattr(os, "sysconf"):
        try:
            return int(os.sysconf("SC_PHYS_PAGES") * os.sysconf("SC_PAGE_SIZE"))
        except (OSError, ValueError):
            pass
    if sys.platform == "darwin":
        try:
            completed = subprocess.run(
                ["sysctl", "-n", "hw.memsize"],
                check=True, capture_output=True, text=True, timeout=3,
            )
            return int(completed.stdout.strip())
        except (OSError, ValueError, subprocess.SubprocessError):
            pass
    return 0


def _disk_free(path: str | Path) -> int:
    candidate = Path(path).expanduser()
    while not candidate.exists() and candidate != candidate.parent:
        candidate = candidate.parent
    try:
        return int(shutil.disk_usage(candidate).free)
    except OSError:
        return 0


def _nvidia_smi() -> tuple[str | None, int | None, int | None]:
    try:
        result = subprocess.run(
            [
                "nvidia-smi",
                "--query-gpu=name,memory.total,memory.free",
                "--format=csv,noheader,nounits",
            ],
            check=True, capture_output=True, text=True, timeout=5,
        )
        first = next(line for line in result.stdout.splitlines() if line.strip())
        name, total, free = (part.strip() for part in first.split(",", 2))
        return name, int(float(total) * 1024 ** 2), int(float(free) * 1024 ** 2)
    except (OSError, ValueError, StopIteration, subprocess.SubprocessError):
        return None, None, None


def inspect_hardware(models_dir: str | Path = "models/image") -> HardwareReport:
    ram = _ram_bytes()
    cpu = platform.processor() or platform.machine() or "unknown"
    torch_available = False
    torch_version: str | None = None
    accelerator = "CPU"
    gpu_name: str | None = None
    vram_total: int | None = None
    vram_free: int | None = None

    try:
        import torch

        torch_available = True
        torch_version = str(torch.__version__)
        if torch.cuda.is_available():
            props = torch.cuda.get_device_properties(0)
            gpu_name = str(props.name)
            vram_total = int(props.total_memory)
            try:
                free, total = torch.cuda.mem_get_info(0)
                vram_free = int(free)
                vram_total = max(vram_total, int(total))
            except (AttributeError, RuntimeError, TypeError):
                vram_free = None
            accelerator = "ROCm" if getattr(torch.version, "hip", None) else "CUDA"
        else:
            mps = getattr(getattr(torch, "backends", None), "mps", None)
            if mps is not None and mps.is_available():
                accelerator = "Apple MPS"
                gpu_name = platform.processor() or "Apple integrated GPU"
    except (ImportError, OSError):
        # A missing or broken accelerator runtime must not crash the hardware doctor.
        gpu_name, vram_total, vram_free = _nvidia_smi()
        if gpu_name:
            accelerator = "NVIDIA GPU (PyTorch missing)"

    return HardwareReport(
        system=platform.platform(),
        machine=platform.machine(),
        cpu=cpu,
        cpu_cores=os.cpu_count() or 0,
        ram_bytes=ram,
        accelerator=accelerator,
        gpu_name=gpu_name,
        vram_total_bytes=vram_total,
        vram_free_bytes=vram_free,
        torch_available=torch_available,
        torch_version=torch_version,
        disk_free_bytes=_disk_free(models_dir),
    )


def recommend_setup(report: HardwareReport) -> dict[str, Any]:
    """Return a conservative recommendation; these are operating heuristics, not guarantees."""
    ram_gib = report.ram_bytes / GIB
    disk_gib = report.disk_free_bytes / GIB
    vram_gib = (report.vram_total_bytes or 0) / GIB
    is_mps = report.accelerator == "Apple MPS"
    is_cuda = report.accelerator in {"CUDA", "ROCm"}
    supported_accelerator = is_cuda or is_mps

    if is_cuda:
        capable = vram_gib >= 8 and ram_gib >= 24
        low_vram = vram_gib < 12
        reason = (
            "CUDA/ROCm with at least 8 GiB VRAM and 24 GiB RAM is the minimum recommended SDXL workstation profile."
            if capable else
            "For the SDXL presets, target at least 8 GiB dedicated VRAM and 24 GiB system RAM."
        )
    elif is_mps:
        capable = ram_gib >= 32
        low_vram = False
        reason = (
            "Apple MPS uses shared system memory; 32 GiB RAM is the recommended minimum for this SDXL bundle."
            if capable else
            "For the SDXL presets on Apple MPS, target at least 32 GiB unified memory."
        )
    else:
        capable = False
        low_vram = False
        reason = "CPU-only inference is not recommended for this SDXL bundle; install a supported GPU/PyTorch backend first."

    required_disk_gib = 18
    disk_ok = disk_gib >= required_disk_gib
    can_install = capable and disk_ok and report.torch_available
    if not report.torch_available:
        reason += " PyTorch is not installed in this Python environment."
    if not disk_ok:
        reason += f" Keep at least {required_disk_gib} GiB free on the model storage volume."

    return {
        "recommended_preset": "full" if can_install else ("none" if not capable else "free-space-or-pytorch-needed"),
        "can_install": can_install,
        "low_vram": low_vram,
        "suggested_device": "auto",
        "recommended_resolution": "1024x1024",
        "recommended_batch": 1,
        "required_free_disk_gib": required_disk_gib,
        "reason": reason,
        "pytorch_install_url": "https://pytorch.org/get-started/locally/",
        "accelerator_detected": supported_accelerator,
    }
