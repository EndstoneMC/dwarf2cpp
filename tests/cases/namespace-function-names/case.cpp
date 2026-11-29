namespace foo {
int foo(int value) { return value + 1; }
}  // namespace foo

namespace Box {
template <typename T>
T Box(T value) {
  return value;
}
template int Box<int>(int);
}  // namespace Box

struct Widget {
  Widget(int size);
  ~Widget();
  int size;
};

Widget::Widget(int size) : size(size) {}
Widget::~Widget() {}
