int sink(int);
static auto add = /* class {
public:
    int operator()(int a, int b) const;
} */;
static auto counter = /* class {
    int n;

public:
    int operator()();
} */;
static auto twice = /* class {
    template<typename x:auto>
    auto operator()(x:auto x) const;

public:
    template<>
    int operator()<int>(int x) const;
} */;
int (*pointer)(int); /* class {
public:
    int operator()(int x) const;
} */;
struct Holder {
    static auto callback = /* class {
    public:
        int operator()(int x) const;
    } */;
    int value;
};
static struct {
    int operator()(int x) const;
} functor;
int use(int k);
Holder holder;
