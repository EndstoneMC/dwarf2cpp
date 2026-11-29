import logging
from types import SimpleNamespace

import pytest

from dwarf2cpp.visitor import Visitor

DIE = SimpleNamespace(tag="DW_TAG_member", offset=0x2A)


def test_unhandled_attribute_is_logged_once(caplog: pytest.LogCaptureFixture) -> None:
    visitor = Visitor(None, "/src")
    with caplog.at_level(logging.WARNING, logger="dwarf2cpp"):
        visitor._unhandled_attribute(DIE, "DW_AT_LLVM_new_thing")
        visitor._unhandled_attribute(DIE, "DW_AT_LLVM_new_thing")

    assert [record.getMessage() for record in caplog.records] == [
        "Skipped unhandled attribute DW_AT_LLVM_new_thing on DW_TAG_member, first at DIE 0x2a"
    ]


def test_unhandled_attribute_raises_when_strict() -> None:
    visitor = Visitor(None, "/src", strict=True)
    with pytest.raises(ValueError, match="Unhandled attribute DW_AT_LLVM_new_thing on DW_TAG_member at DIE 0x2a"):
        visitor._unhandled_attribute(DIE, "DW_AT_LLVM_new_thing")
