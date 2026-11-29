typedef int loose_int __attribute__((aligned(1)));
typedef int wide_int __attribute__((aligned(8)));

struct Loose {
  char c;
  loose_int i;
};

struct Wide {
  char c;
  wide_int i;
};

struct FieldAttribute {
  char c;
  int i __attribute__((aligned(1)));
};

struct __attribute__((packed)) PackedLoose {
  char c;
  loose_int i;
};

struct LooseArray {
  char c;
  loose_int pair[2];
};

struct __attribute__((packed)) PackedFieldAttribute {
  char c;
  int i __attribute__((aligned(2)));
};

Loose loose;
Wide wide;
FieldAttribute field_attribute;
PackedLoose packed_loose;
LooseArray loose_array;
PackedFieldAttribute packed_field_attribute;
