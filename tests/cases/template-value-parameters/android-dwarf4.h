enum class Mode {
    off,
    on,
};
struct Widget {
    int get();
};
template<void (*F)()>
struct Callback; 
template<>
struct Callback<&callback> {
    int x;
};
Callback<&callback> on_callback;
template<int (Widget::*F)()>
struct Method; 
template<>
struct Method<&Widget::get> {
    int x;
};
Method<&Widget::get> on_get;
template<bool B = true, char C = 'a', Mode M = Mode::on, short S = (short)-1, unsigned long U = 18446744073709551615UL>
struct Values {
    int x;
};
extern template struct Values<>;
extern template struct Values<false, 'z', Mode::off, (short)2, 3UL>;
Values<> defaults;
Values<false, 'z', Mode::off, (short)2, 3UL> chosen;
template<int N>
int scaled; 
template<>
int scaled<4>; 
template<>
int scaled<5>;
int use();
template<int... Ns>
struct Ints {
    int x;
};
extern template struct Ints<>;
extern template struct Ints<1, 2, 3>;
Ints<> no_ints;
Ints<1, 2, 3> ints;
template<typename... Ts>
struct Templates; 
template<>
struct Templates<> {
    int x;
};
Templates<> no_templates;
