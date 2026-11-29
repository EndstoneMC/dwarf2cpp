"""Rebuild the object files of the snapshot cases in tests/cases.

usage: python scripts/build_cases.py [case ...]

Compiles each case's case.cpp once per configuration with clang++ from $CLANG, or from PATH. With no
arguments every case is rebuilt. Each compile runs inside the case directory on a relative source path,
and -fdebug-compilation-dir=/src makes the DWARF read /src/case.cpp on every machine.
"""

import os
import shutil
import subprocess
import sys
from pathlib import Path

CASES_DIR = Path(__file__).resolve().parent.parent / "tests" / "cases"

COMMON_FLAGS = ["-std=c++20", "-g", "-O2", "-c", "-fdebug-compilation-dir=/src"]

CONFIGS = {
    "linux-dwarf5": ["--target=x86_64-linux-gnu", "-gdwarf-5"],
    "android-dwarf4": ["--target=aarch64-linux-android", "-gdwarf-4"],
}


def find_clang() -> str:
    clang = os.environ.get("CLANG") or shutil.which("clang++")
    if not clang:
        sys.exit("clang++ not found: set $CLANG or put clang++ on PATH")
    return clang


def build(clang: str, case_dir: Path) -> None:
    for config, flags in CONFIGS.items():
        command = [clang, *flags, *COMMON_FLAGS, "case.cpp", "-o", f"{config}.o"]
        print(f"{case_dir.name}: {config}.o")
        subprocess.run(command, cwd=case_dir, check=True)


def main() -> None:
    clang = find_clang()
    names = sys.argv[1:] or sorted(p.parent.name for p in CASES_DIR.glob("*/case.cpp"))
    for name in names:
        case_dir = CASES_DIR / name
        if not (case_dir / "case.cpp").is_file():
            sys.exit(f"no such case: {case_dir / 'case.cpp'}")
        build(clang, case_dir)


if __name__ == "__main__":
    main()
