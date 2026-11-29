int sink(int) noexcept;

[[gnu::noinline]] inline int twice(int x) { return sink(x * 2); }
inline int folded(int x) { return sink(x * 3); }
[[gnu::noinline]] constexpr int squared(int x) { return x * x; }
extern "C" [[gnu::noinline]] inline int c_inline(int x) { return sink(x * 4); }
[[gnu::noinline]] static inline int internal(int x) { return sink(x * 5); }
namespace {
[[gnu::noinline]] inline int hidden(int x) { return sink(x * 6); }
}  // namespace
template <class T>
[[gnu::noinline]] T identity(T t) {
  return t;
}

struct Widget {
  Widget(int v);
  int get() const;
  static int make(int x);
  int value;
};
inline Widget::Widget(int v) : value(sink(v)) {}
[[gnu::noinline]] inline int Widget::get() const { return sink(value); }
[[gnu::noinline]] inline int Widget::make(int x) { return sink(x + 7); }

template <class T>
struct Box {
  T get() const;
  T value;
};
template <class T>
[[gnu::noinline]] T Box<T>::get() const {
  return value;
}
