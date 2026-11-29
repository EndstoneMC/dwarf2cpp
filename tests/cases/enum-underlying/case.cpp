enum Plain { PlainA, PlainB };
enum Negative { NegativeA = -1, NegativeB };
enum Wide { WideA = 0x100000000 };
enum FixedInt : int { FixedIntA };
enum FixedUnsigned : unsigned { FixedUnsignedA };
enum Small : unsigned char { SmallA, SmallB };
enum class Scoped { A, B };
enum class ScopedInt : int { A };
enum class ScopedShort : short { A = -2 };
enum class ScopedU64 : unsigned long long { A = 1ull << 63 };
enum { AnonymousA = 7 };
typedef enum { TypedefA, TypedefB } TypedefEnum;

struct Host {
  enum Nested : char { NestedA };
  enum class Kind { K0, K1 };
  Nested nested;
  Kind kind;
  enum { HostA, HostB } anonymous_member;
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
__attribute__((used)) static decltype(AnonymousA) anonymous = AnonymousA;
