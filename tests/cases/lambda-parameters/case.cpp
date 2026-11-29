#include "header.h"

namespace ns {
inline auto scoped = [](int x) { return sink(x); };
}

struct Owner {
  static inline auto member = [](int x) { return sink(x + 1); };
};

__attribute__((noinline)) auto make() {
  return [](int x) { return sink(x + 6); };
}

int one(int k) {
  auto a = [](int x) { return sink(x); };
  auto b = [k](int x) { return sink(x + k); };
  auto c = [k](int x) { return sink(x - k); };
  return by_value(a) + by_forward(a) + by_forward(c) + by_forward([](int x) { return sink(x + 3); }) +
         by_const(ns::scoped) + by_pointer(&b) + Task(Owner::member).run() + make()(k) + by_value(twice);
}
