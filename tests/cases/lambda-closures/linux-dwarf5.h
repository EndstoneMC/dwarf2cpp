int sink(int);
static class {
public:
    int operator()(int a, int b) const;
} add;
static class {
    int n;

public:
    int operator()();
} counter;
static class {
    template<typename x:auto>
    auto operator()(x:auto x) const;

public:
    template<>
    int operator()<int>(int x) const;
} twice;
int (*pointer)(int); class {
public:
    int operator()(int x) const;
};
struct Holder {
    static class {
    public:
        int operator()(int x) const;
    } callback;
    int value;
};
static struct {
    int operator()(int x) const;
} functor;
int use(int k);
Holder holder;
