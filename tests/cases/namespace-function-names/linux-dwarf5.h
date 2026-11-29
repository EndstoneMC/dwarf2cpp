namespace foo {
int foo(int value);
} // namespace foo
namespace Box {
template<typename T>
int Box(int value); 
template<>
int Box<int>(int value);
} // namespace Box
struct Widget {
    Widget(int size);
    ~Widget();
    int size;
};
Widget::Widget(int size);
Widget::~Widget();
