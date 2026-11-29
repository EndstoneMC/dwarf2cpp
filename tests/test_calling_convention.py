import logging
from pathlib import Path

import pytest

from dwarf2cpp.cli import main

CASE_DIR = Path(__file__).parent / "cases" / "calling-convention"


@pytest.mark.parametrize(
    ("config", "move_only"),
    [("linux-dwarf5", "move constructor"), ("android-dwarf4", "copy constructor and move constructor")],
)
def test_user_provided_members_of_a_class_passed_by_value_are_logged(
    config: str, move_only: str, tmp_path: Path, caplog: pytest.LogCaptureFixture
) -> None:
    obj = CASE_DIR / f"{config}.o"
    with caplog.at_level(logging.WARNING, logger="dwarf2cpp"):
        main.main([str(obj), "--base-dir", "/src", "-o", str(tmp_path), "--strict"], standalone_mode=False)

    assert [record.getMessage().split(", first at DIE")[0] for record in caplog.records] == [
        "Defaulted is passed by value, but the header declares a user-provided copy constructor, move constructor "
        "and destructor, which passes it by reference",
        f"MoveOnly is passed by value, but the header declares a user-provided {move_only}, "
        "which passes it by reference",
        "Handle is passed by value, but the header declares a user-provided move constructor and destructor, "
        "which passes it by reference",
        "Box<int> is passed by value, but the header declares a user-provided copy constructor, "
        "which passes it by reference",
    ]
