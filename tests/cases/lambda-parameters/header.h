int sink(int) noexcept;

template <typename F> __attribute__((noinline)) int by_value(F fn) { return fn(1); }
template <typename F> __attribute__((noinline)) int by_forward(F &&fn) { return fn(2); }
template <typename F> __attribute__((noinline)) int by_const(const F &fn) { return fn(3); }
template <typename F> __attribute__((noinline)) int by_pointer(F *fn) { return (*fn)(4); }

template <typename F> struct Task {
  F fn;
  __attribute__((noinline)) Task(const F &f) : fn(f) {}
  __attribute__((noinline)) int run() { return fn(5); }
};

inline auto twice = [](int x) { return sink(x * 2); };
