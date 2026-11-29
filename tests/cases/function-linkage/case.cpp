int sink(int) noexcept;
extern "C" int c_declared(int) noexcept;
extern "C" int c_defined(int x) { return sink(x); }
extern "C" [[noreturn]] void c_abort() { __builtin_trap(); }
namespace api {
extern "C" int c_in_namespace(int x) { return sink(x + 1); }
int external(int x) { return sink(x + 2); }
}  // namespace api
[[gnu::noinline]] static int internal_helper(int x) { return sink(x * 2); }
static inline int inlined_helper(int x) { return sink(x * 3); }
extern "C" {
[[gnu::noinline]] static int c_block_static(int x) { return sink(x * 4); }
}
namespace {
[[gnu::noinline]] int unnamed_helper(int x) { return sink(x * 5); }
struct Hidden {
  int v;
};
}  // namespace
template <class T>
[[gnu::noinline]] int pick(T t) {
  return sink(sizeof(t));
}
int main() {
  if (sink(0)) c_abort();
  return internal_helper(1) + inlined_helper(2) + c_block_static(3) + unnamed_helper(4) + pick(Hidden{5}) + pick(6) +
         c_declared(7);
}
