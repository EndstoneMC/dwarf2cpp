int sink(int) noexcept;

auto add = [](int a, int b) { return sink(a + b); };
auto counter = [n = 0]() mutable { return ++n; };
auto twice = [](auto x) { return x + x; };
int (*pointer)(int) = [](int x) { return sink(x); };

struct Holder {
  static inline auto callback = [](int x) { return sink(x * 2); };
  int value;
};

struct {
  __attribute__((noinline)) int operator()(int x) const { return sink(x); }
} functor;

int use(int k) { return add(k, 1) + counter() + twice(k) + Holder::callback(k) + functor(k); }
Holder holder;
