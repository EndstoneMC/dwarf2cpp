enum Plain {
    PlainA = 0,
    PlainB = 1,
};
enum Negative {
    NegativeA = -1,
    NegativeB = 0,
};
enum Wide : unsigned long {
    WideA = 4294967296,
};
enum FixedInt : int {
    FixedIntA = 0,
};
enum FixedUnsigned {
    FixedUnsignedA = 0,
};
enum Small : unsigned char {
    SmallA = 0,
    SmallB = 1,
};
enum class Scoped {
    A = 0,
    B = 1,
};
enum class ScopedInt {
    A = 0,
};
enum class ScopedShort : short {
    A = -2,
};
enum class ScopedU64 : unsigned long long {
    A = 9223372036854775808,
};
typedef enum {
    TypedefA = 0,
    TypedefB = 1,
} TypedefEnum;
struct Host {
    enum Nested : char {
        NestedA = 0,
    };
    enum class Kind {
        K0 = 0,
        K1 = 1,
    };
    Host::Nested nested;
    Host::Kind kind;
    enum {
        HostA = 0,
        HostB = 1,
    } anonymous_member;
};
Plain plain;
Negative negative;
Wide wide;
FixedInt fixed_int;
FixedUnsigned fixed_unsigned;
Small small;
Scoped scoped;
ScopedInt scoped_int;
ScopedShort scoped_short;
ScopedU64 scoped_u64;
TypedefEnum typedef_enum;
Host host;
enum {
    AnonymousA = 7,
} anonymous;
