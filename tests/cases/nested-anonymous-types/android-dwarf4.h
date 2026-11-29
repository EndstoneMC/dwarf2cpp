struct Outer {
    struct Inner {
        int value;
    };
    enum Color : unsigned int {
        Red = 0,
        Green = 1,
    };
    enum class Shape : char {
        Circle = 0,
        Square = 1,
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
struct {
    int unnamed_member;
} unnamed_global;
Outer outer;
Value value;
(anonymous namespace)::Hidden hidden;
