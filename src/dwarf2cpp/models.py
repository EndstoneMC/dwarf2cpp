import enum
from collections import defaultdict
from dataclasses import dataclass, field, replace
from typing import ClassVar

from ._dwarf import AccessAttribute, FunctionPattern, VirtualityAttribute


@dataclass
class Object:
    kind: ClassVar[str]

    name: str
    parent: "Namespace | Object | None" = field(default=None, compare=False)
    is_hidden: bool = False  # should this object be hidden from the final result?
    is_implicit: bool = field(default=False, compare=False)
    is_declaration: bool = False
    access: AccessAttribute | None = None
    template: "Template | None" = field(default=None, compare=False)

    def merge(self, other: "Object") -> bool:
        return False


@dataclass
class Namespace:
    name: str
    parent: "Namespace | None" = None
    is_inline: bool = False

    @property
    def chain(self) -> list["Namespace"]:
        return [*self.parent.chain, self] if self.parent else [self]

    @property
    def qualified_name(self) -> str:
        name = self.name or "(anonymous namespace)"
        return f"{self.parent.qualified_name}::{name}" if self.parent else name


@dataclass
class ImportedModule(Object):
    kind: ClassVar[str] = "imported_module"
    # attributes
    import_: Namespace | None = None


@dataclass
class ImportedDeclaration(Object):
    kind: ClassVar[str] = "imported_declaration"
    # attributes
    import_: Namespace | str | None = None


@dataclass
class Attribute(Object):
    kind: ClassVar[str] = "attribute"
    # attributes
    type: str | tuple[str, str] | None = None
    default_value: int | str | None = None
    alignment: int | None = None
    aligned: int | None = None
    bit_size: int | None = None
    padding: list[str] = field(default_factory=list)
    no_unique_address: bool = False
    is_static: bool = False
    is_thread_local: bool = False
    is_inline: bool = False
    is_constexpr: bool = False
    is_const: bool = False
    qualifiers: str = ""
    declarator: tuple[str, str] = ("", "")

    def merge(self, other: Object) -> bool:
        if not isinstance(other, Attribute):
            return False

        if self.name != other.name or self.type != other.type:
            return False

        if (self.qualifiers, self.declarator) != (other.qualifiers, other.declarator):
            return False

        if self.default_value is None:
            self.default_value = other.default_value

        self.alignment = self.alignment or other.alignment
        self.aligned = self.aligned or other.aligned
        self.bit_size = self.bit_size or other.bit_size
        self.padding = self.padding or other.padding
        self.no_unique_address = self.no_unique_address or other.no_unique_address
        self.is_static = self.is_static or other.is_static
        self.is_thread_local = self.is_thread_local or other.is_thread_local
        self.is_inline = self.is_inline or other.is_inline
        self.is_constexpr = self.is_constexpr or other.is_constexpr
        return True


class ParameterKind(enum.StrEnum):
    POSITIONAL = "positional"
    VARIADIC = "variadic"


@dataclass
class Parameter:
    name: str
    type: str | tuple[str, str] | None = None
    kind: ParameterKind | None = None


@dataclass
class Function(Object):
    kind: ClassVar[str] = "function"
    # attributes
    parameters: list[Parameter] = field(default_factory=list)
    returns: str | None = None
    noreturn: bool = False
    is_explicit: bool = False
    is_deleted: bool = False
    is_defaulted: bool = False
    is_static: bool = False
    is_const: bool = False
    is_volatile: bool = False
    ref_qualifier: str | None = None
    explicit_object: bool = False
    is_extern_c: bool = False
    is_inline: bool = False
    virtuality: VirtualityAttribute | None = None

    def merge(self, other: Object) -> bool:
        if not isinstance(other, Function):
            return False

        if self.name != other.name or self.returns != other.returns or len(self.parameters) != len(other.parameters):
            return False

        qualifiers = (self.is_const, self.is_volatile, self.ref_qualifier)
        if qualifiers != (other.is_const, other.is_volatile, other.ref_qualifier):
            return False

        for p1, p2 in zip(self.parameters, other.parameters):
            if p1.type != p2.type or p1.kind != p2.kind:
                return False

        for p1, p2 in zip(self.parameters, other.parameters):
            p1.name = p1.name or p2.name

        self.noreturn = self.noreturn or other.noreturn
        self.is_explicit = self.is_explicit or other.is_explicit
        self.is_deleted = self.is_deleted or other.is_deleted
        self.is_defaulted = self.is_defaulted or other.is_defaulted
        self.is_static = self.is_static or other.is_static
        self.explicit_object = self.explicit_object or other.explicit_object
        self.is_extern_c = self.is_extern_c or other.is_extern_c
        self.is_inline = self.is_inline or other.is_inline
        self.virtuality = self.virtuality or other.virtuality
        return True


@dataclass
class Struct(Object):
    kind: ClassVar[str] = "struct"
    # attributes
    bases: list[tuple[str, AccessAttribute | None]] = field(default_factory=list)
    members: dict[int, list[Object]] = field(default_factory=lambda: defaultdict(list))
    alignment: int | None = None
    pack: int | None = None
    is_packed: bool = False
    is_closure: bool = False
    is_declaration_only: bool = False
    call_operator: Function | None = None
    captures: list[str] = field(default_factory=list)

    def merge(self, other: Object) -> bool:
        if not isinstance(other, Struct):
            return False

        if self.kind != other.kind or self.name != other.name or self.bases != other.bases:
            return False

        for lineno, objects in other.members.items():
            self.members[lineno] = merge_objects(self.members[lineno] + objects)
        merge_moved_functions(self.members)

        self.alignment = self.alignment or other.alignment
        self.pack = self.pack or other.pack
        self.is_packed = self.is_packed or other.is_packed
        return True


@dataclass
class Class(Struct):
    kind: ClassVar[str] = "class"


@dataclass
class Union(Struct):
    kind: ClassVar[str] = "union"


@dataclass
class Enum(Object):
    kind: ClassVar[str] = "enum"
    # attributes
    base: str | None = None
    values: list[tuple[str, int]] = field(default_factory=list)
    is_class: bool = False
    alignment: int | None = None


@dataclass
class TypeDef(Object):
    kind: ClassVar[str] = "typedef"
    # attributes
    value: str | Struct | Class | Union | Enum | None = None
    alignment: int | None = None
    qualifiers: str = ""
    declarator: tuple[str, str] = ("", "")

    def merge(self, other: Object) -> bool:
        if not isinstance(other, TypeDef):
            return False

        if self.kind != other.kind or self.name != other.name or type(self.value) is not type(other.value):
            return False

        if (self.qualifiers, self.declarator) != (other.qualifiers, other.declarator):
            return False

        if self.value is None:
            pass
        elif isinstance(self.value, str):
            if self.value != other.value:
                return False
        elif not self.value.merge(other.value):
            return False

        self.alignment = self.alignment or other.alignment
        return True


class TemplateParameterKind(enum.StrEnum):
    CONSTANT = "constant"
    TYPE = "type"
    TEMPLATE = "template"
    PACK = "pack"


@dataclass
class TemplateParameter:
    kind: TemplateParameterKind
    name: str | None = None
    default: str | None = None
    type: str | tuple[str, str] | None = None
    value: str | None = None
    parameters: list["TemplateParameter"] = field(default_factory=list)

    def to_declaration(self) -> "TemplateParameter":
        match self.kind:
            case TemplateParameterKind.TYPE:
                return TemplateParameter(
                    TemplateParameterKind.TYPE,
                    name=self.name,
                    default=self.default,
                )
            case TemplateParameterKind.CONSTANT:
                return TemplateParameter(
                    TemplateParameterKind.CONSTANT,
                    type=self.type,
                    name=self.name,
                    default=self.default,
                )
            case TemplateParameterKind.TEMPLATE:
                return TemplateParameter(
                    TemplateParameterKind.TEMPLATE,
                    name=self.name,
                    default=self.default,
                )
            case TemplateParameterKind.PACK:
                return TemplateParameter(
                    TemplateParameterKind.PACK,
                    type=self.type,
                    name=self.name,
                )


@dataclass
class Template(Object):
    kind: ClassVar[str] = "template"
    declaration: Struct | Attribute | Function | TypeDef | None = None
    parameters: list[TemplateParameter] = field(default_factory=list)
    definition: str | None = field(default=None, compare=False)
    primary: "Template | None" = field(default=None, compare=False)
    pattern: FunctionPattern | None = field(default=None, compare=False)

    def merge(self, other: Object) -> bool:
        if not isinstance(other, Template):
            return False

        declaration = other.declaration
        if isinstance(self.declaration, Attribute) and isinstance(declaration, Attribute):
            declaration = replace(declaration, type=self.declaration.type)
        elif (
            isinstance(self.declaration, Function)
            and isinstance(declaration, Function)
            and len(self.declaration.parameters) == len(declaration.parameters)
        ):
            declaration = replace(declaration, parameters=self.declaration.parameters, returns=self.declaration.returns)
        if self.name != other.name or self.declaration != declaration or len(self.parameters) != len(other.parameters):
            return False

        for p1, p2 in zip(self.parameters, other.parameters):
            if p1.kind != p2.kind or p1.name != p2.name:
                return False
            if p1.type != p2.type and not (p1.kind == TemplateParameterKind.PACK and None in (p1.type, p2.type)):
                return False

        for p1, p2 in zip(self.parameters, other.parameters):
            p1.default = p1.default or p2.default
            p1.type = p1.type or p2.type

        return True


def merge_key(obj: Object) -> tuple:
    """What two objects share when they can be equal or merge: their kind and name, and a template's declaration's."""
    if isinstance(obj, Template):
        declaration = obj.declaration
        return obj.kind, obj.name, declaration and declaration.kind, declaration and declaration.name
    return obj.kind, obj.name


def merge_objects(objects: list[Object]) -> list[Object]:
    """objects in order, leaving out each one that equals or merges into an earlier one with its key."""
    result = []
    keyed = defaultdict(list)
    for item in objects:
        same = keyed[merge_key(item)]
        if any(existing is item or existing == item for existing in same):
            continue
        if any(existing.merge(item) for existing in same):
            continue
        result.append(item)
        same.append(item)
    return result


def merge_moved_functions(members: dict[int, list[Object]]) -> None:
    """Keep each member function at its smallest line, merging into it the copies that another unit declares at the
    line of the function's definition, as it does for a method of a class template."""
    earlier = defaultdict(list)
    for lineno in sorted(members):
        kept = []
        for member in members[lineno]:
            if isinstance(member, Function):
                if any(function.merge(member) for function in earlier[member.name]):
                    continue
                earlier[member.name].append(member)
            kept.append(member)
        members[lineno] = kept


def apply_pattern(function: Function, pattern: FunctionPattern) -> None:
    """Give a function template's primary declaration the signature its linkage name mangles.

    A pack parameter stands for the run of parameters its pack expanded to, and takes its ellipsis before
    the name, as clang/lib/AST/DeclPrinter.cpp printDeclType writes a pack expansion declaration.
    """
    parameters = [p for p in function.parameters if p.kind == ParameterKind.POSITIONAL]
    variadic = [p for p in function.parameters if p.kind == ParameterKind.VARIADIC]
    declared = [p for p in pattern.parameters if p.type != ("...", "")]
    packs = sum(p.is_pack for p in declared)
    if packs > 1 or len(declared) - packs > len(parameters) or (not packs and len(declared) != len(parameters)):
        return

    result, position = [], 0
    for parameter in declared:
        size = len(parameters) - len(declared) + 1 if parameter.is_pack else 1
        run = parameters[position : position + size]
        position += size
        name = run[0].name if run else None
        if parameter.is_pack:
            name = f"...{name or ''}"
        result.append(Parameter(name=name, type=parameter.type, kind=ParameterKind.POSITIONAL))
    function.parameters = result + variadic

    if pattern.return_type is not None and function.returns is not None and not pattern.return_type[1]:
        function.returns = pattern.return_type[0]
