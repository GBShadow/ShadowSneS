#!/usr/bin/env python3
"""Compile and run host regression test suites using MinGW64/host g++."""
from __future__ import annotations

import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TESTS_DIR = ROOT / "tests"

SUITES = [
    "test_core_regressions.cpp",
    "test_io_audio_regressions.cpp",
    "test_psp_ui_regressions.cpp",
]


def main() -> int:
    ran = 0
    failed = 0
    for name in SUITES:
        src = TESTS_DIR / name
        if not src.exists():
            continue
        exe = TESTS_DIR / (src.stem + (".exe" if os.name == "nt" else ""))
        compile_cmd = [
            "g++",
            "-std=c++17",
            "-O2",
            "-Wall",
            "-Wextra",
            f"-I{ROOT}",
            str(src),
            "-o",
            str(exe),
        ]
        print(f"[build] {' '.join(compile_cmd)}")
        res = subprocess.run(compile_cmd, cwd=ROOT)
        if res.returncode != 0:
            failed += 1
            continue
        print(f"[run]   {exe}")
        res = subprocess.run([str(exe)], cwd=ROOT)
        ran += 1
        if res.returncode != 0:
            failed += 1

    if ran == 0 and failed == 0:
        print("No host test suites found.", file=sys.stderr)
        return 1

    print(f"Host test suites run: {ran}, failed: {failed}")
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
