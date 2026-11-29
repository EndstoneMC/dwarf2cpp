int sink(int) noexcept;
int global = 1;

auto by_value = [n = 2]() { return sink(n); };
auto by_reference = [&r = global]() { return sink(r); };
auto with_mutable = [n = 0]() mutable { return ++n; };
auto no_result = [](int a, int b) { sink(a + b); };

inline auto make(int x, int &y) {
  return [x, &y](int z) { return sink(x + y + z); };
}
auto made = make(1, global);

struct Widget {
  int value;
  auto getter() {
    return [this] { return sink(value); };
  }
  auto copier() {
    return [*this] { return sink(value); };
  }
};
Widget widget;
auto widget_getter = widget.getter();
auto widget_copier = widget.copier();

int use(int k) {
  no_result(k, 1);
  return by_value() + by_reference() + with_mutable() + made(k) + widget_getter() + widget_copier();
}
