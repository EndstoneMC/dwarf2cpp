from collections.abc import Iterator
from pathlib import Path

import pytest
from dwarf2cpp._dwarf import DWARFContext, DWARFDie

CASE_DIR = Path(__file__).parent / "cases" / "unsigned-constants"
CONFIGS = ["linux-dwarf5", "android-dwarf4"]
VALUES = [127, 128, 255, 32768, 2**32 - 1]


def dies(context: DWARFContext) -> dict[str, DWARFDie]:
    found = {}
    pending = [unit.unit_die for unit in context.compile_units]
    while pending:
        die = pending.pop()
        if die.tag != "DW_TAG_compile_unit":
            scope = die.parent.short_name if die.parent.tag == "DW_TAG_structure_type" else ""
            found.setdefault(f"{scope}::{die.short_name}" if scope else die.short_name, die)
        pending.extend(die.children)
    return found


@pytest.fixture(params=CONFIGS)
def case(request: pytest.FixtureRequest) -> Iterator[dict[str, DWARFDie]]:
    context = DWARFContext(str(CASE_DIR / f"{request.param}.o"))
    yield dies(context)


@pytest.mark.parametrize("value", VALUES)
def test_member_offset(case: dict[str, DWARFDie], value: int) -> None:
    assert case[f"Offsets::at_{value}"].find("DW_AT_data_member_location").as_unsigned_constant() == value


@pytest.mark.parametrize("value", VALUES)
def test_byte_size(case: dict[str, DWARFDie], value: int) -> None:
    assert case[f"Size{value}"].find("DW_AT_byte_size").as_unsigned_constant() == value


@pytest.mark.parametrize("value", VALUES)
def test_array_count(case: dict[str, DWARFDie], value: int) -> None:
    array = case[f"Size{value}::data"].find("DW_AT_type").as_referenced_die()
    (subrange,) = array.children
    assert subrange.find("DW_AT_count").as_unsigned_constant() == value


@pytest.mark.parametrize("value", VALUES)
def test_type_size(case: dict[str, DWARFDie], value: int) -> None:
    assert case[f"Size{value}"].get_type_size(8) == value
    assert case[f"Size{value}::data"].get_type_size(8) == value
    assert case[f"size_{value}"].find("DW_AT_type").as_referenced_die().get_type_size(4) == 4


def test_type_size_of_a_record_spanning_the_largest_offset(case: dict[str, DWARFDie]) -> None:
    assert case["Offsets"].get_type_size(8) == 2**32


def test_type_size_of_a_declaration_is_none(case: dict[str, DWARFDie]) -> None:
    assert case["Incomplete"].get_type_size(8) is None


def test_signed_constant_is_not_unsigned(case: dict[str, DWARFDie]) -> None:
    constant = case["Negative"].find("DW_AT_const_value")
    assert constant.as_constant() == -1
    with pytest.raises(ValueError):
        constant.as_unsigned_constant()


def test_string_is_not_unsigned(case: dict[str, DWARFDie]) -> None:
    with pytest.raises(ValueError):
        case["Negative"].find("DW_AT_name").as_unsigned_constant()
