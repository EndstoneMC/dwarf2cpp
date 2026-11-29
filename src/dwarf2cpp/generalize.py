"""Rebuild the primary definition of a class template from its instantiations.

Clang writes no DWARF for a template, only for each specialization it instantiated, with the template
arguments already substituted into every member. This module undoes the substitution:

1. Every member type of every instantiation is read into a small tree, a `Term`.
2. The Terms at the same spot in all instantiations are compared, top-down.
3. Where every instantiation holds one parameter's argument, the spot becomes that parameter.
4. Where they agree otherwise, the Term is kept; where they disagree, generalization fails.

Facts from Clang's source this relies on (LLVM 22):

- Parameter names on a specialization are the primary template's, even for a partial specialization
  (clang/lib/CodeGen/CGDebugInfo.cpp, GetTemplateArgs(const RecordDecl *)).
- Every user-declared non-template member function is in every instantiation, used or not
  (CGDebugInfo.cpp, CollectCXXMemberFunctions walks decls()). Member template specializations and nested
  types appear only where used, so for those the union over the instantiations is taken.
- An explicit instantiation moves the class's DW_AT_decl_line to its own statement
  (clang/lib/Sema/SemaTemplate.cpp, ActOnExplicitInstantiation), but its members keep the pattern's lines,
  so instantiations are grouped by their members' lines.

A template seen with only one distinct argument list is not generalized: nothing tells `T` from `int`.
Where two or more instantiations leave a spot ambiguous, the spot becomes the parameter.

The specializations of an alias template generalize the same way, from the types they alias, and
those of a variable template from their types.
"""

import re
from collections import defaultdict
from collections.abc import Callable
from dataclasses import dataclass, field

from ._dwarf import DWARFContext, DWARFDie
from .filters import do_insert_name
from .models import Attribute, Object
from .post_process import (
    CLASS_TAGS,
    PARAMETER_TAGS,
    expand_packs,
    is_passed_by_value,
    printed,
    special_member,
    spelled_argument,
    split_template_name,
    unqualified_name,
)

PARAM_KINDS = {
    "DW_TAG_template_type_parameter": "type",
    "DW_TAG_template_value_parameter": "value",
    "DW_TAG_GNU_template_template_param": "template",
    "DW_TAG_GNU_template_parameter_pack": "pack",
}
TYPE_OPERATORS = {
    "DW_TAG_pointer_type": "*",
    "DW_TAG_reference_type": "&",
    "DW_TAG_rvalue_reference_type": "&&",
    "DW_TAG_const_type": "const",
    "DW_TAG_volatile_type": "volatile",
    "DW_TAG_restrict_type": "__restrict",
    "DW_TAG_atomic_type": "_Atomic",
}


@dataclass(frozen=True)
class Term:
    """One node of a type.

    op is one of:
        "name"      a type printed as a whole (`int`, `size_t`, `ns::Point`); `name` holds it
        "value"     a constant template argument or array bound; `name` holds the number
        "template"  the name of a template (`ns::Box`), the head of a "<>" Term
        "<>"        a template specialization; args = (head, *arguments)
        "::"        a type nested in a class; `name` is its own name, args = (enclosing class,)
        "*", "&", "&&", "const", "volatile", ...   a type operator applied to args[0]
        "[]"        an array; args = (element, bound) or (element,) when unbounded
        "()"        a function type; args = (return type, *parameter types), `name` holds its cv-qualifiers
        "::*"       a pointer to member; args = (member type, class)
        "param"     a template parameter, only in generalized Terms; `name` is the parameter
        "..."       a pack expansion, only in generalized Terms; args = (pattern,)

    text is how the type prints in one instantiation. Two spots match when their texts match.
    """

    op: str
    name: str = ""
    args: tuple["Term", ...] = ()
    text: str = field(default="", compare=False)


@dataclass
class Param:
    """A template parameter and its argument in each instantiation."""

    name: str
    kind: str  # "type", "value", "template" or "pack"
    values: list[Term | tuple[Term, ...]]  # one per instantiation; a pack holds a tuple
    element: str = ""  # for a pack, the kind of its elements, when any instantiation has one
    value_type: list[Term] = field(default_factory=list)  # the type of a value parameter, per instantiation
    defaults: dict[int, Term] = field(default_factory=dict)  # instantiation index -> defaulted argument


def literal_value(text: str) -> str | None:
    """The integer a printed template argument stands for: `2UL`, `true`, `'a'` or `(ns::Color)1`."""
    text = re.sub(r"^\([^()]*\)", "", text)
    if text in {"true", "false"}:
        return str(int(text == "true"))
    if re.fullmatch(r"'.'", text):
        return str(ord(text[1]))
    if match := re.fullmatch(r"(-?\d+)[uUlL]*", text):
        return match.group(1)
    return None


class TermReader:
    """Reads types from DIEs into Terms."""

    def read(self, die: DWARFDie | None) -> Term:
        if die is None:
            return Term("name", "void", text="void")

        die = die.resolve_type_unit_reference()
        tag = die.tag

        if tag in TYPE_OPERATORS:
            return Term(TYPE_OPERATORS[tag], args=(self.read(self.type_of(die)),), text=printed(die))

        if tag == "DW_TAG_array_type" and not die.find("DW_AT_GNU_vector"):
            return self.read_array(die)

        if tag == "DW_TAG_subroutine_type":
            return self.read_function(die)

        if tag == "DW_TAG_ptr_to_member_type":
            owner = die.find("DW_AT_containing_type").as_referenced_die()
            return Term("::*", args=(self.read(self.type_of(die)), self.read(owner)), text=printed(die))

        if tag in CLASS_TAGS or tag in {"DW_TAG_enumeration_type", "DW_TAG_typedef"}:
            return self.read_named(die)

        return Term("name", printed(die), text=printed(die))

    def read_function(self, die: DWARFDie) -> Term:
        """A function type; for a member function, its artificial `this` parameter becomes its cv-qualifiers."""
        children = [c for c in die.children if c.tag in {"DW_TAG_formal_parameter", "DW_TAG_unspecified_parameters"}]
        qualifiers = ""
        if children and children[0].find("DW_AT_artificial"):
            qualifiers = ("const " if is_const_method(die) else "") + ("volatile" if is_volatile_method(die) else "")
            children = children[1:]
        parameters = [
            Term("name", "...", text="...") if c.tag == "DW_TAG_unspecified_parameters" else self.read(self.type_of(c))
            for c in children
        ]
        return Term("()", qualifiers.strip(), args=(self.read(self.type_of(die)), *parameters), text=printed(die))

    def read_array(self, die: DWARFDie) -> Term:
        element = self.read(self.type_of(die))
        bounds = []
        for child in die.children:
            if child.tag != "DW_TAG_subrange_type":
                continue
            if count := child.find("DW_AT_count"):
                bounds.append(str(count.as_unsigned_constant()))
            elif upper := child.find("DW_AT_upper_bound"):
                bounds.append(str(upper.as_constant() + 1))
            else:
                bounds.append(None)

        term = element
        for bound in reversed(bounds):
            args = (term,) if bound is None else (term, Term("value", bound, text=bound))
            term = Term("[]", args=args)
        return Term(term.op, term.name, term.args, text=printed(die))

    def read_named(self, die: DWARFDie) -> Term:
        text = printed(die)
        parent = die.parent
        scope = self.read(parent) if parent is not None and parent.tag in CLASS_TAGS else None
        parameters = [c for c in die.children if c.tag in PARAMETER_TAGS]
        split = split_template_name(text) if die.tag in CLASS_TAGS else None

        if split and (parameters or die.find("DW_AT_declaration")):
            head_text, argument_texts = split
            if scope is not None:
                head = Term("::", head_text.rsplit("::", 1)[-1], (scope,), text=head_text)
            else:
                head = Term("template", head_text, text=head_text)

            if parameters:
                arguments = [self.read_argument(p) for p in expand_packs(parameters)]
            else:
                arguments = [self.parse_argument(t) for t in argument_texts]
            return Term("<>", args=(head, *arguments), text=text)

        if scope is not None:
            return Term("::", die.short_name or "", (scope,), text=text)
        return Term("name", text, text=text)

    def read_argument(self, die: DWARFDie) -> Term:
        """The argument a template parameter DIE was given."""
        match die.tag:
            case "DW_TAG_template_type_parameter":
                return self.read(self.type_of(die))
            case "DW_TAG_template_value_parameter":
                value = die.find("DW_AT_const_value")
                spelled = spelled_argument(die)
                if value and not value.form.startswith("DW_FORM_block"):
                    number = str(value.as_constant())
                    return Term("value", spelled or number, text=spelled or number)
                if spelled:
                    return Term("value", spelled, text=spelled)
                opaque = f"<{die.offset:#x}>"
                return Term("value", opaque, text=opaque)
            case "DW_TAG_GNU_template_template_param":
                name = die.find("DW_AT_GNU_template_name").as_string()
                return Term("template", name, text=name)
        raise ValueError(f"Unexpected template parameter {die.tag}")

    def parse_argument(self, text: str) -> Term:
        """An argument read from a declaration's name, where Clang wrote no parameter DIEs."""
        if (number := literal_value(text)) is not None:
            return Term("value", number, text=number)
        if split := split_template_name(text):
            head, arguments = split
            return Term("<>", args=(Term("template", head, text=head), *map(self.parse_argument, arguments)), text=text)
        return Term("name", text, text=text)

    @staticmethod
    def type_of(die: DWARFDie) -> DWARFDie | None:
        if attribute := die.find("DW_AT_type"):
            return attribute.as_referenced_die()
        return None


class Generalizer:
    """Generalizes Terms that sit at the same spot in several instantiations."""

    def __init__(self, params: list[Param]):
        self.params = params

    def term(self, column: list[Term]) -> Term | None:
        """One Term for the column, with parameters in place of their arguments, or None."""
        texts = [t.text for t in column]
        for param in self.params:
            if param.kind != "pack" and texts == [v.text for v in param.values]:
                return Term("param", param.name)

        first = column[0]
        if any(t.op != first.op or t.name != first.name or len(t.args) != len(first.args) for t in column):
            if all(t.op == "<>" for t in column) and all(t.args[0] == first.args[0] for t in column):
                return self.template_with_pack(column)
            return None

        args = self.terms([t.args for t in column])
        if args is None:
            return None
        return Term(first.op, first.name, tuple(args))

    def terms(self, rows: list[tuple[Term, ...]]) -> list[Term] | None:
        """Generalize lists position by position; lists of different lengths must be one pack."""
        if any(len(row) != len(rows[0]) for row in rows):
            return self.pack_expansion(rows)

        result = []
        for i in range(len(rows[0])):
            term = self.term([row[i] for row in rows])
            if term is None:
                return None
            result.append(term)
        return result

    def pack_expansion(self, rows: list[tuple[Term, ...]]) -> list[Term] | None:
        """A list whose every row is one pack's arguments becomes `Ts...`."""
        for param in self.params:
            if param.kind == "pack":
                if [[t.text for t in row] for row in rows] == [[v.text for v in pack] for pack in param.values]:
                    return [Term("...", args=(Term("param", param.name),))]
        return None

    def template_with_pack(self, column: list[Term]) -> Term | None:
        head = self.term([t.args[0] for t in column])
        rest = self.pack_expansion([t.args[1:] for t in column])
        if head is None or rest is None:
            return None
        return Term("<>", args=(head, *rest))


def least_general(rows: list[tuple[Term, ...]], names: list[str]) -> tuple[list[Term], list[Param]]:
    """Anti-unify argument lists with no parameters given: where the rows differ, a new parameter.

    The result describes a partial specialization: `Holder<int *>` and `Holder<double *>` give
    `<T *>` with T = int, double. A spot is named after the primary's parameter at that position.
    """
    created: dict[tuple[str, ...], Param] = {}

    def walk(column: list[Term], position: int) -> Term:
        first = column[0]
        if all(t.text == first.text for t in column) and first.text:
            return first
        if all(t.op == first.op and t.name == first.name and len(t.args) == len(first.args) for t in column):
            if first.args:
                return Term(
                    first.op,
                    first.name,
                    tuple(walk([t.args[i] for t in column], position) for i in range(len(first.args))),
                )
        key = tuple(t.text for t in column)
        if key not in created:
            name = (
                names[position]
                if names[position] not in {p.name for p in created.values()}
                else f"{names[position]}{len(created)}"
            )
            kind = "value" if first.op == "value" else "template" if first.op == "template" else "type"
            created[key] = Param(name, kind, list(column))
        return Term("param", created[key].name)

    arguments = [walk([row[i] for row in rows], i) for i in range(len(rows[0]))]
    return arguments, list(created.values())


@dataclass
class Instance:
    """One specialization of a class template, as written in one DWARF unit."""

    die: DWARFDie
    text: str
    head: str
    arguments: tuple[Term, ...]


def read_params(dies: list[DWARFDie], reader: TermReader) -> list[Param] | None:
    """The template parameters of specializations of one template, with each one's arguments.

    None when the specializations disagree on the number or kinds of parameters.
    """
    params: list[Param] = []
    for index, owner in enumerate(dies):
        children = [c for c in owner.children if c.tag in PARAMETER_TAGS]
        if index == 0:
            params = [Param(c.short_name or f"T{i}", PARAM_KINDS[c.tag], []) for i, c in enumerate(children)]
        if [p.kind for p in params] != [PARAM_KINDS[c.tag] for c in children]:
            return None

        for param, die in zip(params, children):
            if param.kind == "pack":
                param.values.append(tuple(reader.read_argument(c) for c in die.children))
                for child in die.children:
                    param.element = PARAM_KINDS[child.tag]
                    if param.element == "value":
                        param.value_type.append(reader.read(TermReader.type_of(child)))
                continue

            param.values.append(reader.read_argument(die))
            if param.kind == "value":
                param.value_type.append(reader.read(TermReader.type_of(die)))
            if die.find("DW_AT_default_value"):
                param.defaults[index] = param.values[-1]
    return params


def pattern_lines(die: DWARFDie) -> tuple[int, ...]:
    """The source lines of the members every instantiation of one pattern has."""
    lines = set()
    for child in die.children:
        if child.tag in {"DW_TAG_member", "DW_TAG_variable"} and child.decl_line:
            lines.add(child.decl_line)
        elif child.tag == "DW_TAG_subprogram" and child.decl_line and not child.find("DW_AT_artificial"):
            if not any(c.tag in PARAMETER_TAGS for c in child.children):
                lines.add(child.decl_line)
    return tuple(sorted(lines))


@dataclass
class Index:
    """What generalization needs from the whole object, collected in one walk over its units."""

    # (template name, file) -> member lines of one pattern -> its specializations
    templates: dict[tuple[str, str], dict[tuple, list[Instance]]] = field(
        default_factory=lambda: defaultdict(lambda: defaultdict(list))
    )
    # linkage name of a member function -> parameter names, which Clang writes on definitions only
    parameter_names: dict[str, list[str]] = field(default_factory=dict)
    # a class defined in a type unit -> members the compile units add to their declaration of it
    # (implicit members, member template specializations and nested types, CGDebugInfo.cpp
    # CollectCXXMemberFunctions)
    unit_members: dict[str, list[DWARFDie]] = field(default_factory=lambda: defaultdict(list))
    # a specialization -> every DIE that defines it, or declares it for a type unit, in any unit
    dies: dict[str, list[DWARFDie]] = field(default_factory=lambda: defaultdict(list))
    # (template name, file, line) of an alias or variable template -> its specializations -> their DIEs
    aliases: dict[tuple[str, str, int], dict[str, list[DWARFDie]]] = field(
        default_factory=lambda: defaultdict(lambda: defaultdict(list))
    )
    variables: dict[tuple[str, str, int], dict[str, list[DWARFDie]]] = field(
        default_factory=lambda: defaultdict(lambda: defaultdict(list))
    )

    def children(self, die: DWARFDie) -> list[DWARFDie]:
        return [*die.children, *self.unit_members.get(printed(die), [])]


def index_object(context: DWARFContext) -> Index:
    index = Index()
    reader = TermReader()
    seen = set()

    def visit(die: DWARFDie) -> None:
        for child in die.children:
            if child.tag in CLASS_TAGS and child.find("DW_AT_signature"):
                text = printed(child.resolve_type_unit_reference())
                index.unit_members[text].extend(child.children)
                index.dies[text].append(child)
            elif child.tag in CLASS_TAGS and not child.find("DW_AT_declaration"):
                add_instance(die, child)
            elif child.tag == "DW_TAG_template_alias":
                add_specialization(index.aliases, child)
            elif child.tag == "DW_TAG_variable" and not child.find("DW_AT_specification"):
                add_specialization(index.variables, child)
            elif child.tag == "DW_TAG_subprogram" and (specification := child.find("DW_AT_specification")):
                if linkage_name := specification.as_referenced_die().linkage_name:
                    index.parameter_names[linkage_name] = [p.short_name or "" for p in explicit_parameters(child)]

            if child.tag in CLASS_TAGS | {"DW_TAG_namespace"}:
                visit(child)

    def add_instance(parent: DWARFDie, die: DWARFDie) -> None:
        text = printed(die)
        index.dies[text].append(die)
        if text in seen or not any(c.tag in PARAMETER_TAGS for c in die.children):
            return
        # a template nested in a specialization is rebuilt inside its enclosing template
        if parent.tag in CLASS_TAGS and any(c.tag in PARAMETER_TAGS for c in parent.children):
            return
        if split := split_template_name(text):
            seen.add(text)
            instance = Instance(die, text, split[0], reader.read(die).args[1:])
            index.templates[(split[0], die.decl_file or "")][pattern_lines(die) or (die.decl_line,)].append(instance)

    def add_specialization(table: dict[tuple[str, str, int], dict[str, list[DWARFDie]]], die: DWARFDie) -> None:
        text = unqualified_name(die)
        if any(c.tag in PARAMETER_TAGS for c in die.children) and (split := split_template_name(text)):
            table[(split[0], die.decl_file or "", die.decl_line or 0)][text].append(die)

    for unit in [*context.info_section_units, *context.types_section_units]:
        visit(unit.unit_die)
    return index


class ClassTemplate:
    """The instantiations of one pattern of a class template, and the definition they share.

    The specializations of an alias or variable template use it too, for its parameters and declarators.
    """

    def __init__(self, instances: list[Instance], primary: bool, index: Index):
        self.instances = instances
        self.index = index
        self.reader = TermReader()
        self.head = instances[0].head
        self.short_name = self.head.rsplit("::", 1)[-1]
        self.scope = self.head[: -len(self.short_name)]
        first = instances[0].die
        self.kind = kind_of(first)
        self.default_access = "private" if self.kind == "class" else "public"

        self.params = read_params([i.die for i in instances], self.reader)
        self.arguments: list[Term] | None = None
        if not primary:
            names = [p.name for p in self.params]
            rows = [tuple(i.arguments) for i in instances]
            if len({len(r) for r in rows}) == 1 and len(rows[0]) == len(names):
                self.arguments, self.params = least_general(rows, names)

    def rebuild(self) -> str | None:
        """The generalized definition as C++, or None when some member does not generalize.

        Nothing is dropped: a template that does not generalize is kept as its specializations, and a
        static member whose value differs between them keeps each value as a specialization of that member.
        """
        dies = [i.die for i in self.instances]
        if self.params is None or not all(printable(self.index, d) for d in dies):
            return None
        generalizer = Generalizer(self.params)
        self.after: list[str] = []
        header = self.template_header(self.params)

        name = self.short_name
        if self.arguments is not None:
            name += "<" + ", ".join(self.render(a) for a in self.arguments) + ">"

        bases = []
        rows = [[c for c in d.children if c.tag == "DW_TAG_inheritance"] for d in dies]
        if len({len(row) for row in rows}) != 1:
            return None
        for column in zip(*rows):
            base = generalizer.term([self.reader.read(TermReader.type_of(c)) for c in column])
            if base is None:
                return None
            access = access_of(column[0], self.default_access)
            prefix = "virtual " if column[0].find("DW_AT_virtuality") else ""
            prefix += "" if access == self.default_access else f"{access} "
            bases.append(prefix + self.render(base))

        body = self.members(dies, generalizer, self.short_name, self.default_access)
        if body is None:
            return None

        lines = [header, f"{self.kind} {name}" + (" : " + ", ".join(bases) if bases else "") + " {"]
        lines += [line if line in {"public:", "private:", "protected:"} else f"    {line}" for line in body]
        lines.append("};")
        return "\n".join(lines + self.after)

    def template_header(self, params: list[Param], outer: list[Param] = ()) -> str:
        """`template<...>` for params; defaults and value types may refer to outer and earlier params."""
        parts = []
        for position, param in enumerate(params):
            earlier = Generalizer([*outer, *params[:position]])
            match param.kind:
                case "type":
                    part = f"typename {param.name}"
                case "template":
                    part = f"template<typename...> class {param.name}"
                case "value":
                    value_type = earlier.term(param.value_type) if param.value_type else None
                    part = self.render(value_type, param.name) if value_type else f"auto {param.name}"
                case _:
                    types = {t.text for t in param.value_type}
                    if param.element == "value":
                        part = f"{types.pop() if len(types) == 1 else 'auto'}... {param.name}"
                    elif param.element == "template":
                        part = f"template<typename...> class... {param.name}"
                    else:
                        part = f"typename... {param.name}"

            if param.defaults:
                rows = sorted(param.defaults)
                defaulted = Generalizer([Param(p.name, p.kind, [p.values[i] for i in rows]) for p in earlier.params])
                default = defaulted.term([param.defaults[i] for i in rows]) or param.defaults[rows[0]]
                part += f" = {self.render(default)}"
            parts.append(part)
        return "template<" + ", ".join(parts) + ">"

    def members(self, dies: list[DWARFDie], generalizer: Generalizer, name: str, access: str) -> list[str] | None:
        """The member declarations of one class, in source order, with access labels."""
        by_key: dict[tuple, list[tuple[int, DWARFDie]]] = defaultdict(list)
        order: list[tuple] = []
        for row, die in enumerate(dies):
            keys = set()
            for child in self.index.children(die):
                key = self.member_key(child)
                if key is None or key in keys:
                    continue
                keys.add(key)
                if key not in by_key:
                    order.append(key)
                by_key[key].append((row, child))

        lines, default_access = [], access
        for key in sorted(order, key=lambda k: k[1]):
            rows = by_key[key]
            kind = key[0]
            if kind in {"field", "static", "method"} and len(rows) != len(dies):
                return None

            member_access = access_of(rows[0][1], default_access)
            if member_access != access:
                lines.append(f"{member_access}:")
                access = member_access

            match kind:
                case "field" | "static":
                    line = self.data_member(rows, generalizer)
                case "method":
                    line = self.method(rows, generalizer, name)
                case "member template":
                    line = self.member_template(rows, name)
                case _:
                    line = self.nested_type(rows)
            if line is None:
                return None
            lines.extend(line.splitlines())
        return lines

    @staticmethod
    def member_key(child: DWARFDie) -> tuple | None:
        line = child.decl_line or 0
        match child.tag:
            case "DW_TAG_member" | "DW_TAG_variable" if not child.decl_line:
                return None
            case "DW_TAG_member" if child.find("DW_AT_external"):
                return ("static", line, child.short_name)
            case "DW_TAG_member":
                return ("field", line, child.short_name)
            case "DW_TAG_variable":
                return ("static", line, child.short_name)
            case "DW_TAG_subprogram" if not child.find("DW_AT_artificial") and child.short_name:
                if any(c.tag in PARAMETER_TAGS for c in child.children):
                    return ("member template", line, child.short_name.split("<", 1)[0])
                return ("method", line, child.short_name)
            case tag if tag in CLASS_TAGS and child.short_name and not child.find("DW_AT_declaration"):
                return ("nested", line, child.short_name.split("<", 1)[0])
        return None

    def data_member(self, rows: list[tuple[int, DWARFDie]], generalizer: Generalizer) -> str | None:
        dies = [d for _, d in rows]
        term = self.rows_generalizer(rows, generalizer).term([self.reader.read(TermReader.type_of(d)) for d in dies])
        if term is None:
            return None

        name = dies[0].short_name
        line = self.render(term, name)
        if dies[0].tag == "DW_TAG_variable" or dies[0].find("DW_AT_external"):
            line = "static " + line
            values = [v.as_constant() if (v := d.find("DW_AT_const_value")) else None for d in dies]
            if len(set(values)) == 1 and values[0] is not None:
                line += f" = {values[0]}"
            else:
                for die, value in zip(dies, values):
                    if value is not None:
                        declarator = render(self.reader.read(TermReader.type_of(die)), f"{printed(die.parent)}::{name}")
                        self.after.append(f"template<> {declarator} = {value};")
        if bits := dies[0].find("DW_AT_bit_size"):
            line += f" : {bits.as_unsigned_constant()}"
        return line + ";"

    def method(
        self, rows: list[tuple[int, DWARFDie]], generalizer: Generalizer, owner: str, prefix: str = ""
    ) -> str | None:
        dies = [d for _, d in rows]
        generalizer = self.rows_generalizer(rows, generalizer)
        name = dies[0].short_name.split("<", 1)[0]

        parameter_rows = [tuple(self.reader.read(TermReader.type_of(p)) for p in explicit_parameters(d)) for d in dies]
        parameters = generalizer.terms(parameter_rows)
        returns = generalizer.term([self.reader.read(TermReader.type_of(d)) for d in dies])
        if parameters is None or returns is None:
            return None

        names = next(
            (self.index.parameter_names[n] for d in dies if (n := d.linkage_name) in self.index.parameter_names), []
        )
        names = names or [p.short_name or "" for p in explicit_parameters(dies[0])]
        if len(parameters) != len(names):
            names = [names[0] if names else ""] * len(parameters)
        rendered = ", ".join(self.render(t, n) for t, n in zip(parameters, names))

        is_structor = name in {owner, f"~{owner}"}
        line = f"{name}({rendered})" if is_structor else self.render(returns, f"{name}({rendered})")
        if any(c.tag == "DW_TAG_unspecified_parameters" for c in dies[0].children):
            line = line.replace(f"{name}({rendered})", f"{name}({rendered + ', ' if rendered else ''}...)", 1)
        first = dies[0]
        qualifiers = [
            "const" if is_const_method(first) else "",
            "volatile" if is_volatile_method(first) else "",
            "&" if first.find("DW_AT_reference") else "&&" if first.find("DW_AT_rvalue_reference") else "",
        ]
        line = " ".join([line, *filter(None, qualifiers)])
        if virtuality := first.find("DW_AT_virtuality"):
            line = "virtual " + line + (" = 0" if virtuality.as_unsigned_constant() == 2 else "")
        if first.find("DW_AT_deleted"):
            line += " = delete"
        elif any(is_passed_by_value(d.parent) and special_member(d, d.parent) for d in dies):
            line += " = default"
        if not has_this(first):
            line = "static " + line
        if first.find("DW_AT_explicit"):
            line = "explicit " + line
        if first.find("DW_AT_noreturn"):
            line = "[[noreturn]] " + line
        return prefix + line + ";"

    def member_template(self, rows: list[tuple[int, DWARFDie]], owner: str) -> str | None:
        """A member function template: each specialization of it in each instantiation is one row."""
        outer = self.rows_params(rows)
        own = read_params([d for _, d in rows], self.reader)
        if own is None:
            return None
        header = self.template_header(own, outer)
        rows = [(i, d) for i, (_, d) in enumerate(rows)]
        return self.method(rows, Generalizer(outer + own), owner, prefix=header + "\n")

    def nested_type(self, rows: list[tuple[int, DWARFDie]]) -> str | None:
        """A class nested in the template, rebuilt from the instantiations that use it.

        A nested class template brings its own parameters; each of its specializations is one row.
        """
        dies = [d for _, d in rows]
        name = dies[0].short_name.split("<", 1)[0]
        kind = kind_of(dies[0])
        outer = self.rows_params(rows)
        own = read_params(dies, self.reader)
        if own is None:
            return None

        access = "private" if kind == "class" else "public"
        body = self.members(dies, Generalizer(outer + own), name, access)
        if body is None:
            return None
        header = [self.template_header(own, outer)] if own else []
        return "\n".join([*header, f"{kind} {name} {{", *[f"    {line}" for line in body], "};"])

    def rows_params(self, rows: list[tuple[int, DWARFDie]]) -> list[Param]:
        """The class's parameters, with the arguments of the instantiations the rows came from."""
        return [Param(p.name, p.kind, [p.values[i] for i, _ in rows], element=p.element) for p in self.params]

    def rows_generalizer(self, rows: list[tuple[int, DWARFDie]], generalizer: Generalizer) -> Generalizer:
        indices = [i for i, _ in rows]
        if indices == list(range(len(indices))) and all(len(p.values) == len(indices) for p in generalizer.params):
            return generalizer
        return Generalizer([Param(p.name, p.kind, [p.values[i] for i in indices]) for p in generalizer.params])

    def alias(self) -> str | None:
        """The alias template the specializations share, or None when their targets do not generalize."""
        if self.params is None:
            return None
        target = Generalizer(self.params).term([self.reader.read(TermReader.type_of(i.die)) for i in self.instances])
        if target is None:
            return None
        return f"{self.template_header(self.params)}\nusing {self.short_name} = {self.render(target)}"

    def variable_type(self) -> tuple[str, str] | None:
        """The type the variable template's specializations share, or None when it does not generalize."""
        if self.params is None:
            return None
        term = Generalizer(self.params).term([self.reader.read(TermReader.type_of(i.die)) for i in self.instances])
        return None if term is None else split(term, self)

    def instantiation(self, instance: Instance) -> str:
        """The explicit instantiation of instance, or for an implicit one the declaration that keeps it on record."""
        keyword = "template" if is_explicit(instance) else "extern template"
        return f"{keyword} {kind_of(instance.die)} {instance.text.removeprefix(self.scope)};"

    def render(self, term: Term, name: str = "") -> str:
        """The C++ declaration of `name` with type `term`."""
        return render(term, name, self)

    def is_self(self, term: Term) -> bool:
        """Is this the injected class name, the template applied to its own parameters?"""
        if term.op != "<>" or term.args[0].op != "template" or term.args[0].name != self.head:
            return False
        own = [Term("param", p.name) for p in self.params]
        if self.arguments is not None:
            return list(term.args[1:]) == self.arguments
        expansions = [Term("...", args=(t,)) if p.kind == "pack" else t for p, t in zip(self.params, own)]
        return list(term.args[1:]) == expansions


def kind_of(die: DWARFDie) -> str:
    return {"DW_TAG_class_type": "class", "DW_TAG_union_type": "union"}.get(die.tag, "struct")


def access_of(die: DWARFDie, default: str) -> str:
    if attribute := die.find("DW_AT_accessibility"):
        return {1: "public", 2: "protected", 3: "private"}[attribute.as_unsigned_constant()]
    return default


def explicit_parameters(die: DWARFDie) -> list[DWARFDie]:
    return [c for c in die.children if c.tag == "DW_TAG_formal_parameter" and not c.find("DW_AT_artificial")]


def object_type(die: DWARFDie) -> DWARFDie | None:
    """The class a member function is called on, with its cv-qualifiers, read from the `this` parameter."""
    for child in die.children:
        if child.tag == "DW_TAG_formal_parameter" and child.find("DW_AT_artificial"):
            pointer = child.find("DW_AT_type").as_referenced_die()
            return TermReader.type_of(pointer)
    return None


def is_volatile_method(die: DWARFDie) -> bool:
    pointee = object_type(die)
    while pointee is not None and pointee.tag == "DW_TAG_const_type":
        pointee = TermReader.type_of(pointee)
    return pointee is not None and pointee.tag == "DW_TAG_volatile_type"


CLASS_ATTRIBUTES = {
    "DW_AT_name",
    "DW_AT_byte_size",
    "DW_AT_decl_file",
    "DW_AT_decl_line",
    "DW_AT_calling_convention",
    "DW_AT_containing_type",
}
MEMBER_ATTRIBUTES = {
    "DW_AT_name",
    "DW_AT_type",
    "DW_AT_decl_file",
    "DW_AT_decl_line",
    "DW_AT_data_member_location",
    "DW_AT_accessibility",
    "DW_AT_external",
    "DW_AT_declaration",
    "DW_AT_const_value",
    "DW_AT_bit_size",
    "DW_AT_data_bit_offset",
}
METHOD_ATTRIBUTES = {
    "DW_AT_name",
    "DW_AT_linkage_name",
    "DW_AT_type",
    "DW_AT_decl_file",
    "DW_AT_decl_line",
    "DW_AT_declaration",
    "DW_AT_external",
    "DW_AT_accessibility",
    "DW_AT_artificial",
    "DW_AT_virtuality",
    "DW_AT_vtable_elem_location",
    "DW_AT_containing_type",
    "DW_AT_explicit",
    "DW_AT_deleted",
    "DW_AT_noreturn",
    "DW_AT_reference",
    "DW_AT_rvalue_reference",
    "DW_AT_object_pointer",
    "DW_AT_prototyped",
}
INHERITANCE_ATTRIBUTES = {"DW_AT_type", "DW_AT_data_member_location", "DW_AT_accessibility", "DW_AT_virtuality"}


def printable(index: Index, die: DWARFDie) -> bool:
    """Can a rebuilt definition say everything the visitor would print for this class?"""
    if any(a.name not in CLASS_ATTRIBUTES for a in die.attributes):
        return False
    for child in index.children(die):
        attributes = {a.name for a in child.attributes}
        match child.tag:
            case tag if tag in PARAMETER_TAGS:
                continue
            case "DW_TAG_inheritance" if attributes <= INHERITANCE_ATTRIBUTES:
                continue
            case "DW_TAG_member" | "DW_TAG_variable" if not child.decl_line:
                continue
            case "DW_TAG_member" | "DW_TAG_variable" if attributes <= MEMBER_ATTRIBUTES:
                if child.find("DW_AT_artificial") or not child.short_name:
                    return False
                if is_unnamed_type(TermReader.type_of(child)):
                    return False
                if child.find("DW_AT_const_value") and not is_integer(TermReader.type_of(child)):
                    return False
            case "DW_TAG_subprogram" if attributes <= METHOD_ATTRIBUTES:
                if child.find("DW_AT_artificial"):
                    continue
                name = child.short_name or ""
                if name.startswith("operator ") and name.split(" ", 1)[1] not in OPERATORS_WITH_RETURN_TYPE:
                    return False
                for grandchild in child.children:
                    if grandchild.tag not in PARAMETER_TAGS | {
                        "DW_TAG_formal_parameter",
                        "DW_TAG_unspecified_parameters",
                    }:
                        return False
            case tag if tag in CLASS_TAGS and child.short_name and not child.find("DW_AT_declaration"):
                if not printable(index, child):
                    return False
            case tag if tag in CLASS_TAGS and child.find("DW_AT_declaration"):
                continue
            case _:
                return False
    return True


OPERATORS_WITH_RETURN_TYPE = {"new", "delete", "new[]", "delete[]", "co_await"}


def is_unnamed_type(die: DWARFDie | None) -> bool:
    while die is not None and die.tag in {*TYPE_OPERATORS, "DW_TAG_array_type"}:
        die = TermReader.type_of(die)
    return die is not None and die.tag in CLASS_TAGS | {"DW_TAG_enumeration_type"} and not die.short_name


def is_integer(die: DWARFDie | None) -> bool:
    while die is not None and die.tag in {"DW_TAG_const_type", "DW_TAG_volatile_type", "DW_TAG_typedef"}:
        die = TermReader.type_of(die)
    return (
        die is not None
        and die.tag == "DW_TAG_base_type"
        and die.find("DW_AT_encoding").as_unsigned_constant() in {5, 7}
    )


def has_this(die: DWARFDie) -> bool:
    return any(c.tag == "DW_TAG_formal_parameter" and c.find("DW_AT_artificial") for c in die.children)


def is_const_method(die: DWARFDie) -> bool:
    for child in die.children:
        if child.tag == "DW_TAG_formal_parameter" and child.find("DW_AT_artificial"):
            pointer = TermReader.type_of(child)
            pointee = TermReader.type_of(pointer) if pointer is not None else None
            return pointee is not None and pointee.tag == "DW_TAG_const_type"
    return False


def render(term: Term, name: str = "", owner: ClassTemplate | None = None) -> str:
    """Print a declarator: the type `term` with `name` inserted where C++ puts it, joined as filters.py joins.

    A pack expansion puts its ellipsis before the name, as clang/lib/AST/DeclPrinter.cpp printDeclType does.
    """
    if term.op == "...":
        pattern = term.args[0]
        return render(pattern, f"...{name}", owner) if name else render(pattern, "", owner) + "..."
    return do_insert_name(split(term, owner), name)


def split(term: Term, owner: ClassTemplate | None) -> tuple[str, str]:
    """The type `term` as its text before and after the declared name, spaced as DWARFTypePrinter spaces it."""
    match term.op:
        case "*" | "&" | "&&" | "::*":
            target = term.args[0]
            before, after = split(target, owner)
            operator = f"{render(term.args[1], '', owner)}::*" if term.op == "::*" else term.op
            if target.op in {"[]", "()"}:
                return f"{before}{gap(before)}({operator}", f"){after}"
            return f"{before}{gap(before)}{operator}", after
        case "const" | "volatile" | "__restrict" | "_Atomic":
            before, after = split(term.args[0], owner)
            base = term.args[0]
            while base.op == "[]":
                base = base.args[0]
            if base.op in {"*", "::*"}:
                return f"{before}{gap(before)}{term.op}", after
            return f"{term.op} {before}", after
        case "[]":
            bound = render(term.args[1], "", owner) if len(term.args) > 1 else ""
            before, after = split(term.args[0], owner)
            return before, f"[{bound}]{after}"
        case "()":
            parameters = ", ".join(render(t, "", owner) for t in term.args[1:])
            before, after = split(term.args[0], owner)
            qualifiers = f" {term.name}" if term.name else ""
            return f"{before}{gap(before)}", f"({parameters}){qualifiers}{after}"
        case "...":
            return render(term, "", owner), ""
        case _:
            return spell(term, owner), ""


def gap(before: str) -> str:
    """The space DWARFTypePrinter writes before a declarator operator, which it omits after `*`, `&` and `(`."""
    return "" if not before or before.endswith(("*", "&", "(", " ")) else " "


def spell(term: Term, owner: ClassTemplate | None) -> str:
    """The name of a named type, a template specialization, a parameter or a value."""
    match term.op:
        case "param":
            return term.name
        case "value":
            return term.text or term.name
        case "template" | "name":
            if owner is not None and owner.scope and term.name.startswith(owner.scope):
                return term.name[len(owner.scope) :]
            return term.name
        case "::":
            scope = term.args[0]
            if owner is not None and owner.is_self(scope):
                return term.name
            return f"{spell(scope, owner)}::{term.name}"
        case "<>":
            if owner is not None and owner.is_self(term):
                return owner.short_name
            arguments = ", ".join(render(t, "", owner) for t in term.args[1:])
            closer = " >" if arguments.endswith(">") else ">"
            return f"{spell(term.args[0], owner)}<{arguments}{closer}"
    raise ValueError(f"Cannot spell {term.op}")


def rebuild_all(context: DWARFContext) -> list[tuple[str, list[Instance], str | None]]:
    """Every class template pattern in the object, its instantiations, and its rebuilt definition.

    The definition is None when the pattern has one instantiation, or when a member did not generalize.
    The patterns of one template are ordered by source line; the first is taken as the primary template
    and the others as partial specializations.
    """
    return rebuild(index_object(context))


def rebuild(index: Index) -> list[tuple[str, list[Instance], str | None]]:
    results = []
    for (head, _), patterns in index.templates.items():
        order = sorted(patterns.values(), key=lambda instances: min(i.die.decl_line for i in instances))
        for position, instances in enumerate(order):
            text = None
            if len(instances) > 1:
                template = ClassTemplate(instances, position == 0, index)
                text = template.rebuild()
                if text is not None:
                    text += "".join(f"\n{template.instantiation(i)}" for i in instances)
            results.append((head, instances, text))
    return results


def apply(context: DWARFContext, get: Callable[[DWARFDie], Object | None]) -> None:
    """Replace the specializations of each class template that generalizes by its rebuilt definition.

    get returns the visitor's object for a DIE. The definition goes to the primary template declaration of
    the specialization with the lowest line, and every object of every specialization it covers is hidden.

    The first specialization of an alias template takes the generalized alias, and the others are hidden.
    The primary declaration of a variable template takes the generalized type.
    """
    index = index_object(context)
    for _, instances, text in rebuild(index):
        if text is None:
            continue
        dies = sorted((d for i in instances for d in index.dies[i.text]), key=lambda d: d.decl_line or 0)
        objects = [o for d in dies if (o := get(d)) is not None and o.template is not None]
        if not objects or (primary := objects[0].template.primary) is None or primary.definition is not None:
            continue
        primary.definition = text.removesuffix(";")
        for obj in objects:
            obj.is_implicit = True
            other = obj.template.primary
            if other is not None and other is not primary and other.definition is None:
                other.is_implicit = True

    for specializations in index.aliases.values():
        template = specialization_template(specializations, index)
        if template is None or (text := template.alias()) is None:
            continue
        first, *others = specializations.values()
        for obj in filter(None, map(get, first)):
            if obj.template is not None:
                obj.template.definition = text
        for obj in filter(None, map(get, (d for dies in others for d in dies))):
            obj.is_implicit = True

    for specializations in index.variables.values():
        template = specialization_template(specializations, index)
        if template is None or (declarator := template.variable_type()) is None:
            continue
        for obj in filter(None, map(get, (d for dies in specializations.values() for d in dies))):
            primary = obj.template.primary if obj.template is not None else None
            if primary is not None and isinstance(primary.declaration, Attribute):
                primary.declaration.type = declarator


def specialization_template(specializations: dict[str, list[DWARFDie]], index: Index) -> ClassTemplate | None:
    """The alias or variable template behind two or more specializations; one tells nothing of its parameters."""
    if len(specializations) < 2:
        return None
    instances = [Instance(dies[0], text, split_template_name(text)[0], ()) for text, dies in specializations.items()]
    return ClassTemplate(instances, True, index)


def is_explicit(instance: Instance) -> bool:
    """Did a `template struct X<...>;` move the class line past its members' lines?"""
    lines = pattern_lines(instance.die)
    return bool(lines) and instance.die.decl_line > lines[0]
