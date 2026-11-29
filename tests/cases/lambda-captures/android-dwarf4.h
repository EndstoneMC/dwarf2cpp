int sink(int);
int global;
static auto by_value = [/* int */ n]() -> int {};
static auto by_reference = [/* int & */ &r]() -> int {};
static auto with_mutable = [/* int */ n]() mutable -> int {};
static auto no_result = [](int a, int b) {};
auto made = [/* int */ x, /* int & */ &y](int z) -> int {};
struct Widget {
    int value;
    (lambda at case.cpp:20) copier();
};
Widget widget;
auto widget_getter = [this]() -> int {};
auto widget_copier = [*this]() -> int {};
int use(int k);
