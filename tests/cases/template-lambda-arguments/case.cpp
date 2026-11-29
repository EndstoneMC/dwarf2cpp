#include "header.h"

int one(Grid &grid, int k) {
  auto a = [](int x) { return sink(x); };
  auto b = [](int x) { return sink(x + 1); };
  auto c = [](int x) { return sink(x + 2); };
  auto d = [](int x) { return sink(x + 3); };
  auto e = [](int x) { return sink(x + 4); };
  auto f = [k](int x) { return sink(x + k); };
  return run(k, a).n + run(k, b).n + run(k, a, b).n + run(k, a, b, c, d).n + run(k, a, b, c, d, e, f, a).n +
         grid.each(a) + grid.each(b) + grid.each(c) + grid.each(d) + grid.each(e) + grid.each(f);
}
