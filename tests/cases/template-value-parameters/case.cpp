enum class Mode { off, on };

struct Widget {
    int get();
};

void callback();

template <void (*F)()>
struct Callback {
    int x;
};

Callback<&callback> on_callback;

template <int (Widget::*F)()>
struct Method {
    int x;
};

Method<&Widget::get> on_get;

template <bool B = true, char C = 'a', Mode M = Mode::on, short S = -1, unsigned long U = ~0UL>
struct Values {
    int x;
};

Values<> defaults;
Values<false, 'z', Mode::off, 2, 3> chosen;

template <int N>
int scaled = N * 2;

int use()
{
    return scaled<4> + scaled<5>;
}

template <int... Ns>
struct Ints {
    int x;
};

Ints<> no_ints;
Ints<1, 2, 3> ints;

template <template <typename> class... Ts>
struct Templates {
    int x;
};

Templates<> no_templates;
