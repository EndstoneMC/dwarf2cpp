#include "header.h"

int sink(int) noexcept;

int hfree(int defFree) { return sink(defFree); }
extern "C" int hc(int defC) { return sink(defC); }
H::H(int defW) { sink(defW); }
H::~H() { sink(1); }
void H::m(int defM) { sink(defM); }
int H::sm(int defS) { return sink(defS); }

namespace {
struct Impl {
  int run(int declRun);
  int walk(int declWalk);
};
}  // namespace

int Impl::walk(int defsWalk) { return sink(defsWalk); }

int useDefs(int q) {
  Impl impl;
  return impl.walk(q);
}
