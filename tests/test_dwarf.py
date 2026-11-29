import gc
import weakref
from collections.abc import Iterator
from pathlib import Path

import pytest
from dwarf2cpp._dwarf import DWARFContext, DWARFDie, DWARFTypePrinter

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


def test_signed_constant_is_not_unsigned(case: dict[str, DWARFDie]) -> None:
    constant = case["Negative"].find("DW_AT_const_value")
    assert constant.as_constant() == -1
    with pytest.raises(ValueError):
        constant.as_unsigned_constant()


def test_string_is_not_unsigned(case: dict[str, DWARFDie]) -> None:
    with pytest.raises(ValueError):
        case["Negative"].find("DW_AT_name").as_unsigned_constant()


@pytest.mark.parametrize(("config", "version"), [("linux-dwarf5", 5), ("android-dwarf4", 4)])
def test_unit_version(config: str, version: int) -> None:
    context = DWARFContext(str(CASE_DIR.parent / "type-units" / f"{config}.o"))
    units = [*context.info_section_units, *context.types_section_units]
    assert any(unit.is_type_unit for unit in units)
    assert {unit.version for unit in units} == {version}


@pytest.fixture(params=CONFIGS)
def closure(request: pytest.FixtureRequest) -> Iterator[tuple[DWARFDie, DWARFDie, DWARFDie]]:
    context = DWARFContext(str(CASE_DIR.parent / "lambda-closures" / f"{request.param}.o"))
    (unit,) = context.compile_units
    holder = next(d for d in unit.unit_die.children if d.short_name == "Holder")
    (closure,) = [c for c in holder.children if c.tag == "DW_TAG_class_type"]
    call = next(c for c in closure.children if c.short_name == "operator()")
    this = next(p for p in call.children if p.find("DW_AT_artificial")).find("DW_AT_type").as_referenced_die()
    yield holder, closure, this


def printed(die: DWARFDie, **kwargs: object) -> str:
    printer = DWARFTypePrinter(**kwargs)
    printer.append_qualified_name(die)
    return str(printer)


def test_unnamed_type_without_a_callable(closure: tuple[DWARFDie, DWARFDie, DWARFDie]) -> None:
    _, _, this = closure
    assert printed(this) == "const Holder::class  *"
    assert printed(this, name_unnamed=None) == "const Holder::class  *"


def test_callable_names_an_unnamed_type(closure: tuple[DWARFDie, DWARFDie, DWARFDie]) -> None:
    _, unnamed, this = closure
    seen = []
    assert printed(this, name_unnamed=lambda die: seen.append(die) or "(lambda)") == "const Holder::(lambda) *"
    assert seen == [unnamed]


def test_callable_returning_none_keeps_the_tag(closure: tuple[DWARFDie, DWARFDie, DWARFDie]) -> None:
    _, _, this = closure
    assert printed(this, name_unnamed=lambda die: None) == "const Holder::class  *"


def test_callable_result_prints_as_is(closure: tuple[DWARFDie, DWARFDie, DWARFDie]) -> None:
    _, _, this = closure
    assert printed(this, name_unnamed=lambda die: "\x01") == "const Holder::\x01 *"
    assert printed(this, name_unnamed=lambda die: "a\x00b") == "const Holder::a\x00b *"


def test_callable_is_not_called_for_a_named_type(closure: tuple[DWARFDie, DWARFDie, DWARFDie]) -> None:
    holder, _, _ = closure
    assert printed(holder, name_unnamed=lambda die: 1 / 0) == "Holder"


def test_callable_names_an_unnamed_scope(closure: tuple[DWARFDie, DWARFDie, DWARFDie]) -> None:
    _, unnamed, _ = closure
    printer = DWARFTypePrinter(name_unnamed=lambda die: "(lambda)")
    printer.append_scopes(unnamed)
    assert str(printer) == "Holder::(lambda)::"


def test_callable_exception_propagates(closure: tuple[DWARFDie, DWARFDie, DWARFDie]) -> None:
    _, _, this = closure
    with pytest.raises(ZeroDivisionError):
        printed(this, name_unnamed=lambda die: 1 / 0)


class Owner:
    printer: DWARFTypePrinter


def printer_cycle(this: DWARFDie) -> weakref.ref[Owner]:
    owner = Owner()
    owner.printer = DWARFTypePrinter(name_unnamed=lambda die: type(owner).__name__)
    owner.printer.append_qualified_name(this)
    assert str(owner.printer) == "const Holder::Owner *"
    return weakref.ref(owner)


def test_printer_and_callable_cycle_is_collected(closure: tuple[DWARFDie, DWARFDie, DWARFDie]) -> None:
    _, _, this = closure
    owner = printer_cycle(this)
    gc.collect()
    assert owner() is None
