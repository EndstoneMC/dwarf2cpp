int sink(int) noexcept;

template <typename... Ts> struct R {
  int n;
};

template <typename... Ts> __attribute__((noinline)) R<Ts...> run(int a, Ts... ts) {
  return {sink(a + (ts(a) + ... + 0))};
}

struct Grid {
  int a, b, c, d, e, f, g;
  template <typename F> __attribute__((noinline)) int each(F fn) { return fn(a) + fn(g); }
};
