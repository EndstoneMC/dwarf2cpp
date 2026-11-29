"""Rebuild the object files of the snapshot cases in tests/cases.

usage: python scripts/build_cases.py [case ...]

Compiles each case's case.cpp once per configuration with clang++ from $CLANG, or from PATH. With no
arguments every case is rebuilt. Each compile runs inside the case directory on a relative source path,
and -fdebug-compilation-dir=/src makes the DWARF read /src/case.cpp on every machine. A case with more
.cpp files beside case.cpp compiles all of them and links them with ld.lld -r into one object holding
one compile unit per source; --force-group-allocation resolves COMDAT groups as a final link does, so
the type units of -fdebug-types-section share one .debug_info section. A case with a flags.txt passes the
clang flags it lists to every compile.
"""

import os
import shutil
import subprocess
import sys
from pathlib import Path

CASES_DIR = Path(__file__).resolve().parent.parent / "tests" / "cases"

COMMON_FLAGS = ["-std=c++20", "-g", "-O2", "-c", "-fdebug-compilation-dir=/src"]
LINK_FLAGS = [flag for flag in COMMON_FLAGS if flag != "-c"] + [
    "-r",
    "-Wl,--force-group-allocation",
    "-nostdlib",
    "-fuse-ld=lld",
]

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
    sources = ["case.cpp", *sorted(p.name for p in case_dir.glob("*.cpp") if p.name != "case.cpp")]
    build_flags = COMMON_FLAGS if len(sources) == 1 else LINK_FLAGS
    extra_flags = (case_dir / "flags.txt").read_text().split() if (case_dir / "flags.txt").is_file() else []
    for config, flags in CONFIGS.items():
        command = [clang, *flags, *build_flags, *extra_flags, *sources, "-o", f"{config}.o"]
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
