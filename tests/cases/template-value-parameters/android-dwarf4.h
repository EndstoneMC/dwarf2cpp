enum class Mode {
    off = 0,
    on = 1,
};
struct Widget {
    int get();
};
template<void (*)() F>
struct Callback; 
template<>
struct Callback<&callback> {
    int x;
};
Callback<&callback> on_callback;
template<int (Widget::*)() F>
struct Method; 
template<>
struct Method<&Widget::get> {
    int x;
};
Method<&Widget::get> on_get;
template<bool B = 1, char C = 97, Mode M = 1, short S = -1, unsigned long U = 18446744073709551615>
struct Values; 
template<>
struct Values<> {
    int x;
}; 
template<>
struct Values<false, 'z', (Mode)0, (short)2, 3UL> {
    int x;
};
Values<> defaults;
Values<false, 'z', (Mode)0, (short)2, 3UL> chosen;
template<int N>
int scaled; 
template<>
int scaled;
int use();
