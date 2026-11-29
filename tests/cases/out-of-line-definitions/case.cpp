#include "header.h"

void W::same(int a) { sink(a); }

struct L {
  void here(int d);
};

void W::other(int b) { sink(b); }
void L::here(int d) { sink(d); }

int use(int k) {
  W w;
  L l;
  l.here(k);
  return w.inl(k);
}
