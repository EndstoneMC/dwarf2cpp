// ---- case.cpp
namespace ns {
auto scoped = [](int x) -> int {};
} // namespace ns
struct Owner {
    static inline auto member = [](int x) -> int {};
};
(lambda at case.cpp:12) make();
/* [](int x) -> int {} */;
int one(int k);
// ---- header.h
int sink(int);
template<typename F>
int by_value(F fn);
template<>
int by_value<(lambda at case.cpp:16:12)>((lambda at case.cpp:16:12) fn);
template<>
int by_value<(lambda at ./header.h:14:21)>((lambda at ./header.h:14:21) fn);
template<typename F>
int by_forward(F &&fn);
template<>
int by_forward<(lambda at case.cpp:16:12) &>((lambda at case.cpp:16:12) &fn);
template<>
int by_forward<(lambda at case.cpp:18:12) &>((lambda at case.cpp:18:12) &fn);
template<>
int by_forward<(lambda at case.cpp:19:67)>((lambda at case.cpp:19:67) &&fn);
template<typename F>
int by_const(const F &fn);
template<>
int by_const<ns::(lambda at case.cpp:4:22)>(const ns::(lambda at case.cpp:4:22) &fn);
template<typename F>
int by_pointer(F *fn);
template<>
int by_pointer<(lambda at case.cpp:17:12)>((lambda at case.cpp:17:12) *fn);
template<typename F>
struct Task;
template<>
struct Task<Owner::(lambda at case.cpp:8:31)> {
    inline auto fn = [](int x) -> int {};
    Task(const Owner::(lambda at case.cpp:8:31) &f);
    int run();
};
auto twice = [](int x) -> int {};
