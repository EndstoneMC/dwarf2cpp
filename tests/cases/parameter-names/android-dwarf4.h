// ---- case.cpp
int sink(int);
int ext(int);
struct S {
    S(int w, int h);
    ~S();
    void set(int defName);
    static int sf(int a, int b);
    int inl(int q);
    void unnamedDef(int);
    int unused(int u1, int, int u3);
    int variadic(int n, ...);
    int varInline(int n, ...);
};
S::S(int w, int h);
S::~S();
void S::set(int defName);
int S::sf(int a, int b);
void S::unnamedDef(int);
int S::unused(int u1, int, int u3);
int S::variadic(int n, ...);
template<typename... A>
int pack(A... args); 
template<>
int pack<int, double, char>(int args, double args, char args);
struct B1 {
    virtual int f(int a);
};
struct B2 {
    virtual int g(int b);
};
struct D : B1, B2 {
    virtual int g(int c);
};
int B1::f(int a);
int B2::g(int b);
int D::g(int c);
struct VB {
    int v;
};
struct VD : virtual VB {
    VD(int q);
};
VD::VD(int q);
int cfun(int cx);
namespace {
struct Impl {
    int run(int caseRun);
};
} // namespace anonymous
int (anonymous namespace)::Impl::run(int caseRun);
int use(int k);
// ---- defs.cpp
int sink(int);
int hfree(int defFree);
int hc(int defC);
H::H(int defW);
H::~H();
void H::m(int defM);
int H::sm(int defS);
namespace {
struct Impl {
    int run(int);
    int walk(int defsWalk);
};
} // namespace anonymous
int (anonymous namespace)::Impl::walk(int defsWalk);
int useDefs(int q);
// ---- header.h
int hfree(int defFree);
int hc(int defC);
struct H {
    H(int defW);
    ~H();
    void m(int defM);
    int im(int);
    static int sm(int defS);
};
