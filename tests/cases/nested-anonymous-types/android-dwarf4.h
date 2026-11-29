struct Outer {
    struct Inner {
        int value;
    };
    enum Color {
        Red,
        Green,
    };
    enum class Shape : char {
        Circle,
        Square,
    };
    union {
        int as_int;
        float as_float;
    };
    struct {
        short lo; short hi;
    } halves;
    struct {
        char tag;
    };
    Outer::Inner inner;
    Outer::Color color;
    Outer::Shape shape;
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
} // namespace anonymous
static struct {
    int unnamed_member;
} unnamed_global;
Outer outer;
Value value;
static (anonymous namespace)::Hidden hidden;
