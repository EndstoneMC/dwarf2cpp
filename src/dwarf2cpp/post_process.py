import re
from itertools import pairwise

from ._dwarf import DWARFDie, DWARFTypePrinter, DWARFUnit

CLASS_TAGS = {"DW_TAG_structure_type", "DW_TAG_class_type", "DW_TAG_union_type"}
PACK_TAG = "DW_TAG_GNU_template_parameter_pack"
PARAMETER_TAGS = {
    "DW_TAG_template_type_parameter",
    "DW_TAG_template_value_parameter",
    "DW_TAG_GNU_template_template_param",
    PACK_TAG,
}
ALIAS_TAGS = {"DW_TAG_typedef", "DW_TAG_template_alias"}
DW_CC_PASS_BY_VALUE = 0x05
QUALIFIED_TAGS = CLASS_TAGS | ALIAS_TAGS | {"DW_TAG_enumeration_type", "DW_TAG_namespace"}
SCOPE_TAGS = CLASS_TAGS | {"DW_TAG_namespace"}
UNNAMED_TAGS = CLASS_TAGS | {"DW_TAG_enumeration_type"}
MODIFIER_TAGS = {
    "DW_TAG_const_type",
    "DW_TAG_volatile_type",
    "DW_TAG_pointer_type",
    "DW_TAG_reference_type",
    "DW_TAG_rvalue_reference_type",
}
TEMPLATE_OWNER_TAGS = SCOPE_TAGS | {"DW_TAG_subprogram", "DW_TAG_lexical_block", "DW_TAG_template_alias", PACK_TAG}
MARK = "\x01"

OPERATORS_WITH_ANGLES = [
    f"operator{symbol}" for symbol in ["<=>", "<<=", ">>=", "->*", "<<", ">>", "<=", ">=", "->", "<", ">"]
]

CHAR_LITERAL = r"'(?:\\.[^'\n]*|[^'\\\n])'"
BRACKETS = re.compile(rf"{CHAR_LITERAL}|[<>()\[\]{{}},]")
ANGLES = re.compile(rf"{CHAR_LITERAL}|[<>;{{}}\n]")
NAME = r"(?:[A-Za-z_]\w*|\(anonymous namespace\))"
TEMPLATE_ID = re.compile(rf"(?<![\w:]){NAME}(?:::{NAME})*<")
NESTED_TEMPLATE_ID = re.compile(rf"::{NAME}(?:::{NAME})*<")

ALIASES = [
    (re.compile(rf"(?<![\w:]){pattern}"), replacement)
    for pattern, replacement in [
        (r"std::basic_string<char(?:, std::char_traits<char>(?:, std::allocator<char>)?)?\s*>", "std::string"),
        (r"std::basic_string_view<char(?:, std::char_traits<char>)?\s*>", "std::string_view"),
        (
            r"std::chrono::time_point<std::chrono::steady_clock"
            r"(?:, std::chrono::duration<long long, std::ratio<1L, 1000000000L> >)?\s*>",
            "std::chrono::steady_clock::time_point",
        ),
        (r"glm::vec<(\d), float(?:, \(glm::qualifier\)0)?>", r"glm::vec\1"),
        (r"glm::vec<(\d), int(?:, \(glm::qualifier\)0)?>", r"glm::ivec\1"),
        (r"glm::mat<(\d), (\d), float(?:, \(glm::qualifier\)0)?>", r"glm::mat\1x\2"),
        (r"Bedrock::Result<(.+?), std::error_code\s*>", r"Bedrock::Result<\1>"),
    ]
]


def printed(die: DWARFDie) -> str:
    printer = DWARFTypePrinter()
    printer.append_qualified_name(die)
    return str(printer).strip()


def split_template_name(text: str) -> tuple[str, list[str]] | None:
    """Split `ns::Box<int, Alloc<int> >` into `ns::Box` and `["int", "Alloc<int>"]`."""
    depth, start, commas = 0, None, []
    for match in BRACKETS.finditer(text):
        token = match.group()
        if token in "<([{":
            if depth == 0:
                start, commas = match.start() if token == "<" else None, []
            depth += 1
        elif token in ">)]}":
            depth -= 1
            if depth < 0:
                return None
        elif token == "," and depth == 1 and start is not None:
            commas.append(match.start())

    if depth or start is None or not text.endswith(">"):
        return None
    if not text[start + 1 : -1].strip():
        return text[:start], []
    return text[:start], [text[a + 1 : b].strip() for a, b in pairwise([start, *commas, len(text) - 1])]


def expand_packs(parameters: list[DWARFDie]) -> list[DWARFDie]:
    """The template parameter DIEs with each pack replaced by its elements, one per template argument."""
    result = []
    for parameter in parameters:
        if parameter.tag == PACK_TAG:
            result += parameter.children
        else:
            result.append(parameter)
    return result


def template_name(name: str) -> str:
    """name without the template argument list that ends it, as in `operator<` for `operator<<int>`."""
    for operator in OPERATORS_WITH_ANGLES:
        if name.startswith(operator) and (split := split_template_name(name[len(operator) :])) and not split[0]:
            return operator
    split = split_template_name(name)
    return split[0] if split else name


def specialization_name(name: str) -> str:
    """name with a space between an operator and its template arguments, as in `operator< <int>`."""
    head = template_name(name)
    if head in OPERATORS_WITH_ANGLES and head.endswith("<") and head != name:
        return f"{head} {name[len(head) :]}"
    return name


def is_invented(name: str | None) -> bool:
    """Is name the one Clang invents for an abbreviated template's `auto` parameter, `x:auto` or `auto:1`?"""
    return bool(name) and (name.endswith(":auto") or name.startswith("auto:"))


def base_type(die: DWARFDie) -> DWARFDie:
    while die.tag in {
        "DW_TAG_typedef",
        "DW_TAG_template_alias",
        "DW_TAG_const_type",
        "DW_TAG_volatile_type",
        "DW_TAG_atomic_type",
    } and (ty := die.find("DW_AT_type")):
        die = ty.as_referenced_die().resolve_type_unit_reference()
    return die


def special_member(function: DWARFDie, record: DWARFDie) -> str | None:
    if record.short_name is None:
        return None

    class_name = record.short_name.split("<", maxsplit=1)[0]
    if function.short_name == f"~{class_name}":
        return "destructor"
    if function.short_name != class_name or any(child.tag in PARAMETER_TAGS for child in function.children):
        return None

    parameters = [
        child
        for child in function.children
        if child.tag == "DW_TAG_formal_parameter" and not child.find("DW_AT_artificial")
    ]
    if len(parameters) != 1:
        return None

    reference = base_type(parameters[0].find("DW_AT_type").as_referenced_die().resolve_type_unit_reference())
    if reference.tag not in {"DW_TAG_reference_type", "DW_TAG_rvalue_reference_type"}:
        return None
    if base_type(reference.find("DW_AT_type").as_referenced_die().resolve_type_unit_reference()) != record:
        return None
    return "copy constructor" if reference.tag == "DW_TAG_reference_type" else "move constructor"


def is_passed_by_value(record: DWARFDie) -> bool:
    return (convention := record.find("DW_AT_calling_convention")) is not None and (
        convention.as_unsigned_constant() == DW_CC_PASS_BY_VALUE
    )


def unqualified_name(die: DWARFDie) -> str:
    """The name of die with its template arguments, which Clang leaves out of variables and simple template names."""
    printer = DWARFTypePrinter()
    printer.append_unqualified_name(die)
    return str(printer).strip()


def template_arguments(die: DWARFDie) -> list[str] | None:
    """The template arguments of a specialization as its name spells them, one per expanded parameter."""
    parameters = expand_packs([c for c in die.children if c.tag in PARAMETER_TAGS])
    split = split_template_name(unqualified_name(die))
    if split is None or len(split[1]) != len(parameters):
        return None
    return split[1]


def spelled_argument(parameter: DWARFDie) -> str | None:
    """The argument of one template parameter DIE as its specialization's name spells it."""
    owner = parameter.parent
    if owner.tag == PACK_TAG:
        owner = owner.parent
    if (arguments := template_arguments(owner)) is None:
        return None
    offsets = [p.offset for p in expand_packs([c for c in owner.children if c.tag in PARAMETER_TAGS])]
    return arguments[offsets.index(parameter.offset)] or None


def unnamed_type(die: DWARFDie | None) -> DWARFDie | None:
    """The unnamed class, union or enum that die is, or reaches through cv-qualifiers, pointers and references."""
    while die is not None:
        die = die.resolve_type_unit_reference()
        if die is None or die.tag not in MODIFIER_TAGS:
            break
        die = value.as_referenced_die() if (value := die.find("DW_AT_type")) else None
    if die is None or die.tag not in UNNAMED_TAGS or die.short_name is not None:
        return None
    return die


def spelled_unnamed(parameter: DWARFDie) -> tuple[DWARFDie, str] | None:
    """The unnamed type a template type parameter's argument names, and the name Clang spells for it there."""
    value = parameter.find("DW_AT_type")
    ty = value.as_referenced_die() if value else None
    if (unnamed := unnamed_type(ty)) is None or (spelled := spelled_argument(parameter)) is None:
        return None

    printer = DWARFTypePrinter(name_unnamed=lambda die: MARK)
    printer.append_qualified_name(ty)
    before, mark, after = str(printer).strip().partition(MARK)
    if not mark or MARK in after or len(spelled) <= len(before) + len(after):
        return None
    if not spelled.startswith(before) or not spelled.endswith(after):
        return None
    return unnamed, spelled[len(before) : len(spelled) - len(after)]


def unnamed_spellings(unit: DWARFUnit) -> dict[tuple[bool, int], str]:
    """The name Clang spells for each unnamed type that a template argument in unit names."""
    spellings = {}
    pending = [unit.unit_die]
    while pending:
        for child in pending.pop().children:
            if child.tag == "DW_TAG_template_type_parameter":
                if found := spelled_unnamed(child):
                    die, name = found
                    spellings.setdefault((die.unit.is_type_unit, die.offset), name)
            elif child.tag in TEMPLATE_OWNER_TAGS:
                pending.append(child)
    return spellings


def closing(text: str, start: int) -> int | None:
    """The end of the template argument list that the `<` just before start opens."""
    depth = 1
    for match in ANGLES.finditer(text, start):
        token = match.group()
        if token == "<":
            depth += 1
        elif token == ">":
            depth -= 1
            if depth == 0:
                return match.end()
        elif not token.startswith("'"):
            return None
    return None


def mentioned(die: DWARFDie) -> list[DWARFDie]:
    """The DIEs whose names the type printer writes when it prints die."""
    dies = []
    if die.tag in QUALIFIED_TAGS and (parent := die.parent) is not None and parent.tag in SCOPE_TAGS:
        dies.append(parent)
    if die.tag not in ALIAS_TAGS and (value := die.find("DW_AT_type")) is not None:
        dies.append(value.as_referenced_die())
    if die.tag == "DW_TAG_ptr_to_member_type" and (value := die.find("DW_AT_containing_type")) is not None:
        dies.append(value.as_referenced_die())

    if die.tag == "DW_TAG_subroutine_type":
        dies += [c for c in die.children if c.tag == "DW_TAG_formal_parameter"]
    elif die.tag == PACK_TAG:
        dies += die.children
    elif die.tag in CLASS_TAGS or die.tag == "DW_TAG_template_alias":
        dies += [c for c in die.children if c.tag in PARAMETER_TAGS]
    return [d for d in dies if d is not None]


class TypeNames:
    """What the DWARF behind the printed type names proves about them.

    The visitor records every type DIE it prints; once the visit is done, cleanup() shortens rendered text with it.
    """

    def __init__(self) -> None:
        self.without_defaults: dict[str, str] = {}
        self.inline_namespaces: dict[str, str] = {}
        self.enumerators: dict[str, dict[int, str]] = {}
        self._heads: set[str] = set()
        self._seen: set[tuple[bool, int]] = set()
        self._shortened: dict[str, str] = {}
        self._inline_pattern: re.Pattern | None = None
        self._enumerator_pattern: re.Pattern | None = None

    def cleanup(self, text: str) -> str:
        """text, a type name or a whole header, with every name shortened as far as the DWARF proves equivalent."""
        text = self.drop_defaults(text)
        text = self.name_enumerators(text)
        text = self.drop_inline_namespaces(text)
        for pattern, replacement in ALIASES:
            text = pattern.sub(replacement, text)
        return text

    def record(self, die: DWARFDie) -> None:
        """Record die and every type its printed name mentions."""
        pending = [die]
        while pending:
            die = pending.pop()
            die = die.resolve_type_unit_reference() or die
            key = (die.unit.is_type_unit, die.offset)
            if key in self._seen:
                continue
            self._seen.add(key)

            if die.tag in CLASS_TAGS:
                self._record_specialization(die)
            elif die.tag == "DW_TAG_namespace" and die.short_name and die.find("DW_AT_export_symbols") is not None:
                self._record_inline_namespace(die)
            pending += mentioned(die)

    def _record_specialization(self, die: DWARFDie) -> None:
        """Map the specialization's name to the same name without its trailing defaulted arguments."""
        parameters = [c for c in die.children if c.tag in PARAMETER_TAGS]
        text = printed(die)
        if not parameters or not (split := split_template_name(text)):
            return

        head, arguments = split
        if len(arguments) != len(expand_packs(parameters)):
            return

        defaulted = 0
        for parameter in reversed(parameters):
            if parameter.tag == PACK_TAG or parameter.find("DW_AT_default_value") is None:
                break
            defaulted += 1

        short = f"{head}<{', '.join(arguments[: len(arguments) - defaulted])}>"
        if defaulted and len(short) < len(self.without_defaults.get(text, text)):
            self.without_defaults[text] = short
            self._heads.add(text[: text.index("<")])
            self._shortened.clear()

    def _record_inline_namespace(self, die: DWARFDie) -> None:
        names, kept = [], []
        while die is not None and die.tag == "DW_TAG_namespace":
            name = die.short_name or "(anonymous namespace)"
            names.insert(0, name)
            if not die.short_name or die.find("DW_AT_export_symbols") is None:
                kept.insert(0, name)
            die = die.parent
        self.inline_namespaces["::".join(names) + "::"] = "".join(f"{name}::" for name in kept)
        self._inline_pattern = None

    def drop_defaults(self, text: str) -> str:
        """text with every recorded specialization's trailing defaulted arguments dropped."""
        parts, position = [], 0
        while match := TEMPLATE_ID.search(text, position):
            key = self._specialization_at(text, match)
            if key is None:
                parts.append(text[position : match.end()])
                position = match.end()
            else:
                parts += [text[position : match.start()], self._shorten(key)]
                position = match.start() + len(key)
        parts.append(text[position:])
        return "".join(parts)

    def _specialization_at(self, text: str, match: re.Match) -> str | None:
        """The longest recorded specialization name that starts where match does."""
        if match.group()[:-1] not in self._heads:
            return None

        ends = []
        end = closing(text, match.end())
        while end is not None:
            ends.append(end)
            nested = NESTED_TEMPLATE_ID.match(text, end)
            end = closing(text, nested.end()) if nested else None
        for end in reversed(ends):
            if (key := text[match.start() : end]) in self.without_defaults:
                return key
        return None

    def _shorten(self, key: str) -> str:
        if key not in self._shortened:
            self._shortened[key] = self.drop_defaults(self.without_defaults[key])
        return self._shortened[key]

    def record_enumerators(self, die: DWARFDie, values: list[tuple[str, int]]) -> None:
        """Map each value of the enum to its first enumerator, qualified as Clang qualifies it."""
        enum = printed(die)
        scope = enum if die.find("DW_AT_enum_class") is not None else enum.rpartition("::")[0]
        names = self.enumerators.setdefault(enum, {})
        for name, value in values:
            names.setdefault(value, f"{scope}::{name}" if scope else name)
        self._enumerator_pattern = None

    def name_enumerators(self, text: str) -> str:
        """text with every cast form `(E)N` of a recorded enum E replaced by E's enumerator of value N."""
        if not self.enumerators:
            return text
        if self._enumerator_pattern is None:
            names = sorted(self.enumerators, key=len, reverse=True)
            self._enumerator_pattern = re.compile(r"\((" + "|".join(map(re.escape, names)) + r")\)(-?\d+)")
        return self._enumerator_pattern.sub(
            lambda match: self.enumerators[match.group(1)].get(int(match.group(2)), match.group()), text
        )

    def drop_inline_namespaces(self, text: str) -> str:
        if not self.inline_namespaces:
            return text
        if self._inline_pattern is None:
            names = sorted(self.inline_namespaces, key=len, reverse=True)
            self._inline_pattern = re.compile(r"(?<![\w:])(?:" + "|".join(map(re.escape, names)) + ")")
        return self._inline_pattern.sub(lambda match: self.inline_namespaces[match.group()], text)
