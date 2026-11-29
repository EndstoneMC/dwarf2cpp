"""Read the attributes of a DIE into one record, each field with the reader its form needs.

A DIE with DW_AT_specification or DW_AT_abstract_origin holds only what differs from the DIE it refers
to, so the record takes the DIE's own attributes first and fills the rest from the DIEs it refers to.
"""

from collections.abc import Callable, Iterator
from dataclasses import dataclass, field, fields
from typing import Any

from ._dwarf import AccessAttribute, DWARFDie, DWARFFormValue, VirtualityAttribute


def _attribute(default: Any, read: Callable[[DWARFFormValue], Any], inherited: bool = True) -> Any:
    return field(default=default, metadata={"read": read, "inherited": inherited})


def flag(inherited: bool = True) -> Any:
    return _attribute(False, lambda value: bool(value.as_unsigned_constant()), inherited)


def unsigned(convert: Callable[[int], Any] = int) -> Any:
    return _attribute(None, lambda value: convert(value.as_unsigned_constant()))


def referenced() -> Any:
    return _attribute(None, lambda value: value.as_referenced_die())


def form() -> Any:
    return _attribute(None, lambda value: value)


@dataclass
class Attributes:
    accessibility: AccessAttribute | None = unsigned(AccessAttribute)
    alignment: int | None = unsigned()
    artificial: bool = flag()
    bit_size: int | None = unsigned()
    calling_convention: int | None = unsigned()
    const_value: DWARFFormValue | None = form()
    declaration: bool = flag(inherited=False)
    deleted: bool = flag()
    enum_class: bool = flag()
    explicit: bool = flag()
    export_symbols: bool = flag()
    external: bool = flag()
    import_: DWARFDie | None = referenced()
    noreturn: bool = flag()
    reference: bool = flag()
    rvalue_reference: bool = flag()
    type: DWARFDie | None = referenced()
    virtuality: VirtualityAttribute | None = unsigned(VirtualityAttribute)


FIELDS = {f"DW_AT_{f.name.rstrip('_')}": f for f in fields(Attributes)}


def referenced_dies(die: DWARFDie) -> Iterator[DWARFDie]:
    worklist, seen = [die], {(die.unit.is_type_unit, die.offset)}
    while worklist:
        die = worklist.pop()
        yield die
        for name in ("DW_AT_abstract_origin", "DW_AT_specification"):
            if (value := die.find(name)) and (target := value.as_referenced_die()):
                key = (target.unit.is_type_unit, target.offset)
                if key not in seen:
                    seen.add(key)
                    worklist.append(target)


def parse_attributes(die: DWARFDie) -> Attributes:
    values = {}
    for index, entry in enumerate(referenced_dies(die)):
        for attribute in entry.attributes:
            attribute_field = FIELDS.get(attribute.name)
            if attribute_field is None or attribute_field.name in values:
                continue
            if index == 0 or attribute_field.metadata["inherited"]:
                values[attribute_field.name] = attribute_field.metadata["read"](attribute.value)
    return Attributes(**values)
