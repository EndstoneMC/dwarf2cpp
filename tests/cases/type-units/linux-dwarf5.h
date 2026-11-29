// ---- case.cpp
namespace lib {
struct VBase {
    int vb;
    virtual ~VBase(); virtual ~VBase();
};
enum class Kind {
    First = 0,
    Second = 1,
};
struct Plain {
    int a;
    Box<int> b;
    void method(); void method();
};
struct Holder : virtual VBase {
    struct Inner {
        int i;
    };
    Plain p;
    Box<long> q;
    Kind kind;
    Holder::Inner inner;
};
} // namespace lib
lib::Holder holder;
lib::VBase vbase;
lib::Shared shared;
// ---- other.cpp
void lib::Shared::touch();
