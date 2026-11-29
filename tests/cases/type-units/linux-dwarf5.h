// ---- case.cpp
namespace lib {
struct VBase {
    int vb;
    virtual ~VBase();
};
template<typename T>
struct Box; 
template<>
struct Box<long> {
    long value;
}; 
template<>
struct Box<int> {
    int value;
};
enum class Kind {
    First = 0,
    Second = 1,
};
struct Plain {
    int a;
    Box<int> b;
    void method();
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
void lib::Plain::method();
lib::Holder holder;
lib::VBase vbase;
lib::Shared shared;
// ---- other.cpp
void lib::Shared::touch();
// ---- shared.h
namespace lib {
struct Shared {
    int s;
    void touch();
};
} // namespace lib
