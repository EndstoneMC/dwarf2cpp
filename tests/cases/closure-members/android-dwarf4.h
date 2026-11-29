int sink(int);
struct Owner {
    static inline auto member = [](int x) -> int {};
    static const Owner::class constant; /* [](int x) -> int {} */;
    inline auto copy = [](int x) -> int {};
    int after;
};
template<typename F>
struct Box;
template<>
struct Box<(lambda at case.cpp:18:12)> {
    inline auto fn = [/* int */ k](int x) -> int {};
    int n;
};
int one(int k);
