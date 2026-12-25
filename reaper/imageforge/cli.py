"""CLI for the Reaper ImageForge runtime."""
from __future__ import annotations
import argparse
import json
import sys
from .engine import ImageForge, ImageForgeError, ImageRequest
from .service import serve

def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="reaper-imageforge",
        description="Offline AI image generation for Reaper and connected projects")
    parser.add_argument("--models-dir", default="models/image")
    parser.add_argument("--output-dir", default="output/image")
    parser.add_argument("--device", choices=("auto", "cuda", "mps", "cpu"), default="auto")
    parser.add_argument("--low-vram", action="store_true")
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("models", help="list local models")
    generate = commands.add_parser("generate", help="generate from a JSON request file")
    generate.add_argument("request")
    service = commands.add_parser("serve", help="start the local HTTP service")
    service.add_argument("--host", default="127.0.0.1")
    service.add_argument("--port", type=int, default=8765)
    service.add_argument("--max-pending-jobs", type=int, default=4)
    return parser

def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    try:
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
    except (OSError, ValueError, ImageForgeError) as exc:
        print(f"reaper-imageforge: {exc}", file=sys.stderr)
        return 2

if __name__ == "__main__":
    raise SystemExit(main())
