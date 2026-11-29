int sink(int);
const auto internal = [](int x) -> int {};
const auto shared = [](int x) -> int {};
static const (lambda at case.cpp:3) *pointer;
struct Owner {
    static inline const auto constant = [](int x) -> int {};
    static inline const auto captured = [/* int */ n](int x) -> int {};
};
int use(int k);
