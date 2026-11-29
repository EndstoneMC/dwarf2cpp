import logging
from pathlib import Path

import pytest

from dwarf2cpp.cli import main

CASES_DIR = Path(__file__).parent / "cases"
CONFIGS = ["linux-dwarf5", "android-dwarf4"]


def warnings(obj: Path, out: Path, caplog: pytest.LogCaptureFixture) -> list[str]:
    with caplog.at_level(logging.WARNING, logger="dwarf2cpp"):
        main.main([str(obj), "--base-dir", "/src", "-o", str(out), "--strict"], standalone_mode=False)
    return [record.getMessage().split(", first at DIE")[0] for record in caplog.records]


@pytest.mark.parametrize("config", CONFIGS)
def test_defaulted_members_of_a_class_passed_by_value_are_not_logged(
    config: str, tmp_path: Path, caplog: pytest.LogCaptureFixture
) -> None:
    assert warnings(CASES_DIR / "calling-convention" / f"{config}.o", tmp_path, caplog) == []


@pytest.mark.parametrize("config", CONFIGS)
def test_user_provided_members_of_a_class_template_passed_by_value_are_logged(
    config: str, tmp_path: Path, caplog: pytest.LogCaptureFixture
) -> None:
    assert warnings(CASES_DIR / "calling-convention-template" / f"{config}.o", tmp_path, caplog) == [
        f"Box<{argument}> is passed by value, but its class template declares a user-provided copy constructor "
        "and destructor, which passes it by reference"
        for argument in ["int", "long"]
    ]
