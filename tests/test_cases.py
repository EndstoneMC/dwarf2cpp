import difflib
from pathlib import Path

import pytest

from dwarf2cpp.cli import main

CASES_DIR = Path(__file__).parent / "cases"
CASES = sorted(p.parent.name for p in CASES_DIR.glob("*/case.cpp"))
CONFIGS = ["linux-dwarf5", "android-dwarf4"]
BASE_DIR = "/src"


def run_dwarf2cpp(obj: Path, out: Path) -> str:
    try:
        main.main([str(obj), "--base-dir", BASE_DIR, "-o", str(out), "--strict"], standalone_mode=False)
    except Exception as e:
        message = f"{type(e).__name__}: {e}" if str(e) else type(e).__name__
        return "".join(f"// {line}\n" for line in message.splitlines())

    files = {p.relative_to(out).as_posix(): p.read_text(encoding="utf-8") for p in out.rglob("*") if p.is_file()}
    if list(files) == ["case.cpp"]:
        return files["case.cpp"]
    return "".join(f"// ---- {name}\n{text}" for name, text in sorted(files.items()))


@pytest.mark.parametrize("config", CONFIGS)
@pytest.mark.parametrize("case", CASES)
def test_case(case: str, config: str, tmp_path: Path, update: bool) -> None:
    obj = CASES_DIR / case / f"{config}.o"
    expected_file = CASES_DIR / case / f"{config}.h"
    assert obj.is_file(), f"{obj} is missing, run scripts/build_cases.py {case}"

    actual = run_dwarf2cpp(obj, tmp_path / "out")
    expected = expected_file.read_text(encoding="utf-8") if expected_file.is_file() else None

    if update:
        if actual != expected:
            expected_file.write_text(actual, encoding="utf-8", newline="\n")
        return

    if expected is None:
        pytest.fail(f"{expected_file} is missing, rerun with --update", pytrace=False)

    if actual != expected:
        diff = difflib.unified_diff(
            expected.splitlines(keepends=True),
            actual.splitlines(keepends=True),
            fromfile=f"{case}/{config}.h",
            tofile=f"{case}/{config}.h (dwarf2cpp)",
        )
        pytest.fail("".join(diff), pytrace=False)
