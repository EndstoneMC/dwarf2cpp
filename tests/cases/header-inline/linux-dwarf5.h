// ---- case.cpp
int external(int x);
int use(int k);
// ---- header.h
int sink(int);
inline int twice(int x);
inline int folded(int x);
inline int squared(int x);
extern "C" inline int c_inline(int x);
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
inline Widget::Widget(int v);
inline int Widget::get() const;
inline int Widget::make(int x);
template<typename T>
struct Box; 
template<>
struct Box<int> {
    int get() const;
    int value;
};
int Box<int>::get() const;
