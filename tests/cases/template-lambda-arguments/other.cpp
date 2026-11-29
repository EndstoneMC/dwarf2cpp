#include "header.h"

int two(Grid &grid, int k) {
  auto g = [](int x) { return sink(x * 2); };
  auto h = [](int x) { return sink(x * 3); };
  auto i = [](int x) { return sink(x * 4); };
  return run(k, g).n + run(k, h, i).n + run(k, g, h, i).n + run(k, g, h, i, g, h, i).n + grid.each(g) + grid.each(h);
}
