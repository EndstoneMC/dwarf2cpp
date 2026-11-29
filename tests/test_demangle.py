import pytest
from dwarf2cpp._dwarf import demangle_function_pattern, demangle_template_arguments


def parameter(before: str, after: str = "", *, is_pack: bool = False, is_explicit_object: bool = False) -> tuple:
    return (before, after), is_pack, is_explicit_object


@pytest.mark.parametrize(
    ("mangled", "names", "expected"),
    [
        ("_ZN6Holder6assignIdEEvT_", ["U"], ("assign", ("void", ""), [parameter("U")], "")),
        ("_Z5countIJidEEiDpT_", ["A"], ("count", ("int", ""), [parameter("A", is_pack=True)], "")),
        ("_ZNK6HolderltIiEEbT_", ["U"], ("operator<", ("bool", ""), [parameter("U")], " const")),
        ("_ZN5OuterIiE4makeIfEET_v", ["U"], ("make", ("U", ""), [], "")),
        ("_ZN1ScvT_IiEEv", ["U"], ("operator U", None, [], "")),
        ("_ZNK1ScvPKT_IiEEv", ["T"], ("operator const T *", None, [], " const")),
        ("_ZNKR1S1gIiEEvT_", ["T"], ("g", ("void", ""), [parameter("T")], " const &")),
        ("_ZN6Holder6assignIdEEvT_", [], ("assign", ("void", ""), [parameter("T_")], "")),
        ("_Z3retIiEPT_i", ["T"], ("ret", ("T *", ""), [parameter("int")], "")),
        ("_Z5retfpIiEPFicET_", ["T"], ("retfp", ("int (*", ")(char)"), [parameter("T")], "")),
        ("_Z6varargIiEvT_z", ["T"], ("vararg", ("void", ""), [parameter("T"), parameter("...")], "")),
        ("_ZNH1S3getIRS_EEiOT_", ["Self"], ("get", ("int", ""), [parameter("Self &&", is_explicit_object=True)], "")),
    ],
)
def test_demangle_function_pattern(mangled: str, names: list[str], expected: tuple) -> None:
    pattern = demangle_function_pattern(mangled, names)
    parameters = [(p.type, p.is_pack, p.is_explicit_object) for p in pattern.parameters]
    assert (pattern.base_name, pattern.return_type, parameters, pattern.qualifiers) == expected


@pytest.mark.parametrize(
    ("mangled", "names", "types"),
    [
        ("_Z3fwdIJ1AEEvDpRKT_", ["A"], [("const A &", "")]),
        ("_Z5storeIiEvRKT_PS0_", ["T"], [("const T &", ""), ("T *", "")]),
        ("_Z2f1IiEvPKT_", ["T"], [("const T *", "")]),
        ("_Z2f2IiEvPKPT_", ["T"], [("T *const *", "")]),
        ("_Z2f3IiEvPFvT_E", ["T"], [("void (*", ")(T)")]),
        ("_Z2f4IiEvRA3_T_", ["T"], [("T (&", ")[3]")]),
        ("_Z2f5I1SEvMT_iMS1_KFviE", ["T"], [("int T::*", ""), ("void (T::*", ")(int) const")]),
        ("_Z2f6IiEvPPT_RS1_OS0_", ["T"], [("T **", ""), ("T *&", ""), ("T &&", "")]),
        ("_Z2f7IiEvPrPT_", ["T"], [("T *__restrict *", "")]),
        ("_Z2f8IiEvRVKT_", ["T"], [("const volatile T &", "")]),
    ],
)
def test_demangle_function_pattern_declarators(mangled: str, names: list[str], types: list[tuple[str, str]]) -> None:
    assert [p.type for p in demangle_function_pattern(mangled, names).parameters] == types


@pytest.mark.parametrize("mangled", ["_ZTV1S", "not mangled", ""])
def test_demangle_function_pattern_rejects(mangled: str) -> None:
    assert demangle_function_pattern(mangled, []) is None


@pytest.mark.parametrize(
    ("mangled", "expected"),
    [
        ("_Z3varIXadL_Z1aEEE", ["&a"]),
        ("_Z3varILDn0EE", ["nullptr"]),
        ("_Z3varIXtl1SLi1EEEE", ["S{1}"]),
        ("_Z3varIXadL_ZN1S1vEEEE", ["&S::v"]),
        ("_Z3varILn1267650600228229401496703205376EE", ["(__int128)1267650600228229401496703205376"]),
        ("_Z3varILo2535301200456458802993406410752EE", ["(unsigned __int128)2535301200456458802993406410752"]),
        ("_Z3mixILi1EXadL_Z1aEEE", ["1", "&a"]),
        ("_Z3refIL_Z1aEE", ["a"]),
        ("_Z4packIJXadL_Z1aEELd3ff8000000000000EEE", ["&a", "0x1.8p+0"]),
        ("_Z4packIJEE", []),
        ("_Z1fIiEvv", ["int"]),
        ("_ZN2ns3varIiEE", ["int"]),
        ("_ZN1AIiE3varIcEE", ["char"]),
        ("_Z3varIPKiE", ["const int *"]),
        ("_Z3varIPFviEE", ["void (*)(int)"]),
        ("_ZN1AIiE1xE", None),
        ("_Z1fv", None),
        ("garbage", None),
    ],
)
def test_demangle_template_arguments(mangled: str, expected: list[str] | None) -> None:
    assert demangle_template_arguments(mangled) == expected


@pytest.mark.parametrize(
    ("mangled", "expected"),
    [
        ("_Z3varILf3f000000EE", "0x1p-1f"),
        ("_Z3varILf00000001EE", "0x0.000002p-126f"),
        ("_Z3varILf7f800000EE", "__builtin_huge_valf()"),
        ("_Z3varILd3ff8000000000000EE", "0x1.8p+0"),
        ("_Z3varILd8000000000000000EE", "-0x0p+0"),
        ("_Z3varILdfff0000000000000EE", "-__builtin_huge_val()"),
        ("_Z3varILd7ff8000000000000EE", '__builtin_nan("")'),
        ("_Z3varILd7ff0000000000001EE", '__builtin_nans("0x1")'),
        ("_Z3varILe4000a000000000000000EE", "0x1.4p+1L"),
        ("_Z3varILe3fff8000000000000000EE", "0x1p+0L"),
        ("_Z3varILe00000000000000000001EE", "0x0.0000000000000002p-16382L"),
        ("_Z3varILe7fffc000000000000001EE", '__builtin_nanl("0x1")'),
        ("_Z3varILe40004000000000000000000000000000EE", "0x1.4p+1L"),
        ("_Z3varILe3fff0000000000000000000000000000EE", "0x1p+0L"),
        ("_Z3varILd3ff8EE", None),
    ],
)
def test_demangle_float_template_argument(mangled: str, expected: str | None) -> None:
    assert demangle_template_arguments(mangled) == (None if expected is None else [expected])
