"""CLI for the Reaper ImageForge runtime."""
from __future__ import annotations

import argparse
import json
import sys

from .engine import ImageForge, ImageForgeError, ImageRequest
from .hardware import inspect_hardware, recommend_setup
from .installer import ModelInstallError, install_models
from .service import serve


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="reaper-imageforge",
        description="Offline AI image generation for Reaper and connected projects",
    )
    parser.add_argument("--models-dir", default="models/image")
    parser.add_argument("--output-dir", default="output/image")
    parser.add_argument("--device", choices=("auto", "cuda", "mps", "cpu"), default="auto")
    parser.add_argument("--low-vram", action="store_true")
    commands = parser.add_subparsers(dest="command", required=True)

    commands.add_parser("models", help="list locally installed models")
    doctor = commands.add_parser("doctor", help="inspect hardware, memory and ImageForge readiness")
    doctor.add_argument("--json", action="store_true", dest="json_output")

    installer = commands.add_parser("install", help="download vetted local Diffusers models")
    installer.add_argument(
        "--preset",
        choices=("recommended", "anime", "cinematic", "full"),
        default="recommended",
    )
    installer.add_argument("--replace", action="store_true")

    generate = commands.add_parser("generate", help="generate from a JSON request file")
    generate.add_argument("request")

    service = commands.add_parser("serve", help="start the local HTTP service")
    service.add_argument("--host", default="127.0.0.1")
    service.add_argument("--port", type=int, default=8765)
    service.add_argument("--max-pending-jobs", type=int, default=4)
    return parser


def _print_doctor(models_dir: str, as_json: bool) -> None:
    report = inspect_hardware(models_dir)
    recommendation = recommend_setup(report)
    result = {"hardware": report.to_dict(), "imageforge": recommendation}
    if as_json:
        print(json.dumps(result, ensure_ascii=False, indent=2))
        return

    hardware = result["hardware"]
    print("Reaper ImageForge hardware check")
    print(f"System:       {hardware['system']}")
    print(f"CPU:          {hardware['cpu']} ({hardware['cpu_cores']} logical cores)")
    print(f"System RAM:   {hardware['ram_gib']} GiB")
    print(f"Accelerator:  {hardware['accelerator']}")
    print(f"GPU:          {hardware['gpu_name'] or 'not detected'}")
    print(f"GPU VRAM:     {hardware['vram_total_gib'] or 'n/a'} GiB total")
    print(f"Free disk:    {hardware['disk_free_gib']} GiB at model store")
    print(f"PyTorch:      {hardware['torch_version'] or 'not installed'}")
    print(f"Ready:        {'yes' if recommendation['can_install'] else 'no'}")
    print(f"Recommendation: {recommendation['reason']}")
    if recommendation["low_vram"]:
        print("Runtime hint: use --low-vram when starting ImageForge on this GPU.")
    print(f"PyTorch selector: {recommendation['pytorch_install_url']}")


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    try:
        if args.command == "doctor":
            _print_doctor(args.models_dir, args.json_output)
            return 0

        if args.command == "install":
            installed = install_models(args.models_dir, args.preset, args.replace)
            print(json.dumps({"installed_models": installed}, ensure_ascii=False, indent=2))
            return 0

        engine = ImageForge(args.models_dir, args.output_dir, args.device, args.low_vram)
        if args.command == "models":
            print(json.dumps(engine.list_models(), ensure_ascii=False, indent=2))
        elif args.command == "generate":
            with open(args.request, "r", encoding="utf-8") as handle:
                request = ImageRequest.from_payload(json.load(handle))
            print(json.dumps(engine.generate(request).to_dict(), ensure_ascii=False, indent=2))
        elif args.command == "serve":
            serve(engine, args.host, args.port, args.max_pending_jobs)
        return 0
    except (OSError, ValueError, ImageForgeError, ModelInstallError) as exc:
        print(f"reaper-imageforge: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
