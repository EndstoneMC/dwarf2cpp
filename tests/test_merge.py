from dwarf2cpp.models import Attribute, Function, Object, Parameter, Struct, merge_objects


def test_the_same_object_twice_is_kept_once() -> None:
    field = Attribute(name="value", type="int")
    assert merge_objects([field, field]) == [field]


def test_an_equal_copy_from_another_unit_is_left_out() -> None:
    first, copy = Attribute(name="value", type="int"), Attribute(name="value", type="int")
    result = merge_objects([first, copy])
    assert result == [first] and result[0] is first


def test_a_copy_merges_into_the_entry_of_its_entity_anywhere_on_the_line() -> None:
    first = Attribute(name="value", type="int")
    other = Attribute(name="other", type="int")
    copy = Attribute(name="value", type="int", default_value=1)
    result = merge_objects([first, other, copy])
    assert result == [first, other] and first.default_value == 1


def test_overloads_and_other_kinds_with_one_name_are_all_kept() -> None:
    by_int = Function(name="f", parameters=[Parameter(name="", type="int")])
    by_float = Function(name="f", parameters=[Parameter(name="", type="float")])
    record = Struct(name="f")
    assert merge_objects([by_int, record, by_float]) == [by_int, record, by_float]


def test_overloads_on_cv_and_ref_qualifiers_are_all_kept() -> None:
    plain = Function(name="get")
    const = Function(name="get", is_const=True)
    volatile = Function(name="get", is_volatile=True)
    lvalue = Function(name="get", ref_qualifier="&")
    rvalue = Function(name="get", ref_qualifier="&&")
    overloads = [plain, const, volatile, lvalue, rvalue]
    assert merge_objects(overloads) == overloads
    assert not any(first.merge(second) for first in overloads for second in overloads if first is not second)


def test_thousands_of_entities_on_one_line_keep_their_order() -> None:
    fields = [Attribute(name=f"f{i}", type="int") for i in range(5000)]
    copies = [Attribute(name=f"f{i}", type="int") for i in range(5000)]
    assert merge_objects(fields + copies) == fields


def box(members: dict[int, list[Object]]) -> Struct:
    struct = Struct(name="Box<int>")
    struct.members.update(members)
    return struct


def test_a_method_one_copy_declares_at_its_definition_line_keeps_its_smallest_line() -> None:
    for drifted_first in (False, True):
        by_int = [Parameter(name="", type="int")]
        in_class = box({3: [Function(name="count")], 4: [Function(name="count", parameters=by_int)]})
        drifted = box({4: [Function(name="count", parameters=by_int)], 10: [Function(name="count")]})
        merged, copy = (drifted, in_class) if drifted_first else (in_class, drifted)
        assert merged.merge(copy)
        counts = {line: [len(f.parameters) for f in objects] for line, objects in merged.members.items() if objects}
        assert counts == {3: [0], 4: [1]}
