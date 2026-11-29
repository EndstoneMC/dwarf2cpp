// ---- case.cpp
struct OnlyPointer;
OnlyPointer *only_pointer;
enum class Opaque : int;
Opaque *opaque_pointer;
enum class Small : char;
Small *small_pointer;
class OnlyClass;
OnlyClass *only_class;
union OnlyUnion;
OnlyUnion *only_union;
struct Twice;
Twice *first_use;
struct Gadget;
// declaration only
struct Dynamic {
    Dynamic();
    ~Dynamic();
    int get();
    int with(Gadget *);
};
Dynamic *dynamic_pointer;
namespace outer {
struct Inner;
Inner *inner_pointer;
} // namespace outer
namespace {
struct Hidden;
Hidden *hidden_pointer;
} // namespace anonymous
struct Holder {
    struct Nested;
    Holder::Nested *nested;
};
Holder holder;
struct Member;
struct Uses {
    Member *member;
};
Uses uses;
struct Parameter;
void take(Parameter *);
struct Aliased;
using Alias = Aliased *;
Alias alias;
template<>
struct Box<int>;
Box<int> *box_pointer;
struct Argument;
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
