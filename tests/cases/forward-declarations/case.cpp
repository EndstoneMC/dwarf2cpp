struct OnlyPointer;
OnlyPointer *only_pointer;

enum class Opaque : int;
Opaque *opaque_pointer;

enum class Small : unsigned char;
Small *small_pointer;

class OnlyClass;
OnlyClass *only_class;

union OnlyUnion;
OnlyUnion *only_union;

struct Twice;
Twice *first_use;

struct Gadget;
struct Dynamic {
  Dynamic();
  virtual ~Dynamic();
  virtual int get();
  int with(Gadget *);
};
Dynamic *dynamic_pointer;

namespace outer {
struct Inner;
Inner *inner_pointer;
}  // namespace outer

namespace {
struct Hidden;
__attribute__((used)) Hidden *hidden_pointer;
}  // namespace

struct Holder {
  struct Nested;
  Nested *nested;
};
Holder holder;

struct Member;
struct Uses {
  Member *member;
};
Uses uses;

struct Parameter;
void take(Parameter *) {}

struct Aliased;
using Alias = Aliased *;
Alias alias;

template <typename T>
struct Box;
Box<int> *box_pointer;

struct Argument;
template <typename T>
struct Holds {
  T *pointer;
};
Holds<Argument> holds;

class Elsewhere;
Elsewhere *elsewhere_pointer;

struct Remote {
  Remote();
  virtual ~Remote();
  virtual int get();
};

int use() {
  Dynamic dynamic;
  Remote remote;
  return dynamic.get() + dynamic.with(nullptr) + remote.get();
}

Twice *second_use;
