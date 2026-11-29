int sink(int);
static auto add = [](int a, int b) -> int {};
static auto counter = [/* int */ n]() mutable -> int {};
static auto twice = /* class {
    template<typename x:auto>
    auto operator()(x:auto x) const;

public:
    template<>
    int operator()<int>(int x) const;
} */;
int (*pointer)(int); /* [](int x) -> int {} */;
struct Holder {
    static inline auto callback = [](int x) -> int {};
    int value;
};
static struct {
    int operator()(int x) const;
} functor;
int use(int k);
Holder holder;
