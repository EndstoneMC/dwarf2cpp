// ---- case.cpp
OnlyPointer *only_pointer;
Opaque *opaque_pointer;
Small *small_pointer;
OnlyClass *only_class;
OnlyUnion *only_union;
Twice *first_use;
Dynamic *dynamic_pointer;
namespace outer {
Inner *inner_pointer;
} // namespace outer
namespace {
Hidden *hidden_pointer;
} // namespace anonymous
struct Holder {
    Holder::Nested *nested;
};
Holder holder;
struct Uses {
    Member *member;
};
Uses uses;
void take(Parameter *);
using Alias = Aliased *;
Alias alias;
Box<int> *box_pointer;
template<typename T>
struct Holds;
template<>
struct Holds<Argument> {
    Argument *pointer;
};
Holds<Argument> holds;
Elsewhere *elsewhere_pointer;
int use();
Twice *second_use;
// ---- elsewhere.cpp
struct Elsewhere {
    int value;
};
Elsewhere elsewhere;
struct Remote {
    Remote();
    virtual ~Remote();
    virtual int get();
};
Remote::~Remote();
