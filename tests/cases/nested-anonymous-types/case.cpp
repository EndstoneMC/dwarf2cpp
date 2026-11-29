struct Outer {
  struct Inner {
    int value;
  };
  enum Color { Red, Green };
  enum class Shape : char { Circle, Square };
  union {
    int as_int;
    float as_float;
  };
  struct {
    short lo, hi;
  } halves;
  struct {
    char tag;
  };
  Inner inner;
  Color color;
  Shape shape;
};

union Value {
  int i;
  double d;
  Outer::Inner inner;
};

namespace {
struct Hidden {
  int h;
};
}  // namespace

__attribute__((used)) static struct {
  int unnamed_member;
} unnamed_global;

Outer outer;
Value value;
__attribute__((used)) static Hidden hidden = {1};
