int sink(int) noexcept;

const auto internal = [](int x) { return sink(x); };
inline constexpr auto shared = [](int x) { return sink(x + 1); };
const auto *pointer = &internal;

struct Owner {
  static constexpr auto constant = [](int x) { return x + 2; };
  static inline const auto captured = [n = 3](int x) { return x + n; };
};

int use(int k) { return internal(k) + shared(k) + (*pointer)(k) + Owner::constant(k) + Owner::captured(k); }
