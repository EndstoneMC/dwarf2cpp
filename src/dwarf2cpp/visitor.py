import copy
import logging
import math
import ntpath
import posixpath
import struct
import typing
from collections import defaultdict
from decimal import Decimal, localcontext
from fractions import Fraction
from functools import partial
from typing import Any, Callable, Generator

from tqdm import tqdm

from . import generalize
from ._dwarf import (
    AccessAttribute,
    DWARFContext,
    DWARFDie,
    DWARFFormValue,
    DWARFTypePrinter,
    DWARFUnit,
    VirtualityAttribute,
    demangle_function_pattern,
)
from .attributes import Attributes, parse_attributes
from .models import (
    Attribute,
    Class,
    Enum,
    Function,
    ImportedDeclaration,
    ImportedModule,
    Namespace,
    Object,
    Parameter,
    ParameterKind,
    Struct,
    Template,
    TemplateParameter,
    TemplateParameterKind,
    TypeDef,
    Union,
    apply_pattern,
    merge_objects,
)
from .post_process import (
    ALIAS_TAGS,
    DW_CC_PASS_BY_VALUE,
    MARK,
    MODIFIER_TAGS,
    PARAMETER_TAGS,
    TypeNames,
    base_type,
    is_invented,
    mentioned,
    special_member,
    specialization_name,
    spelled_argument,
    template_name,
    unnamed_spellings,
    unqualified_name,
)

logger = logging.getLogger("dwarf2cpp")

DW_ATE_BOOLEAN = 0x02
DW_ATE_COMPLEX_FLOAT = 0x03
DW_ATE_FLOAT = 0x04
DW_ATE_SIGNED = 0x05
DW_ATE_SIGNED_CHAR = 0x06
DW_ATE_UNSIGNED_CHAR = 0x08
DW_ATE_UTF = 0x10
DW_ATE_LO_USER = 0x80
DW_OP_CONST4U = 0x0C
DW_OP_CONST8U = 0x0E
DW_OP_FORM_TLS_ADDRESS = 0x9B
DW_OP_GNU_PUSH_TLS_ADDRESS = 0xE0

DW_LANG_C_PLUS_PLUS = 0x04
DW_LANG_OBJC_PLUS_PLUS = 0x11
DW_LANG_C_PLUS_PLUS_03 = 0x19
DW_LANG_C_PLUS_PLUS_11 = 0x1A
DW_LANG_C_PLUS_PLUS_14 = 0x21
DW_LANG_C_PLUS_PLUS_17 = 0x2A
DW_LANG_C_PLUS_PLUS_20 = 0x2B
CPP_LANGUAGES = {
    DW_LANG_C_PLUS_PLUS,
    DW_LANG_OBJC_PLUS_PLUS,
    DW_LANG_C_PLUS_PLUS_03,
    DW_LANG_C_PLUS_PLUS_11,
    DW_LANG_C_PLUS_PLUS_14,
    DW_LANG_C_PLUS_PLUS_17,
    DW_LANG_C_PLUS_PLUS_20,
}

NAMESPACE_MEMBER_TAGS = {
    "DW_TAG_typedef",
    "DW_TAG_template_alias",
    "DW_TAG_class_type",
    "DW_TAG_enumeration_type",
    "DW_TAG_union_type",
    "DW_TAG_structure_type",
    "DW_TAG_variable",
    "DW_TAG_subprogram",
    "DW_TAG_imported_module",
    "DW_TAG_imported_declaration",
}

MEMBER_TAGS = NAMESPACE_MEMBER_TAGS | {"DW_TAG_member"}

RECORD_TAGS = {"DW_TAG_class_type", "DW_TAG_structure_type", "DW_TAG_union_type"}
TYPE_TAGS = RECORD_TAGS | {"DW_TAG_enumeration_type"}
RECORD_KINDS = {"DW_TAG_class_type": Class, "DW_TAG_structure_type": Struct, "DW_TAG_union_type": Union}
TAG_KEYWORDS = {
    "DW_TAG_class_type": "class",
    "DW_TAG_structure_type": "struct",
    "DW_TAG_union_type": "union",
    "DW_TAG_enumeration_type": "enum",
}
DECLARATOR_TAGS = MODIFIER_TAGS | {"DW_TAG_restrict_type", "DW_TAG_array_type"}
ENUM_BASES = {1: "char", 2: "short", 4: "int", 8: "long long", 16: "__int128"}

CHARACTER_PREFIXES = {
    (DW_ATE_SIGNED_CHAR, 1): "",
    (DW_ATE_UNSIGNED_CHAR, 1): "",
    (DW_ATE_UTF, 1): "u8",
    (DW_ATE_UTF, 2): "u",
    (DW_ATE_UTF, 4): "U",
}


def encoding(die: DWARFDie) -> int | None:
    attribute = base_type(die).find("DW_AT_encoding")
    return attribute.as_unsigned_constant() if attribute is not None else None


def byte_size(die: DWARFDie) -> int | None:
    attribute = base_type(die).find("DW_AT_byte_size")
    return attribute.as_unsigned_constant() if attribute is not None else None


def type_size(die: DWARFDie, pointer_size: int) -> int | None:
    die = die.resolve_type_unit_reference()
    if (size := die.find("DW_AT_byte_size")) is not None:
        return size.as_unsigned_constant()

    match die.tag:
        case "DW_TAG_pointer_type" | "DW_TAG_reference_type" | "DW_TAG_rvalue_reference_type":
            return pointer_size
        case "DW_TAG_ptr_to_member_type":
            pointee = die.find("DW_AT_type").as_referenced_die()
            return 2 * pointer_size if pointee.tag == "DW_TAG_subroutine_type" else pointer_size
        case "DW_TAG_array_type":
            size = type_size(die.find("DW_AT_type").as_referenced_die(), pointer_size)
            for subrange in die.children:
                if size is None or subrange.tag != "DW_TAG_subrange_type":
                    continue
                if (count := subrange.find("DW_AT_count")) is not None:
                    size *= count.as_unsigned_constant()
                elif (upper := subrange.find("DW_AT_upper_bound")) is not None:
                    lower = subrange.find("DW_AT_lower_bound")
                    size *= upper.as_constant() - (lower.as_constant() if lower is not None else 0) + 1
            return size

    ty = die.find("DW_AT_type")
    return type_size(ty.as_referenced_die(), pointer_size) if ty is not None else None


def bitfield_storage(die: DWARFDie) -> DWARFDie:
    die = base_type(die)
    if die.tag == "DW_TAG_enumeration_type" and (underlying := die.find("DW_AT_type")):
        die = base_type(underlying.as_referenced_die())
    return die


def unnamed_bitfield_widths(end: int, offset: int, width: int, unit: int) -> list[int]:
    if end % unit + width > unit:
        end += unit - end % unit
    if offset <= end:
        return []

    widths = []
    start = offset - offset % unit
    if end < start:
        aligned = end + (unit - end % unit) % unit
        widths = [unit] * ((start - aligned) // unit) or [0]
        end = start
    if end < offset:
        widths.append(offset - end)
    return widths


def unnamed_bitfields(record: DWARFDie, pointer_size: int) -> dict[int, tuple[DWARFDie, list[int]]]:
    padding = {}
    if record.tag == "DW_TAG_union_type":
        return padding

    end = None if any(child.tag == "DW_TAG_inheritance" for child in record.children) else 0
    for child in record.children:
        if child.tag != "DW_TAG_member":
            continue

        ty = child.find("DW_AT_type").as_referenced_die()
        if (bit_offset := child.find("DW_AT_data_bit_offset")) is not None:
            offset = bit_offset.as_unsigned_constant()
            width = child.find("DW_AT_bit_size").as_unsigned_constant()
            storage = bitfield_storage(ty)
            unit = 8 * (byte_size(storage) or 0)
            if end is not None and width <= unit and (widths := unnamed_bitfield_widths(end, offset, width, unit)):
                padding[child.offset] = (storage, widths)
            field_end = offset + width
        elif (location := child.find("DW_AT_data_member_location")) is not None:
            size = type_size(ty, pointer_size)
            field_end = 8 * (location.as_unsigned_constant() + size) if size is not None else None
        else:
            continue

        end = max(end, field_end) if end is not None and field_end is not None else field_end

    return padding


def is_empty(record: DWARFDie, empty_type: Callable[[DWARFDie], bool], pointer_size: int) -> bool:
    if record.tag not in {"DW_TAG_class_type", "DW_TAG_structure_type"} or record.find("DW_AT_byte_size") is None:
        return False

    members = set()
    for child in record.children:
        if child.tag == "DW_TAG_member" and (
            child.find("DW_AT_data_member_location") is not None or child.find("DW_AT_data_bit_offset") is not None
        ):
            if not empty_type(child.find("DW_AT_type").as_referenced_die()):
                return False
            members.add(child.offset)
        if child.tag == "DW_TAG_inheritance" and (
            child.find("DW_AT_virtuality") is not None or not empty_type(child.find("DW_AT_type").as_referenced_die())
        ):
            return False
    return members <= no_unique_address(record, empty_type, pointer_size)


def no_unique_address(record: DWARFDie, empty_type: Callable[[DWARFDie], bool], pointer_size: int) -> set[int]:
    overlapping = set()
    if record.tag == "DW_TAG_union_type":
        return overlapping

    placed = []
    for child in record.children:
        if child.tag != "DW_TAG_member":
            continue

        ty = child.find("DW_AT_type").as_referenced_die()
        if (bit_offset := child.find("DW_AT_data_bit_offset")) is not None:
            start = bit_offset.as_unsigned_constant()
        elif (location := child.find("DW_AT_data_member_location")) is not None:
            start = 8 * location.as_unsigned_constant()
        else:
            continue

        empty = empty_type(ty)
        for member, end, member_empty in placed:
            if start >= end:
                continue
            if empty:
                overlapping.add(child.offset)
            if member_empty or not empty:
                overlapping.add(member)
        if bit_offset is None and (size := type_size(ty, pointer_size)) is not None:
            placed.append((child.offset, start + 8 * size, empty))

    return overlapping


def align_to(value: int, alignment: int) -> int:
    return (value + alignment - 1) // alignment * alignment


def record_layout(
    record: DWARFDie, member_alignment: Callable[[DWARFDie], int | None], pointer_size: int
) -> tuple[int | None, bool]:
    if (size := record.find("DW_AT_byte_size")) is None:
        return None, False

    natural, misplaced, unexplained, end = 1, False, False, 0
    for child in record.children:
        if child.tag not in {"DW_TAG_member", "DW_TAG_inheritance"}:
            continue

        ty = child.find("DW_AT_type").as_referenced_die()
        if (bit_offset := child.find("DW_AT_data_bit_offset")) is not None:
            offset, width = bit_offset.as_unsigned_constant(), child.find("DW_AT_bit_size").as_unsigned_constant()
            unit = 8 * (byte_size(bitfield_storage(ty)) or 0)
            natural = max(natural, unit // 8)
            misplaced = misplaced or width <= unit and offset % unit + width > unit
            end = max(end, (offset + width + 7) // 8)
            continue

        if (location := child.find("DW_AT_data_member_location")) is None:
            continue

        required = child.find("DW_AT_alignment")
        required = required.as_unsigned_constant() if required is not None else None
        field_alignment = member_alignment(child) or 1
        natural = max(natural, field_alignment)
        if child.find("DW_AT_virtuality") is not None:
            continue

        offset = location.as_unsigned_constant()
        misplaced = misplaced or offset % field_alignment != 0
        unexplained = unexplained or offset > align_to(end, required or 1)
        end = max(end, offset + (type_size(ty, pointer_size) or 0))

    misplaced = misplaced or size.as_unsigned_constant() % natural != 0
    aligned = record.find("DW_AT_alignment")
    pragma_pack = unexplained and aligned is not None and aligned.as_unsigned_constant() > 1
    return natural, misplaced and not pragma_pack


def is_signed_enum(die: DWARFDie) -> bool:
    underlying = die.find("DW_AT_type")
    return underlying is None or encoding(underlying.as_referenced_die()) in {DW_ATE_SIGNED, DW_ATE_SIGNED_CHAR}


def is_block(value: DWARFFormValue) -> bool:
    return value.form.startswith("DW_FORM_block") or value.form == "DW_FORM_data16"


def constant_integer(value: DWARFFormValue, signed: bool) -> int:
    if is_block(value):
        return int.from_bytes(value.as_block(), "little", signed=signed)
    return value.as_constant()


def special_float_literal(negative: bool, fraction: int, fraction_bits: int, suffix: str) -> str:
    sign = "-" if negative else ""
    if fraction == 0:
        return f"{sign}__builtin_huge_val{suffix}()"
    quiet_bit = 1 << (fraction_bits - 1)
    payload = fraction & (quiet_bit - 1)
    builtin = "nan" if fraction & quiet_bit else "nans"
    return f'{sign}__builtin_{builtin}{suffix}("{hex(payload) if payload else ""}")'


def float_literal(bits: int, size: int) -> str:
    fmt, fraction_bits, suffix = ("<f", 23, "f") if size == 4 else ("<d", 52, "")
    value = struct.unpack(fmt, bits.to_bytes(size, "little"))[0]
    if not math.isfinite(value):
        return special_float_literal(bits >> (8 * size - 1), bits & ((1 << fraction_bits) - 1), fraction_bits, suffix)

    for digits in range(1, 18):
        text = f"{value:.{digits}g}"
        try:
            if struct.unpack(fmt, struct.pack(fmt, float(text)))[0] == value:
                break
        except OverflowError:
            continue
    return text if "." in text or "e" in text else text + ".0"


def long_double_literal(data: bytes) -> str:
    bits = int.from_bytes(data, "little")
    if len(data) == 10:
        exponent = (bits >> 64) & 0x7FFF
        fraction_bits, integer_bit, digits = 63, (bits >> 63) & 1, 21
    else:
        exponent = (bits >> 112) & 0x7FFF
        fraction_bits, integer_bit, digits = 112, int(exponent != 0), 36

    fraction = bits & ((1 << fraction_bits) - 1)
    negative = bool(bits >> (8 * len(data) - 1))
    if exponent == 0x7FFF:
        return special_float_literal(negative, fraction, fraction_bits, "l")

    significand = (integer_bit << fraction_bits) | fraction
    value = Fraction(significand) * Fraction(2) ** (max(exponent, 1) - 16383 - fraction_bits)
    with localcontext(prec=digits):
        text = str((Decimal(value.numerator) / value.denominator).normalize())
    sign = "-" if negative else ""
    return f"{sign}{text if '.' in text or 'E' in text else text + '.0'}L"


def implicit_enum_base(enum: Enum) -> str | None:
    if enum.is_class:
        return "int"

    values = [value for _, value in enum.values] or [0]
    if min(values) >= 0:
        return "unsigned int" if max(values) < 2**32 else None

    return "int" if min(values) >= -(2**31) and max(values) < 2**31 else None


def is_absolute(path: str) -> bool:
    return posixpath.isabs(path) or ntpath.isabs(path)


def is_under(path: str, directory: str) -> bool:
    return path == directory or path.startswith(directory.rstrip("/") + "/")


def normalize_path(path: str, directory: str | None = None) -> str:
    path = path.replace("\\", "/")
    if directory and not is_absolute(path):
        path = posixpath.join(directory.replace("\\", "/"), path)
    return posixpath.normpath(path)


def line_table_offset(unit: DWARFUnit) -> int | None:
    stmt_list = unit.unit_die.find("DW_AT_stmt_list")
    return stmt_list.as_section_offset() if stmt_list is not None else None


def positional(function: Function) -> list[Parameter]:
    return [parameter for parameter in function.parameters if parameter.kind == ParameterKind.POSITIONAL]


def copy_parameter_names(source: Function, target: Function) -> None:
    sources, targets = positional(source), positional(target)
    if len(sources) != len(targets):
        return

    for s, t in zip(sources, targets):
        if t.name is None:
            t.name = s.name


def in_unnamed_namespace(die: DWARFDie) -> bool:
    parent = die.parent
    while parent is not None:
        if parent.tag == "DW_TAG_namespace" and parent.find("DW_AT_name") is None:
            return True
        parent = parent.parent
    return False


def is_static_variable(die: DWARFDie) -> bool:
    if die.find("DW_AT_external") is not None or in_unnamed_namespace(die):
        return False

    tags = set()
    ty = die.find("DW_AT_type")
    while ty is not None:
        ty = ty.as_referenced_die().resolve_type_unit_reference()
        tags.add(ty.tag)
        if ty.tag not in {"DW_TAG_typedef", "DW_TAG_array_type", "DW_TAG_const_type", "DW_TAG_volatile_type"}:
            break
        ty = ty.find("DW_AT_type")
    if "DW_TAG_const_type" in tags and "DW_TAG_volatile_type" not in tags:
        return False
    if tags & {"DW_TAG_reference_type", "DW_TAG_rvalue_reference_type"}:
        return die.find("DW_AT_location") is not None
    return True


def is_thread_local(die: DWARFDie) -> bool:
    location = die.find("DW_AT_location")
    if location is None or location.form != "DW_FORM_exprloc":
        return False
    expression = location.as_block()
    offset_sizes = {DW_OP_CONST4U: 4, DW_OP_CONST8U: 8}
    if not expression or expression[0] not in offset_sizes:
        return False
    operation = 1 + offset_sizes[expression[0]]
    return len(expression) > operation and expression[operation] in {DW_OP_FORM_TLS_ADDRESS, DW_OP_GNU_PUSH_TLS_ADDRESS}


def is_forward_declaration(die: DWARFDie) -> bool:
    return die.tag in TYPE_TAGS and die.find("DW_AT_declaration") is not None and die.find("DW_AT_signature") is None


def scope_name(die: DWARFDie) -> str | None:
    """The qualified name of a unit, namespace or class, or None inside a function or an unnamed class. Each unit has
    its own unnamed namespace."""
    names = []
    while die.parent is not None:
        if die.tag == "DW_TAG_namespace":
            names.append(die.short_name or f"(anonymous namespace {die.unit.offset:#x})")
        elif die.tag in TYPE_TAGS and die.short_name:
            names.append(unqualified_name(die))
        else:
            return None
        die = die.parent
    return "::".join(reversed(names))


def forward_declaration(die: DWARFDie, name: str) -> Struct | Enum:
    if die.tag == "DW_TAG_enumeration_type":
        declaration = Enum(name=name, is_class=True, base=ENUM_BASES.get(byte_size(die)))
    else:
        declaration = RECORD_KINDS[die.tag](name=name)
    if "<" in name:
        declaration.template = Template(name="")
    declaration.is_declaration = True
    return declaration


def used_declarations(die: DWARFDie) -> list[DWARFDie]:
    """The forward declarations whose names the declaration of die prints, in its members and parameters too."""
    found = []
    seen = set()
    pending = [(die, True)]
    while pending:
        die, whole = pending.pop()
        key = (die.unit.is_type_unit, die.offset, whole)
        if key in seen:
            continue
        seen.add(key)

        if is_forward_declaration(die):
            found.append(die)
        pending += [(other, False) for other in mentioned(die)]
        if not whole:
            if die.tag in TYPE_TAGS and die.short_name is None:
                pending.append((die, True))
            continue

        if die.tag in ALIAS_TAGS and (value := die.find("DW_AT_type")) is not None:
            pending.append((value.as_referenced_die(), False))
        if (value := die.find("DW_AT_import")) is not None:
            pending.append((value.as_referenced_die(), False))
        for name in ("DW_AT_specification", "DW_AT_abstract_origin"):
            if (value := die.find(name)) is not None:
                pending.append((value.as_referenced_die(), True))

        if die.tag == "DW_TAG_subprogram":
            children = [c for c in die.children if c.tag == "DW_TAG_formal_parameter" or c.tag in PARAMETER_TAGS]
        elif die.tag in TYPE_TAGS:
            children = [
                c for c in die.children if c.tag == "DW_TAG_inheritance" or (c.tag in MEMBER_TAGS and c.decl_line)
            ]
        else:
            children = []
        pending += [(child, True) for child in children]
    return found


def is_closure(die: DWARFDie) -> bool:
    if die.tag != "DW_TAG_class_type" or die.short_name is not None:
        return False
    return any(
        child.tag == "DW_TAG_subprogram" and (child.short_name or "").partition("<")[0] == "operator()"
        for child in die.children
    )


def is_anonymous_member(die: DWARFDie) -> bool:
    """Is die a struct or union declared as an anonymous member, one whose member has no name?"""
    if die.tag not in RECORD_TAGS or (parent := die.parent) is None:
        return False
    return any(
        child.tag == "DW_TAG_member"
        and child.short_name is None
        and (ty := child.find("DW_AT_type")) is not None
        and ty.as_referenced_die() == die
        for child in parent.children
    )


def in_place_type(die: DWARFDie) -> DWARFDie | None:
    """The unnamed type that a declaration of type die defines: die itself, or a type other than a closure that
    its pointers, references, arrays and cv-qualifiers wrap."""
    wrapped = die
    while wrapped is not None and wrapped.tag in DECLARATOR_TAGS:
        value = wrapped.find("DW_AT_type")
        wrapped = value.as_referenced_die().resolve_type_unit_reference() if value else None
    if (
        wrapped is None
        or wrapped.tag not in TAG_KEYWORDS
        or wrapped.short_name is not None
        or wrapped.find("DW_AT_declaration")
    ):
        return None
    return wrapped if wrapped == die or not is_closure(wrapped) else None


def unnamed_kind(die: DWARFDie) -> str:
    """How Clang describes an unnamed type, such as `lambda` or `unnamed struct`."""
    if is_closure(die):
        return "lambda"
    return f"{'anonymous' if is_anonymous_member(die) else 'unnamed'} {TAG_KEYWORDS[die.tag]}"


def is_non_static_member(die: DWARFDie) -> bool:
    """Is die a non-static data member? A static one is a declaration, and DWARF 5 tags it as a variable."""
    return die.tag == "DW_TAG_member" and die.find("DW_AT_declaration") is None


def in_template_specialization(die: DWARFDie) -> bool:
    parent = die.parent
    while parent is not None and parent.tag in RECORD_TAGS:
        record = parent.resolve_type_unit_reference() or parent
        if any(child.tag in PARAMETER_TAGS for child in record.children):
            return True
        parent = parent.parent
    return False


def unit_main_file(unit: DWARFUnit) -> str:
    return normalize_path(unit.unit_die.short_name or "", unit.compilation_dir)


def in_cpp_unit(die: DWARFDie) -> bool:
    language = die.unit.unit_die.find("DW_AT_language")
    return language is not None and language.as_unsigned_constant() in CPP_LANGUAGES


def in_unnameable_scope(die: DWARFDie) -> bool:
    parent = die.parent
    while parent is not None:
        if parent.tag in {"DW_TAG_subprogram", "DW_TAG_lexical_block"}:
            return True
        if parent.tag in RECORD_TAGS and (parent.resolve_type_unit_reference() or parent).find("DW_AT_name") is None:
            return True
        parent = parent.parent
    return False


def enclosing_namespace(die: DWARFDie) -> DWARFDie | None:
    parent = die.parent
    while parent is not None and parent.tag != "DW_TAG_namespace":
        parent = parent.parent
    return parent


def function_key(declaration: DWARFDie) -> str | tuple[int, str] | None:
    key = declaration.linkage_name
    if key is None and declaration.parent.tag not in RECORD_TAGS:
        key = declaration.short_name
    if key is None:
        return None

    if declaration.find("DW_AT_external") is None or in_unnamed_namespace(declaration):
        return declaration.unit.offset, key
    return key


class Visitor:
    """
    Visitor iterators on compile units to extract data from them.
    """

    def __init__(self, context: DWARFContext, base_dir: str, strict: bool = False):
        self.context = context
        self._strict = strict
        self._skipped_attributes: set[tuple[str, str]] = set()
        self._skipped_tags: set[tuple[str, str]] = set()
        self._files: dict[str, dict[int, list[Object]]] = defaultdict(lambda: defaultdict(list))
        self._base_dir = normalize_path(base_dir)
        self._line_table_dirs: dict[int, str] = {}
        self._objects = {}
        self._functions: dict[str | tuple[int, str], list[Function]] = defaultdict(list)
        self._templates: dict[str | int, dict[int, list[Template]]] = defaultdict(lambda: defaultdict(list))
        self._types = {}
        self._unnamed: dict[tuple[bool, int], str] = {}
        self._indexed_units: set[tuple[bool, int]] = set()
        self._layouts = {}
        self._empty = {}
        self._defined: set[str] = set()
        self._declared_classes: dict[str, list[tuple[DWARFDie, Struct | None]]] = defaultdict(list)
        self._nested_declarations: list[tuple[Struct, int, str, Struct | Enum]] = []
        self._uses: dict[tuple[str, str], tuple[int, DWARFDie]] = {}
        self.type_names = TypeNames()

    @property
    def files(self) -> Generator[tuple[str, dict[int, list[Object]]], None, None]:
        """Build and return the files attached to this visitor.

        This method triggers a complete visit of the compile units.

        Returns:
            List of files
        """
        type_units = [unit for unit in self.context.info_section_units if unit.is_type_unit]
        type_units += self.context.types_section_units
        compile_units = list(self.context.compile_units)
        if type_units:
            for cu in compile_units:
                if cu.compilation_dir and (offset := line_table_offset(cu)) is not None:
                    self._line_table_dirs[offset] = cu.compilation_dir

        for tu in tqdm(
            type_units,
            desc="Visiting type units",
            bar_format="[{n_fmt}/{total_fmt}] {desc} [{elapsed}, {rate_fmt}]",
        ):
            self.visit(tu.unit_die)

        for cu in (pbar := tqdm(compile_units, bar_format="[{n_fmt}/{total_fmt}] {desc}")):
            cu_die = cu.unit_die
            main_file = unit_main_file(cu)

            if is_absolute(main_file) and not is_under(main_file, self._base_dir):
                pbar.set_description_str(f"Skipping compile unit {main_file}")
                continue

            pbar.set_description_str(f"Visiting compile unit {main_file}")
            self.visit(cu_die)

        self._add_declarations()

        for first, *others in self._functions.values():
            for other in others:
                copy_parameter_names(other, first)
            for other in others:
                copy_parameter_names(first, other)

        for lines in self._templates.values():
            for templates in lines.values():
                for template in templates:
                    if isinstance(template.declaration, Function) and template.pattern is not None:
                        apply_pattern(template.declaration, template.pattern)

        generalize.apply(self.context, self._get)

        # merge file with others that have the same relative path
        for path, file in self._files.items():
            rel_path = posixpath.relpath(path, self._base_dir)
            for line, objects in file.items():
                file[line] = merge_objects(objects)

            yield rel_path, file

    def visit(self, die: DWARFDie) -> None:
        if self._get(die):
            return

        kind = die.tag.split("DW_TAG_", maxsplit=1)[1]
        func: Callable[[DWARFDie], None] = getattr(self, f"visit_{kind}", self.generic_visit)
        func(die)

    def visit_compile_unit(self, die: DWARFDie):
        self._handle_unit(die)

    def visit_type_unit(self, die: DWARFDie):
        self._handle_unit(die)

    def _handle_unit(self, die: DWARFDie):
        """Visit a compile unit"""
        scope = ""
        for child in die.children:
            if child.tag == "DW_TAG_namespace":
                self.visit(child)
            elif child.tag in NAMESPACE_MEMBER_TAGS:
                self._note_type(scope, child)
                if is_forward_declaration(child):
                    continue

                decl_file, decl_line = self._decl_file(child), child.decl_line
                if not decl_file or not decl_line or not is_under(decl_file, self._base_dir):
                    continue

                self.visit(child)
                if obj := self._get(child):
                    if obj.is_hidden:
                        continue

                    if template := obj.template:
                        if template := self._register_template(decl_file, decl_line, template):
                            self._add(decl_file, decl_line, template)

                    self._add(decl_file, decl_line, obj)
                    self._note_uses(decl_file, decl_line, child)

            elif child.tag in {
                "DW_TAG_base_type",
                "DW_TAG_array_type",
                "DW_TAG_const_type",
                "DW_TAG_pointer_type",
                "DW_TAG_reference_type",
                "DW_TAG_rvalue_reference_type",
                "DW_TAG_atomic_type",
                "DW_TAG_volatile_type",
                "DW_TAG_restrict_type",
                "DW_TAG_unspecified_type",
                "DW_TAG_subroutine_type",
                "DW_TAG_ptr_to_member_type",
                "DW_TAG_label",
            }:
                pass
            else:
                self._unhandled_tag(die, child)

    def visit_namespace(self, die: DWARFDie) -> None:
        """Visit a namespace"""
        namespace = Namespace(name=die.short_name)
        scope = scope_name(die)
        attributes = self._attributes(die, {"DW_AT_decl_file", "DW_AT_decl_line", "DW_AT_name", "DW_AT_export_symbols"})
        namespace.is_inline = attributes.export_symbols and namespace.name is not None
        self._set(die, namespace)

        for child in die.children:
            if child.tag == "DW_TAG_namespace":
                self.visit(child)
                member = self._get(child)
                assert member.parent is None, "Already has a parent"
                member.parent = namespace

            elif child.tag in NAMESPACE_MEMBER_TAGS:
                self._note_type(scope, child)
                if is_forward_declaration(child):
                    continue

                decl_file, decl_line = self._decl_file(child), child.decl_line
                if not decl_file or not decl_line or not is_under(decl_file, self._base_dir):
                    continue

                self.visit(child)
                if member := self._get(child):
                    assert member.parent is None or member.parent.name == namespace.name, "Already has a parent"
                    member.parent = namespace
                    if member.is_hidden:
                        continue

                    if template := member.template:
                        template.parent = namespace
                        if template := self._register_template(decl_file, decl_line, template):
                            self._add(decl_file, decl_line, template)

                    self._add(decl_file, decl_line, member)
                    self._note_uses(decl_file, decl_line, child)
            else:
                self._unhandled_tag(die, child)

    def visit_typedef(self, die: DWARFDie) -> None:
        if not die.decl_file or not die.decl_line:
            return

        attributes = self._attributes(
            die,
            {
                "DW_AT_decl_file",
                "DW_AT_decl_line",
                "DW_AT_name",
                "DW_AT_type",
                "DW_AT_alignment",
                "DW_AT_accessibility",
            },
        )
        typedef = TypeDef(name=die.short_name, access=attributes.accessibility, alignment=attributes.alignment)
        if attributes.type is not None:
            type_die = attributes.type.resolve_type_unit_reference()
            if (defined := in_place_type(type_die)) is not None:
                # this is an in-place declaration
                typedef.value = self._define_in_place(defined)
                typedef.qualifiers, typedef.declarator = self._declarator(type_die, defined)
            else:
                typedef.value = self._resolve_type(type_die)

        self._set(die, typedef)

    def visit_template_alias(self, die: DWARFDie) -> None:
        for child in die.children:
            if child.tag not in PARAMETER_TAGS:
                self._unhandled_tag(die, child)

        template_params = [c for c in die.children if c.tag in PARAMETER_TAGS]

        self.visit_typedef(die)
        if typedef := self._get(die):
            typedef.name = unqualified_name(die)
            typedef.template = Template(name="")
            for template_param in template_params:
                self.visit(template_param)
                typedef.template.parameters.append(self._get(template_param))

    def visit_class_type(self, die: DWARFDie) -> None:
        self._handle_struct(die, Class)

    def visit_enumeration_type(self, die: DWARFDie) -> None:
        attributes = self._attributes(
            die,
            {
                "DW_AT_decl_file",
                "DW_AT_decl_line",
                "DW_AT_name",
                "DW_AT_byte_size",
                "DW_AT_declaration",
                "DW_AT_signature",
                "DW_AT_type",
                "DW_AT_enum_class",
                "DW_AT_alignment",
            },
        )
        definition = die.resolve_type_unit_reference()
        if definition != die:
            self.visit(definition)
            enum = self._get(definition)
        else:
            enum = Enum(name=die.short_name, is_class=attributes.enum_class, alignment=attributes.alignment)
            if attributes.type is not None:
                enum.base = self._resolve_type(attributes.type)

        for child in die.children:
            match child.tag:
                case "DW_TAG_enumerator":
                    value = constant_integer(child.find("DW_AT_const_value"), is_signed_enum(die))
                    enum.values.append((child.short_name, value))
                case _:
                    self._unhandled_tag(die, child)

        if enum.base == implicit_enum_base(enum):
            enum.base = None

        if definition == die and die.short_name:
            self.type_names.record_enumerators(die, enum.values)

        self._set(die, enum)

    def visit_union_type(self, die: DWARFDie) -> None:
        self._handle_struct(die, Union)

    def visit_structure_type(self, die: DWARFDie) -> None:
        self._handle_struct(die, Struct)

    def visit_variable(self, die: DWARFDie) -> None:
        self._handle_attribute(die)

        declaration = die
        if spec := die.find("DW_AT_specification"):
            declaration = spec.as_referenced_die()
            if is_thread_local(die):
                self.visit(declaration)

        variable = self._get(declaration)
        if variable is None:
            return
        if is_thread_local(die):
            variable.is_thread_local = True
        if declaration == die and die.parent.tag not in RECORD_TAGS and is_static_variable(die):
            variable.is_static = True

    def visit_member(self, die: DWARFDie) -> None:
        self._handle_attribute(die)

    def visit_subprogram(self, die: DWARFDie) -> None:
        spec = die.find("DW_AT_specification")
        if spec is None and die.find("DW_AT_abstract_origin") is not None:
            return

        attributes = self._attributes(
            die,
            {
                "DW_AT_linkage_name",
                "DW_AT_name",
                "DW_AT_decl_file",
                "DW_AT_decl_line",
                "DW_AT_low_pc",
                "DW_AT_high_pc",
                "DW_AT_frame_base",
                "DW_AT_call_all_calls",
                "DW_AT_calling_convention",
                "DW_AT_GNU_all_call_sites",
                "DW_AT_declaration",
                "DW_AT_prototyped",
                "DW_AT_artificial",
                "DW_AT_specification",
                "DW_AT_vtable_elem_location",
                "DW_AT_containing_type",  # used by llvm to link a vtable back to the type for which it was created
                "DW_AT_external",
                "DW_AT_inline",
                "DW_AT_type",
                "DW_AT_noreturn",
                "DW_AT_explicit",
                "DW_AT_reference",
                "DW_AT_rvalue_reference",
                "DW_AT_object_pointer",
                "DW_AT_abstract_origin",
                "DW_AT_accessibility",
                "DW_AT_virtuality",
                "DW_AT_deleted",
            },
        )

        is_hidden = spec is not None and die.find("DW_AT_decl_file") is None and die.find("DW_AT_decl_line") is None

        is_member_function = die.parent.tag in {"DW_TAG_class_type", "DW_TAG_structure_type", "DW_TAG_union_type"}
        ref_qualifier = "&" if attributes.reference else "&&" if attributes.rvalue_reference else None

        # If a type, variable, or function declared in a namespace is defined outside the body of the namespace
        # declaration, that type, variable, or function definition entry has a DW_AT_specification attribute whose
        # value is a reference to the debugging information entry representing the declaration of the type, variable
        # or function. Type, variable, or function entries with a DW_AT_specification attribute do not need to
        # duplicate information provided by the declaration entry referenced by the specification attribute.
        if spec is not None:
            spec = spec.as_referenced_die()
            assert spec.tag == "DW_TAG_subprogram", "Expected DW_TAG_subprogram for DW_AT_specification attribute."
            is_hidden = is_hidden or in_unnameable_scope(spec)

            self.visit(spec)
            declaration = self._get(spec)
            if not declaration:
                return

            pointer = die.find("DW_AT_object_pointer")
            if pointer is not None and pointer.as_referenced_die().find("DW_AT_artificial") is None:
                declaration.is_static = False
                declaration.explicit_object = True

            # this is a definition outside the body of the namespace, use fully qualified name
            printer = DWARFTypePrinter()
            printer.append_scopes(spec.parent)
            printer.append_unqualified_name(spec)
            name = str(printer)

            function = Function(
                name=name,
                returns=declaration.returns,
                is_const=declaration.is_const,
                is_volatile=declaration.is_volatile,
                ref_qualifier=ref_qualifier,
                explicit_object=declaration.explicit_object,
                is_hidden=is_hidden,
            )
            if (namespace := enclosing_namespace(spec)) is not None:
                function.parent = self._get(namespace)
        else:
            if attributes.artificial:
                return

            name = die.short_name
            returns = "void"
            if attributes.type is not None:
                returns = self._resolve_type(attributes.type)

            if name is not None:
                # constructors, destructors and conversion operators should have no return type
                if name.startswith("operator ") and name.split("<", maxsplit=1)[0] not in {
                    "operator new",
                    "operator new[]",
                    "operator delete",
                    "operator delete[]",
                    "operator co_await",
                }:
                    returns = None
                elif is_member_function and die.parent.short_name:
                    class_name = die.parent.short_name.split("<", maxsplit=1)[0]
                    function_name = name.split("<", maxsplit=1)[0]
                    if function_name == class_name or function_name == f"~{class_name}":
                        returns = None

            explicit_object = is_member_function and (die.linkage_name or "").startswith("_ZNH")
            # for member function, we set is_static to True by default, unless we find the `this` pointer later
            function = Function(
                name=name,
                returns=returns,
                noreturn=attributes.noreturn,
                is_explicit=attributes.explicit,
                is_deleted=attributes.deleted,
                is_static=is_member_function and not explicit_object,
                ref_qualifier=ref_qualifier,
                explicit_object=explicit_object,
                access=attributes.accessibility,
                virtuality=attributes.virtuality,
                is_hidden=is_hidden,
            )
            assert function.virtuality != VirtualityAttribute.NONE, "Expected non-NONE virtuality"

        template_params = []
        first_param_seen = False
        for child in die.children:
            if child.tag in {
                "DW_TAG_label",
                "DW_TAG_lexical_block",
                "DW_TAG_variable",
                "DW_TAG_inlined_subroutine",
                "DW_TAG_call_site",
                "DW_TAG_typedef",
                "DW_TAG_template_alias",
                "DW_TAG_imported_module",
                "DW_TAG_imported_declaration",
                "DW_TAG_enumeration_type",
                "DW_TAG_class_type",
                "DW_TAG_structure_type",
                "DW_TAG_union_type",
                "DW_TAG_GNU_call_site",
            }:
                # TODO: handle local variables, types and functions
                continue

            if child.tag in {
                "DW_TAG_template_type_parameter",
                "DW_TAG_template_value_parameter",
                "DW_TAG_GNU_template_parameter_pack",
                "DW_TAG_GNU_template_template_param",
            }:
                template_params.append(child)
                continue

            match child.tag:
                case "DW_TAG_formal_parameter":
                    is_first_param = not first_param_seen
                    first_param_seen = True
                    if child.find("DW_AT_artificial"):
                        # this is likely to be the `this` pointer, check for cv-qualifiers
                        if is_first_param and is_member_function:
                            function.is_static = False
                            t = child.find("DW_AT_type").as_referenced_die().resolve_type_unit_reference()
                            # --- check 1: it should be a pointer_type for the `this` pointer
                            if t is None or t.tag != "DW_TAG_pointer_type":
                                continue
                            # --- check 2: the cv-qualifiers of the pointee are those of the function
                            t = t.find("DW_AT_type").as_referenced_die().resolve_type_unit_reference()
                            while t is not None and t.tag in {"DW_TAG_const_type", "DW_TAG_volatile_type"}:
                                if t.tag == "DW_TAG_const_type":
                                    function.is_const = True
                                else:
                                    function.is_volatile = True
                                t = t.find("DW_AT_type").as_referenced_die().resolve_type_unit_reference()

                        # always ignore compiler-generated implicit parameters (e.g., this pointer / vtt)
                        continue

                    parameter = Parameter(
                        name=child.short_name,
                        type=self._resolve_type(child.find("DW_AT_type").as_referenced_die(), split=True),
                        kind=ParameterKind.POSITIONAL,
                    )
                    function.parameters.append(parameter)
                case "DW_TAG_unspecified_parameters":
                    parameter = Parameter(name="", type="", kind=ParameterKind.VARIADIC)
                    function.parameters.append(parameter)
                case _:
                    self._unhandled_tag(die, child)

        if spec is not None:
            copy_parameter_names(function, declaration)
        if key := function_key(spec if spec is not None else die):
            self._functions[key].append(function)

        if spec is None and not is_member_function:
            is_internal = not attributes.external and not in_unnamed_namespace(die)
            function.is_static = is_internal and not template_params
            function.is_extern_c = die.linkage_name is None and die.short_name != "main" and in_cpp_unit(die)

        if not attributes.declaration and not template_params:
            decl_file = self._decl_file(die)
            function.is_inline = (
                attributes.external
                and not in_template_specialization(spec if spec is not None else die)
                and decl_file is not None
                and decl_file != unit_main_file(die.unit)
            )

        if template_params:
            names = [p.short_name for p in template_params]
            pattern = None
            if die.linkage_name and all(names):
                pattern = demangle_function_pattern(die.linkage_name, ["auto" if is_invented(n) else n for n in names])
            declaration = None
            if spec is None:
                function.name = unqualified_name(die)
                declaration = copy.copy(function)
                declaration.name = pattern.base_name if pattern else template_name(function.name)
                declaration.is_declaration = True
            function.name = specialization_name(function.name)
            function.template = Template(name="", declaration=declaration, pattern=pattern)
            for template_param in template_params:
                self.visit(template_param)
                function.template.parameters.append(self._get(template_param))

        self._set(die, function)

    def visit_imported_module(self, die: DWARFDie) -> None:
        if not die.decl_file or not die.decl_line:
            raise ValueError("No declaration file or line")

        import_die = self._attributes(die, {"DW_AT_decl_file", "DW_AT_decl_line", "DW_AT_import"}).import_
        assert import_die.tag == "DW_TAG_namespace", (
            f"Expected DW_TAG_namespace for DW_AT_import attribute. Got: {import_die.tag}"
        )
        self.visit(import_die)
        import_ = self._get(import_die)
        imported_module = ImportedModule(name="", import_=import_)
        self._set(die, imported_module)

    def visit_imported_declaration(self, die: DWARFDie) -> None:
        if not die.decl_file or not die.decl_line:
            raise ValueError("No declaration file or line")

        import_die = self._attributes(die, {"DW_AT_decl_file", "DW_AT_decl_line", "DW_AT_name", "DW_AT_import"}).import_
        self.visit(import_die)
        import_ = self._get(import_die)

        if not import_:
            return

        if import_die.tag == "DW_TAG_namespace":
            imported_decl = ImportedDeclaration(name=die.short_name, import_=import_)
        else:
            imported_decl = ImportedDeclaration(name="", import_=self._resolve_type(import_die))

        assert imported_decl.import_ is not None, "Expected valid import."

        self._set(die, imported_decl)

    def visit_template_type_parameter(self, die: DWARFDie) -> None:
        param = TemplateParameter(TemplateParameterKind.TYPE, name=die.short_name)

        # A template type parameter entry has a DW_AT_type attribute
        # describing the actual type by which the formal is replaced.
        if ty := die.find("DW_AT_type"):
            param.type = self._resolve_type(ty.as_referenced_die())
        else:
            param.type = "void"

        for attribute in die.attributes:
            if attribute.name in {"DW_AT_name", "DW_AT_type"}:
                continue

            match attribute.name:
                case "DW_AT_default_value":
                    param.default = param.type
                case _:
                    self._unhandled_attribute(die, attribute.name)

        for child in die.children:
            self._unhandled_tag(die, child)

        self._set(die, param)

    def visit_template_value_parameter(self, die: DWARFDie) -> None:
        param = TemplateParameter(TemplateParameterKind.CONSTANT, name=die.short_name)
        param.type = self._resolve_type(die.find("DW_AT_type").as_referenced_die(), split=True)

        value = die.find("DW_AT_const_value")
        if (spelled := spelled_argument(die)) is not None:
            param.value = spelled
        elif value and not value.form.startswith("DW_FORM_block"):
            param.value = str(value.as_constant())

        for attribute in die.attributes:
            if attribute.name in {"DW_AT_name", "DW_AT_type", "DW_AT_const_value", "DW_AT_location"}:
                continue

            match attribute.name:
                case "DW_AT_default_value":
                    param.default = param.value
                case _:
                    self._unhandled_attribute(die, attribute.name)

        for child in die.children:
            self._unhandled_tag(die, child)

        self._set(die, param)

    def visit_GNU_template_parameter_pack(self, die: DWARFDie) -> None:
        param = TemplateParameter(TemplateParameterKind.PACK, name=die.short_name)

        for attribute in die.attributes:
            if attribute.name in {"DW_AT_name"}:
                continue

            match attribute.name:
                case _:
                    self._unhandled_attribute(die, attribute.name)

        parameters = []
        for child in die.children:
            if child.tag not in {
                "DW_TAG_template_type_parameter",
                "DW_TAG_template_value_parameter",
                "DW_TAG_GNU_template_template_param",
            }:
                self._unhandled_tag(die, child)
                continue

            self.visit(child)
            parameters.append(self._get(child))

        if parameters:
            assert all(p.kind == parameters[0].kind for p in parameters), "Parameter kind mismatch"
            match parameters[0].kind:
                case TemplateParameterKind.CONSTANT:
                    types = {p.type for p in parameters}
                    param.type = types.pop() if len(types) == 1 else "auto"
                case TemplateParameterKind.TEMPLATE:
                    param.type = "template<typename...> class"

            param.parameters = parameters

        self._set(die, param)

    def visit_GNU_template_template_param(self, die: DWARFDie) -> None:
        param = TemplateParameter(TemplateParameterKind.TEMPLATE, name=die.short_name)
        if value := die.find("DW_AT_GNU_template_name"):
            param.type = value.as_string()

        for attribute in die.attributes:
            if attribute.name in {"DW_AT_name", "DW_AT_GNU_template_name"}:
                continue

            match attribute.name:
                case "DW_AT_default_value":
                    param.default = param.type
                case _:
                    self._unhandled_attribute(die, attribute.name)

        for child in die.children:
            self._unhandled_tag(die, child)

        self._set(die, param)

    def generic_visit(self, die: DWARFDie) -> None:
        for child in die.children:
            self.visit(child)

    def _add(self, filepath: str, lineno: int, obj: Object) -> None:
        self._files[filepath][lineno].append(obj)

    def _note_type(self, scope: str | None, die: DWARFDie, container: Struct | None = None) -> str | None:
        """Record a class or enum declared in scope, and return its qualified name when it is only declared."""
        if scope is None or die.tag not in TYPE_TAGS or not die.short_name:
            return None

        name = f"{scope}::{unqualified_name(die)}"
        if not is_forward_declaration(die):
            self._defined.add(name)
        elif any(child.decl_line for child in die.children):
            self._declared_classes[name].append((die, container))
        else:
            return name
        return None

    def _note_nested_types(
        self, die: DWARFDie, struct: Struct, children: list[DWARFDie], access: AccessAttribute
    ) -> None:
        """Record the classes and enums declared in a class, each one only declared at the first member naming it."""
        scope = scope_name(die)
        declared = {}
        for child in children:
            if name := self._note_type(scope, child, struct):
                declared[child.unit.is_type_unit, child.offset] = (name, child)
        if not declared:
            return

        lines = {}
        for member in die.children:
            if member.tag in MEMBER_TAGS and member.decl_line:
                for used in used_declarations(member):
                    if (key := (used.unit.is_type_unit, used.offset)) in declared:
                        lines[key] = min(lines.get(key, member.decl_line), member.decl_line)

        first = die.decl_line or min(struct.members, default=0)
        for key, (name, child) in declared.items():
            declaration = forward_declaration(child, unqualified_name(child))
            declaration.parent = struct
            declaration.access = access
            self._nested_declarations.append((struct, lines.get(key, first), name, declaration))

    def _note_uses(self, path: str, line: int, die: DWARFDie) -> None:
        for declaration in used_declarations(die):
            if declaration.parent.tag in TYPE_TAGS or (scope := scope_name(declaration.parent)) is None:
                continue

            key = (path, f"{scope}::{unqualified_name(declaration)}")
            if key not in self._uses or line < self._uses[key][0]:
                self._uses[key] = (line, declaration)

    def _add_declarations(self) -> None:
        """Add the classes and enums that no visited unit defines: a class with members at its first member, any other
        before its first use in each file, in a class at its first use there, and a specialization after its primary
        template."""
        classes = {}
        while self._declared_classes:
            name = next(iter(self._declared_classes))
            dies = self._declared_classes.pop(name)
            if name in self._defined:
                continue

            locations = [
                (path, child.decl_line)
                for die, container in dies
                for child in die.children
                if child.decl_line
                and (path := self._decl_file(child))
                and (container is not None or is_under(path, self._base_dir))
            ]
            if not locations:
                continue

            path, line = classes[name] = min(locations)
            first = min(line for _, line in locations)
            for die, container in dies:
                self.visit(die)
                struct = self._get(die)
                struct.is_declaration_only = True
                if "<" in struct.name and struct.template is None:
                    struct.template = Template(name="")
                if container is None:
                    struct.parent = self._get(die.parent)
                    self._add(path, line, struct)
                    self._note_uses(path, line, die)
                    continue

                struct.parent = container
                if struct.access is None:
                    struct.access = AccessAttribute.PRIVATE if isinstance(container, Class) else AccessAttribute.PUBLIC
                container.members[first].append(struct)

        nested = {}
        for struct, line, name, declaration in self._nested_declarations:
            if name not in self._defined and name not in classes:
                nested.setdefault((id(struct), name), (struct, line, declaration))
        for struct, line, declaration in reversed(nested.values()):
            struct.members[line].insert(0, declaration)

        primaries = {}
        for path, lines in self._templates.items():
            if not isinstance(path, str):
                continue
            for line, templates in lines.items():
                for template in templates:
                    if isinstance(template.declaration, Struct):
                        scope = template.parent.qualified_name if template.parent else ""
                        primaries.setdefault((scope, template.declaration.name), (path, line))

        before, after = defaultdict(list), defaultdict(list)
        specializations = set()
        for (path, name), (line, die) in sorted(self._uses.items()):
            printed = classes.get(name)
            if name in self._defined or (printed and printed[0] == path and printed[1] <= line):
                continue

            declaration = forward_declaration(die, unqualified_name(die))
            declaration.parent = self._get(die.parent)
            scope = declaration.parent.qualified_name if declaration.parent else ""
            primary = primaries.get((scope, template_name(declaration.name))) if declaration.template else None
            if primary is None:
                before[path, line].append(declaration)
            elif name not in specializations:
                specializations.add(name)
                after[primary].append(declaration)

        for (path, line), objects in before.items():
            self._files[path][line][:0] = objects
        for (path, line), objects in after.items():
            self._files[path][line] += objects

    def _register_template(self, key: str | int, lineno: int, template: Template) -> Template | None:
        if not template.declaration:
            return None

        templates = self._templates[key][lineno]

        # make a copy for template declaration
        primary = copy.copy(template)
        primary.parameters = [
            p.to_declaration() for p in template.parameters if template.pattern is None or not is_invented(p.name)
        ]

        # try to merge with existing templates
        for t in templates:
            if t.merge(primary):
                template.primary = t
                return None

        templates.append(primary)
        template.primary = primary
        return primary

    def _handle_attribute(self, die: DWARFDie) -> None:
        if not die.decl_file or not die.decl_line or not die.short_name:
            return

        if spec := die.find("DW_AT_specification"):
            spec = spec.as_referenced_die()
            assert spec.tag in {"DW_TAG_member", "DW_TAG_variable"}, (
                f"Expected DW_TAG_member or DW_TAG_variable, got {spec.tag}"
            )
            return

        variable = Attribute(name=die.short_name)
        ty = die.find("DW_AT_type")
        ty = ty.as_referenced_die().resolve_type_unit_reference()
        if ty.tag == "DW_TAG_const_type" and not is_non_static_member(die):
            inner = ty.find("DW_AT_type")
            inner = inner.as_referenced_die().resolve_type_unit_reference() if inner else None
            if inner is not None and is_closure(inner):
                variable.is_const, ty = True, inner
        defined = in_place_type(ty)
        if defined is not None and not (is_closure(defined) and is_non_static_member(die)):
            # this is an in-place declaration
            variable.type = self._define_in_place(defined)
            variable.qualifiers, variable.declarator = self._declarator(ty, defined)
        else:
            variable.type = self._resolve_type(ty, split=True)

        for attribute in die.attributes:
            if attribute.name in {
                "DW_AT_decl_file",
                "DW_AT_decl_line",
                "DW_AT_name",
                "DW_AT_linkage_name",
                "DW_AT_external",
                "DW_AT_location",
                "DW_AT_declaration",
                "DW_AT_byte_size",
                "DW_AT_data_bit_offset",
                "DW_AT_bit_offset",
                "DW_AT_specification",
                "DW_AT_type",
            }:
                continue

            match attribute.name:
                case "DW_AT_const_value":
                    variable.default_value = self._constant(attribute.value, ty)

                case "DW_AT_alignment":
                    alignment = attribute.value.as_unsigned_constant()
                    natural = self._alignment(ty)
                    if natural is None or alignment >= natural:
                        variable.alignment = alignment
                    elif is_non_static_member(die) and (typedef := self._alignment_typedef(ty)) is not None:
                        self.visit(typedef)
                        if (definition := self._get(typedef)) is not None:
                            definition.alignment = alignment
                        variable.alignment = alignment
                    else:
                        variable.aligned = alignment
                case "DW_AT_accessibility":
                    variable.access = AccessAttribute(attribute.value.as_unsigned_constant())
                case "DW_AT_data_member_location":
                    pass
                case "DW_AT_bit_size":
                    variable.bit_size = attribute.value.as_unsigned_constant()
                case _:
                    self._unhandled_attribute(die, attribute.name)

        template_params: list[DWARFDie] = []
        for child in die.children:
            if child.tag in {
                "DW_TAG_template_type_parameter",
                "DW_TAG_template_value_parameter",
                "DW_TAG_GNU_template_parameter_pack",
                "DW_TAG_GNU_template_template_param",
            }:
                template_params.append(child)
            else:
                self._unhandled_tag(die, child)

        if template_params:
            declaration = copy.copy(variable)
            declaration.default_value = None
            declaration.is_declaration = True
            variable.name = unqualified_name(die)

            variable.template = Template(name="", declaration=declaration)
            for template_param in template_params:
                self.visit(template_param)
                variable.template.parameters.append(self._get(template_param))

        is_lambda = isinstance(variable.type, Struct) and variable.type.call_operator is not None
        if (variable.default_value is not None or is_lambda) and die.parent.tag in {
            "DW_TAG_class_type",
            "DW_TAG_structure_type",
            "DW_TAG_union_type",
        }:
            if ty.tag != "DW_TAG_const_type":
                variable.is_inline = True
            elif encoding(ty) == DW_ATE_FLOAT:
                variable.is_constexpr = True

        self._set(die, variable)

    def _handle_struct(self, die: DWARFDie, ty: typing.Type[Class | Struct | Union]) -> None:
        definition = die.resolve_type_unit_reference()
        if definition != die:
            self.visit(definition)
            struct: Class | Struct | Union = self._get(definition)
        else:
            struct = ty(name=die.short_name, is_closure=is_closure(die))
            struct.is_packed = self._record_layout(die)[1]

        access = AccessAttribute.PRIVATE if isinstance(struct, Class) else AccessAttribute.PUBLIC
        attributes = self._attributes(
            die,
            {
                "DW_AT_name",
                "DW_AT_decl_file",
                "DW_AT_decl_line",
                "DW_AT_byte_size",  # TODO: this can be useful
                "DW_AT_declaration",
                "DW_AT_containing_type",
                "DW_AT_export_symbols",
                "DW_AT_signature",
                "DW_AT_alignment",
                "DW_AT_accessibility",
                "DW_AT_calling_convention",
            },
        )
        if attributes.alignment is not None:
            natural, packed = self._record_layout(die)
            if packed or natural is None or attributes.alignment >= natural:
                struct.alignment = attributes.alignment
            else:
                struct.pack = attributes.alignment
        if attributes.accessibility is not None:
            struct.access = attributes.accessibility
        passed_by_value = attributes.calling_convention == DW_CC_PASS_BY_VALUE

        self._set(die, struct)

        padding = unnamed_bitfields(die, self.context.cu_addr_size)
        overlapping = no_unique_address(die, self._is_empty, self.context.cu_addr_size)
        template_params = []
        linkage_names = set()
        nested_types = []
        for child in die.children:
            if child.tag in MEMBER_TAGS:
                if child.tag in TYPE_TAGS:
                    nested_types.append(child)
                if is_forward_declaration(child) or not child.decl_line:
                    continue

                lines = struct.members[child.decl_line]
                if child.tag == "DW_TAG_subprogram" and (linkage_name := child.find("DW_AT_linkage_name")):
                    if linkage_name.as_string() in linkage_names:
                        continue
                    linkage_names.add(linkage_name.as_string())

                self.visit(child)
                if self._get(child) is None:
                    continue

                member = self._get(child)
                member.parent = struct

                if child.offset in padding:
                    storage, widths = padding[child.offset]
                    member.padding = [f"{self._resolve_type(storage)} : {width}" for width in widths]

                if child.offset in overlapping:
                    member.no_unique_address = True

                if child.tag in {"DW_TAG_member", "DW_TAG_variable"} and child.find("DW_AT_external"):
                    member.is_static = True

                if passed_by_value and child.tag == "DW_TAG_subprogram" and not member.is_deleted:
                    if special_member(child, die):
                        member.is_defaulted = True

                # If no accessibility attribute is present, private access is assumed for members of a
                # class and public access is assumed for members of a structure, union, or interface
                if member.access is None:
                    member.access = access

                if template := member.template:
                    template.parent = struct
                    if template.access is None:
                        template.access = access

                    if template := self._register_template(definition.offset, child.decl_line, template):
                        lines.append(template)

                if definition != die and any(existing is member or existing.merge(member) for existing in lines):
                    continue

                lines.append(member)
                continue

            if child.tag in {
                "DW_TAG_template_type_parameter",
                "DW_TAG_template_value_parameter",
                "DW_TAG_GNU_template_parameter_pack",
                "DW_TAG_GNU_template_template_param",
            }:
                template_params.append(child)
                continue

            match child.tag:
                case "DW_TAG_inheritance":
                    inheritance = self._attributes(
                        child, {"DW_AT_type", "DW_AT_data_member_location", "DW_AT_accessibility", "DW_AT_virtuality"}
                    )
                    base = self._resolve_type(inheritance.type)
                    if inheritance.virtuality is not None:
                        assert inheritance.virtuality != VirtualityAttribute.NONE, "Expected non-NONE virtuality"
                        base = "virtual " + base

                    struct.bases.append((base, inheritance.accessibility))

                case _:
                    self._unhandled_tag(die, child)

        if nested_types:
            self._note_nested_types(die, struct, nested_types, access)

        if struct.is_closure:
            self._rebuild_lambda(die, struct)

        if template_params:
            struct.name = unqualified_name(die)
            declaration = copy.copy(struct)
            declaration.name = declaration.name.split("<", maxsplit=1)[0]
            declaration.bases = []
            declaration.members = {}
            declaration.alignment = None
            declaration.pack = None
            declaration.is_packed = False
            declaration.is_declaration = True

            struct.template = Template(name="", declaration=declaration)
            for template_param in template_params:
                self.visit(template_param)
                struct.template.parameters.append(self._get(template_param))

    def _rebuild_lambda(self, die: DWARFDie, closure: Struct) -> None:
        calls = [child for child in die.children if (child.short_name or "").startswith("operator()")]
        fields = [child for child in die.children if child.tag == "DW_TAG_member"]
        if len(calls) != 1 or calls[0].short_name != "operator()" or any(not field.short_name for field in fields):
            return
        if any(child.tag in PARAMETER_TAGS for child in calls[0].children):
            return
        if (call := self._get(calls[0])) is None:
            return

        for field in fields:
            ty = field.find("DW_AT_type").as_referenced_die()
            if field.short_name == "this":
                closure.captures.append("this" if ty.tag == "DW_TAG_pointer_type" else "*this")
            else:
                prefix = "&" if ty.tag == "DW_TAG_reference_type" else ""
                closure.captures.append(f"/* {self._resolve_type(ty)} */ {prefix}{field.short_name}")
        closure.call_operator = call

    def _alignment(self, die: DWARFDie) -> int | None:
        die = die.resolve_type_unit_reference()
        if (alignment := die.find("DW_AT_alignment")) is not None:
            return alignment.as_unsigned_constant()

        match die.tag:
            case "DW_TAG_base_type":
                size, kind = byte_size(die), encoding(die)
                is_complex = kind == DW_ATE_COMPLEX_FLOAT or kind == DW_ATE_LO_USER and "complex" in die.short_name
                return size // 2 if is_complex else size
            case (
                "DW_TAG_pointer_type"
                | "DW_TAG_reference_type"
                | "DW_TAG_rvalue_reference_type"
                | "DW_TAG_ptr_to_member_type"
            ):
                return self.context.cu_addr_size
            case "DW_TAG_class_type" | "DW_TAG_structure_type" | "DW_TAG_union_type":
                natural, packed = self._record_layout(die)
                return 1 if packed else natural

        ty = die.find("DW_AT_type")
        return self._alignment(ty.as_referenced_die()) if ty is not None else None

    def _record_layout(self, die: DWARFDie) -> tuple[int | None, bool]:
        key = (die.unit.is_type_unit, die.offset)
        if key not in self._layouts:
            self._layouts[key] = record_layout(die, self._member_alignment, self.context.cu_addr_size)
        return self._layouts[key]

    def _member_alignment(self, member: DWARFDie) -> int | None:
        ty = member.find("DW_AT_type").as_referenced_die()
        natural = self._alignment(ty)
        if (required := member.find("DW_AT_alignment")) is None:
            return natural
        required = required.as_unsigned_constant()
        if natural is None or self._alignment_typedef(ty) is not None:
            return required
        return max(required, natural)

    def _alignment_typedef(self, die: DWARFDie) -> DWARFDie | None:
        if self.context.max_version >= 5:
            return None
        die = die.resolve_type_unit_reference()
        while die.tag in {"DW_TAG_const_type", "DW_TAG_volatile_type", "DW_TAG_array_type"} and (
            ty := die.find("DW_AT_type")
        ):
            die = ty.as_referenced_die().resolve_type_unit_reference()
        return die if die.tag == "DW_TAG_typedef" else None

    def _is_empty(self, die: DWARFDie) -> bool:
        die = base_type(die).resolve_type_unit_reference()
        key = (die.unit.is_type_unit, die.offset)
        if key not in self._empty:
            self._empty[key] = is_empty(die, self._is_empty, self.context.cu_addr_size)
        return self._empty[key]

    def _constant(self, value: DWARFFormValue, ty: DWARFDie) -> int | str:
        base = base_type(ty)
        if base.tag == "DW_TAG_enumeration_type":
            signed = is_signed_enum(base)
            number = constant_integer(value, signed)
            name = self._resolve_type(base) if base.short_name else None
            for child in base.children:
                if constant_integer(child.find("DW_AT_const_value"), signed) == number:
                    return f"{name}::{child.short_name}" if name else child.short_name
            return f"{name}({number})" if name else number

        kind, size = encoding(base), byte_size(base)
        if kind == DW_ATE_FLOAT and is_block(value):
            return long_double_literal(value.as_block())
        if kind == DW_ATE_FLOAT and size in (4, 8):
            return float_literal(value.as_constant(), size)

        number = constant_integer(value, kind in {DW_ATE_SIGNED, DW_ATE_SIGNED_CHAR})
        if kind == DW_ATE_BOOLEAN:
            return "true" if number else "false"
        if (prefix := CHARACTER_PREFIXES.get((kind, size))) is not None and 32 <= number < 127:
            character = chr(number)
            return f"{prefix}'\\{character}'" if character in "'\\" else f"{prefix}'{character}'"
        return number

    def _decl_file(self, die: DWARFDie) -> str | None:
        path = die.decl_file
        if path is None:
            return None

        if is_absolute(path):
            return normalize_path(path)

        unit = die.resolve_type_unit_reference().unit
        return normalize_path(path, self._line_table_dirs.get(line_table_offset(unit)))

    def _get(self, die: DWARFDie) -> Any | None:
        key = (die.unit.is_type_unit, die.offset)
        return self._objects.get(key, None)

    def _set(self, die: DWARFDie, obj) -> None:
        key = (die.unit.is_type_unit, die.offset)
        assert key not in self._objects
        self._objects[key] = obj

    def _attributes(self, die: DWARFDie, handled: set[str]) -> Attributes:
        for attribute in die.attributes:
            if attribute.name not in handled:
                self._unhandled_attribute(die, attribute.name)
        return parse_attributes(die)

    def _unhandled_attribute(self, die: DWARFDie, name: str) -> None:
        if self._strict:
            raise ValueError(f"Unhandled attribute {name} on {die.tag} at DIE {die.offset:#x}")

        if (die.tag, name) not in self._skipped_attributes:
            self._skipped_attributes.add((die.tag, name))
            logger.warning(f"Skipped unhandled attribute {name} on {die.tag}, first at DIE {die.offset:#x}")

    def _unhandled_tag(self, parent: DWARFDie, child: DWARFDie) -> None:
        if self._strict:
            raise ValueError(f"Unhandled child tag {child.tag} in {parent.tag} at DIE {child.offset:#x}")

        if (parent.tag, child.tag) not in self._skipped_tags:
            self._skipped_tags.add((parent.tag, child.tag))
            logger.warning(f"Skipped unhandled child tag {child.tag} in {parent.tag}, first at DIE {child.offset:#x}")

    def _resolve_type(self, die: DWARFDie, split=False) -> str | tuple[str, str]:
        unit = die.unit
        die = die.resolve_type_unit_reference()

        key = (die.unit.is_type_unit, die.offset, split)
        if key in self._types:
            return self._types[key]

        self.type_names.record(die)
        name_unnamed = partial(self._name_unnamed, unit)
        printer = DWARFTypePrinter(name_unnamed=name_unnamed)
        if not split:
            printer.append_qualified_name(die)
            ty = str(printer).strip()
            self._types[key] = ty
        else:
            inner = printer.append_qualified_name_before(die)
            before = str(printer).strip()

            printer = DWARFTypePrinter(name_unnamed=name_unnamed)
            printer.append_unqualified_name_after(die, inner)
            after = str(printer).strip()
            self._types[key] = (before, after)

        return self._types[key]

    def _define_in_place(self, die: DWARFDie) -> Class | Struct | Union | Enum:
        self.visit(die)
        value = self._get(die)
        value.is_implicit = True
        return value

    def _declarator(self, ty: DWARFDie, defined: DWARFDie) -> tuple[str, tuple[str, str]]:
        """What a declaration of type ty prints around the definition of defined: the qualifiers before it, and the
        declarator's text before and after the name."""

        def mark(die: DWARFDie) -> str | None:
            return MARK if die == defined else None

        printer = DWARFTypePrinter(name_unnamed=mark)
        inner = printer.append_qualified_name_before(ty)
        head, _, tail = str(printer).strip().partition(MARK)
        printer = DWARFTypePrinter(name_unnamed=mark)
        printer.append_unqualified_name_after(ty, inner)
        after = str(printer).strip()

        printer = DWARFTypePrinter()
        if (parent := defined.parent) is not None:
            printer.append_scopes(parent)
        return head.removesuffix(str(printer)), (tail.strip(), after)

    def _name_unnamed(self, unit: DWARFUnit, die: DWARFDie) -> str | None:
        """The name Clang spells for an unnamed type that a type in unit mentions.

        A template argument in unit spells it in full. Without one, it is named after its line alone, since DWARF
        records no column for a type.
        """
        key = (die.unit.is_type_unit, die.offset)
        if key not in self._unnamed and (unit.is_type_unit, unit.offset) not in self._indexed_units:
            self._indexed_units.add((unit.is_type_unit, unit.offset))
            for unnamed, name in unnamed_spellings(unit).items():
                self._unnamed.setdefault(unnamed, name)
        if key in self._unnamed:
            return self._unnamed[key]

        if die.tag not in TAG_KEYWORDS or not (path := self._decl_file(die)) or not die.decl_line:
            return None
        if is_under(path, self._base_dir):
            path = posixpath.relpath(path, self._base_dir)
        return f"({unnamed_kind(die)} at {path}:{die.decl_line})"
