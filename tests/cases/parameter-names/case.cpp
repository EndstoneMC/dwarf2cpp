#include "header.h"

int sink(int) noexcept;
int ext(int extName);

struct S {
  S(int width, int height);
  ~S();
  void set(int declName);
  static int sf(int a, int b);
  int inl(int q) { return sink(q) + 1; }
  void unnamedDef(int hdrName);
  int unused(int u1, int u2, int u3);
  int variadic(int n, ...);
  int varInline(int n, ...) { return sink(n); }
};

S::S(int w, int h) { sink(w + h); }
S::~S() { sink(0); }
void S::set(int defName) { sink(defName); }
int S::sf(int a, int b) { return sink(a) + b; }
void S::unnamedDef(int) { sink(7); }
int S::unused(int u1, int, int u3) { return sink(u1 + u3); }
int S::variadic(int n, ...) {
  __builtin_va_list ap;
  __builtin_va_start(ap, n);
  int v = __builtin_va_arg(ap, int);
  __builtin_va_end(ap);
  return sink(n + v);
}

template <typename... A>
int pack(A... args) {
  return sink(sizeof...(args)) + sink((int)(args + ...));
}

struct B1 {
  virtual int f(int a);
};
struct B2 {
  virtual int g(int b);
};
struct D : B1, B2 {
  int g(int c) override;
};
int B1::f(int a) { return sink(a); }
int B2::g(int b) { return sink(b); }
int D::g(int c) { return sink(c + 1); }

struct VB {
  int v;
};
struct VD : virtual VB {
  VD(int q);
};
VD::VD(int q) { sink(q); }

extern "C" int cfun(int cx) { return sink(cx); }

namespace {
struct Impl {
  int run(int declRun);
};
}  // namespace

int Impl::run(int caseRun) { return sink(caseRun); }

int use(int k) {
  S s(1, 2);
  s.set(k);
  VD vd(k);
  D d;
  H h(k);
  h.m(k);
  Impl impl;
  return s.inl(k) + s.varInline(k, 1) + pack(1, 2.0, 'c') + ext(k) + d.g(k) + S::sf(k, k) + hfree(k) + hc(k) +
         h.im(sink(k)) + H::sm(k) + impl.run(k);
}
