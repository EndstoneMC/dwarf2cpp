#include "shared.h"

namespace lib {
struct VBase {
  int vb;
  virtual ~VBase() = default;
};

template <class T>
struct Box {
  T value;
};

enum class Kind { First, Second };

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
  Inner inner;
};
}  // namespace lib

void lib::Plain::method() {}

lib::Holder holder;
lib::VBase vbase;
lib::Shared shared;
