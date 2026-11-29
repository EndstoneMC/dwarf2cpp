using loose_int __attribute__((aligned(1))) = int;
using wide_int __attribute__((aligned(8))) = int;
struct Loose {
    char c;
    alignas(1) loose_int i;
};
struct Wide {
    char c;
    alignas(8) wide_int i;
};
struct FieldAttribute {
    char c;
    alignas(1) int i;
};
struct PackedLoose {
    char c;
    alignas(1) loose_int i;
};
struct LooseArray {
    char c;
    alignas(1) loose_int pair[2];
};
struct PackedFieldAttribute {
    char c;
    alignas(2) int i;
};
Loose loose;
Wide wide;
FieldAttribute field_attribute;
PackedLoose packed_loose;
LooseArray loose_array;
PackedFieldAttribute packed_field_attribute;
