struct Misaligned {
    char c;
    int i;
};
struct Short {
    int i;
    char c;
};
struct alignas(4) PackedAligned {
    char c;
    short s;
    char d;
};
struct Bits {
    unsigned char a : 6;
    unsigned char b : 6;
    char tail;
};
struct alignas(1) Pragma1 {
    char c;
    double d;
};
struct alignas(2) Pragma2 {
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
union PackedUnion {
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
