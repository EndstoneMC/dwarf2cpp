int sink(int);
int global;
static auto by_value = /* class {
    int n;

public:
    int operator()() const;
} */;
static auto by_reference = /* class {
    int &r;

public:
    int operator()() const;
} */;
static auto with_mutable = /* class {
    int n;

public:
    int operator()();
} */;
static auto no_result = /* class {
public:
    void operator()(int a, int b) const;
} */;
auto made = /* class {
    int x; int &y;

public:
    int operator()(int z) const;
} */;
struct Widget {
    int value;
    class copier();
};
Widget widget;
auto widget_getter = /* class {
    Widget *this;

public:
    int operator()() const;
} */;
auto widget_copier = /* class {
    Widget this;

public:
    int operator()() const;
} */;
int use(int k);
