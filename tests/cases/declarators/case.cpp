struct S {
  int m;
  void f(int);
  void g() const;
  void h() &&;
  void v() volatile;
};

struct Declarators {
  void (*fp)(int, ...);
  int (*pa)[3];
  void (*afp[4])(int);
  int (*(*ffp)(int))(char);
  int S::*dm;
  void (S::*mf)(int);
  void (S::*cmf)() const;
  void (S::*rmf)() &&;
  void (S::*vmf)() volatile;
  void (S::*amf[2])(int);
  const int *volatile pcv;
  int *__restrict rp;
  _Atomic(int) at;
  _Atomic(int) *ap;
  int *__restrict arp[2];
  int *const __restrict crp = nullptr;
  int *volatile __restrict vrp;
  int (*const __restrict cpa)[3] = nullptr;
  int *__restrict const carp[2] = {};
  _Atomic(int *) atp;
  const char *const *ppc;
  int arr2[2][3];
  float __attribute__((vector_size(16))) vec;
  decltype(nullptr) np;
  __int128 i128;
  void (*nfp)(int) noexcept;
  int (S::**pcm)[2];
  int (*const (*fra)[2])(int);
};

S s;
Declarators declarators;

void use(int (&ra)[3], void (&fr)(int), int *const cp, const int carr[2], void (S::*const cmfp)(int), int (&&rr)[2]) {}
void use2(unsigned char *const __restrict dest, const unsigned char *__restrict src, const _Atomic(int) cat) {}
