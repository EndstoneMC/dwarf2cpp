int sink(int) noexcept;

inline auto twice = [](int x) { return sink(x * 2); };

struct Owner {
  static inline auto member = [](int x) { return sink(x + 1); };
  static constexpr auto constant = [](int x) { return x + 2; };
  decltype(twice) copy;
  int after;
};

template <typename F> struct Box {
  F fn;
  int n;
};

int one(int k) {
  auto a = [k](int x) { return sink(x + k); };
  Owner owner{};
  Box<decltype(a)> box{a, k};
  return owner.copy(k) + owner.after + Owner::member(k) + Owner::constant(k) + box.fn(k) + box.n;
}
