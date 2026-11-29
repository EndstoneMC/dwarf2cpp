#include "shared.h"

template <typename T>
int helper() {
  static Box<T> b;
  return b.count();
}

int late() { return helper<int>(); }
