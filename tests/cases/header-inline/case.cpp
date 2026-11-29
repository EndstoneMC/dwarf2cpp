#include "header.h"

int external(int x) { return sink(x + 8); }

int use(int k) {
  Widget w(k);
  Box<int> b{k};
  return twice(k) + folded(k) + squared(k) + c_inline(k) + internal(k) + hidden(k) + identity(k) + w.get() +
         Widget::make(k) + b.get() + external(k);
}
