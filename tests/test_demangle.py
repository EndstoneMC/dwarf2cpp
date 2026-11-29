import pytest
from dwarf2cpp._dwarf import demangle_function_pattern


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
