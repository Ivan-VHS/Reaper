#!/usr/bin/env python3
"""Compatibility entry point for the canonical packaged Beelzebul scanner.

The implementation lives in :mod:`reaper.security.beelzebul`. Keep this
module as a stable import surface for existing repository tooling.
"""
from __future__ import annotations

import ast
import hashlib
import json
import os
import re
import subprocess
import sys
from dataclasses import asdict, dataclass
from pathlib import Path
from typing import Any

REPOSITORY_ROOT = Path(__file__).resolve().parents[1]
if str(REPOSITORY_ROOT) not in sys.path:
    sys.path.insert(0, str(REPOSITORY_ROOT))

from reaper.security.beelzebul import (  # noqa: E402
    Finding,
    PolicyError,
    format_text,
    load_policy,
    main,
    scan_repository,
)

__all__ = [
    "Finding",
    "PolicyError",
    "format_text",
    "load_policy",
    "scan_repository",
]

if __name__ == "__main__":
    raise SystemExit(main())
