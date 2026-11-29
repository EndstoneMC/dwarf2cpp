struct __attribute__((packed)) Misaligned {
    char c;
    int i;
};
struct __attribute__((packed)) Short {
    int i;
    char c;
};
struct __attribute__((packed)) alignas(4) PackedAligned {
    char c;
    short s;
    char d;
};
struct __attribute__((packed)) Bits {
    unsigned char a : 6;
    unsigned char b : 6;
    char tail;
};
struct __attribute__((packed)) alignas(1) Pragma1 {
    char c;
    double d;
};
_Pragma("pack(push, 2)") struct Pragma2 {
    _Pragma("pack(pop)")
    char c;
    int i;
};
struct Outer {
    char c;
    Misaligned m;
    int after;
};
struct Unaffected {
    char a[4];
    int i;
};
union __attribute__((packed)) PackedUnion {
    char c[5];
    int i;
};
struct Natural {
    char c;
    int i;
};
Misaligned misaligned;
Short short_value;
PackedAligned packed_aligned;
Bits bits;
Pragma1 pragma1;
Pragma2 pragma2;
Outer outer;
Unaffected unaffected;
PackedUnion packed_union;
Natural natural;
