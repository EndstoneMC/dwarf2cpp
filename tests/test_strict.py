import logging
from types import SimpleNamespace

import pytest

from dwarf2cpp.visitor import Visitor

PARENT = SimpleNamespace(tag="DW_TAG_structure_type", offset=0x20)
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


def test_unhandled_tag_is_logged_once(caplog: pytest.LogCaptureFixture) -> None:
    visitor = Visitor(None, "/src")
    with caplog.at_level(logging.WARNING, logger="dwarf2cpp"):
        visitor._unhandled_tag(PARENT, DIE)
        visitor._unhandled_tag(PARENT, DIE)

    assert [record.getMessage() for record in caplog.records] == [
        "Skipped unhandled child tag DW_TAG_member in DW_TAG_structure_type, first at DIE 0x2a"
    ]


def test_unhandled_tag_raises_when_strict() -> None:
    visitor = Visitor(None, "/src", strict=True)
    with pytest.raises(ValueError, match="Unhandled child tag DW_TAG_member in DW_TAG_structure_type at DIE 0x2a"):
        visitor._unhandled_tag(PARENT, DIE)
