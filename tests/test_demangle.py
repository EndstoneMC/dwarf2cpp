import pytest
from dwarf2cpp._dwarf import demangle_function_pattern


@pytest.mark.parametrize(
    ("mangled", "names", "expected"),
    [
        ("_ZN6Holder6assignIdEEvT_", ["U"], ("assign", "void", ["U"], "")),
        ("_Z5countIJidEEiDpT_", ["A"], ("count", "int", ["A..."], "")),
        ("_ZNK6HolderltIiEEbT_", ["U"], ("operator<", "bool", ["U"], " const")),
        ("_ZN5OuterIiE4makeIfEET_v", ["U"], ("make", "U", [], "")),
        ("_ZN1ScvT_IiEEv", ["U"], ("operator U", None, [], "")),
        ("_ZNKR1S1gIiEEvT_", ["T"], ("g", "void", ["T"], " const &")),
        ("_Z1fIiEvRKT_PS0_", ["T"], ("f", "void", ["T const&", "T*"], "")),
        ("_ZN6Holder6assignIdEEvT_", [], ("assign", "void", ["T_"], "")),
    ],
)
def test_demangle_function_pattern(mangled: str, names: list[str], expected: tuple) -> None:
    pattern = demangle_function_pattern(mangled, names)
    assert (pattern.base_name, pattern.return_type, pattern.parameters, pattern.qualifiers) == expected


@pytest.mark.parametrize("mangled", ["_ZTV1S", "not mangled", ""])
def test_demangle_function_pattern_rejects(mangled: str) -> None:
    assert demangle_function_pattern(mangled, []) is None
