namespace foo {
foo(int value);
} // namespace foo
namespace Box {
template<typename T>
Box(int value); 
template<>
Box<int>(int value);
} // namespace Box
struct Widget {
    Widget(int size);
    ~Widget();
    int size;
};
Widget::Widget(int size);
Widget::~Widget();
