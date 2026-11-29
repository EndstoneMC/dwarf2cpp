// ---- case.cpp
int external(int x);
int use(int k);
// ---- header.h
int sink(int);
int twice(int x);
int folded(int x);
int squared(int x);
extern "C" int c_inline(int x);
static int internal(int x);
namespace {
int hidden(int x);
} // namespace anonymous
template<typename T>
T identity(T t); 
template<>
int identity<int>(int t);
struct Widget {
    Widget(int v);
    int get() const;
    static int make(int x);
    int value;
};
Widget::Widget(int v);
int Widget::get() const;
int Widget::make(int x);
template<typename T>
struct Box; 
template<>
struct Box<int> {
    int get() const;
    int value;
};
int Box<int>::get() const;
