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
    First,
    Second,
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
void Plain::method();
} // namespace lib
lib::Holder holder;
lib::VBase vbase;
lib::Shared shared;
// ---- other.cpp
namespace lib {
void Shared::touch();
} // namespace lib
// ---- shared.h
namespace lib {
struct Shared {
    int s;
    void touch();
};
} // namespace lib
