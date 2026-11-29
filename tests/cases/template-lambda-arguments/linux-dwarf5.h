// ---- case.cpp
int one(Grid &grid, int k);
// ---- header.h
int sink(int);
template<typename... Ts>
struct R {
    int n;
};
extern template struct R<(lambda at case.cpp:4:12)>;
extern template struct R<(lambda at case.cpp:5:12)>;
extern template struct R<(lambda at case.cpp:4:12), (lambda at case.cpp:5:12)>;
extern template struct R<(lambda at case.cpp:4:12), (lambda at case.cpp:5:12), (lambda at case.cpp:6:12), (lambda at case.cpp:7:12)>;
extern template struct R<(lambda at case.cpp:4:12), (lambda at case.cpp:5:12), (lambda at case.cpp:6:12), (lambda at case.cpp:7:12), (lambda at case.cpp:8:12), (lambda at case.cpp:9:12), (lambda at case.cpp:4:12)>;
extern template struct R<(lambda at other.cpp:4:12)>;
extern template struct R<(lambda at other.cpp:5:12), (lambda at other.cpp:6:12)>;
extern template struct R<(lambda at other.cpp:4:12), (lambda at other.cpp:5:12), (lambda at other.cpp:6:12)>;
extern template struct R<(lambda at other.cpp:4:12), (lambda at other.cpp:5:12), (lambda at other.cpp:6:12), (lambda at other.cpp:4:12), (lambda at other.cpp:5:12), (lambda at other.cpp:6:12)>;
template<typename... Ts>
R<Ts...> run(int a, Ts ...ts); 
template<>
R<(lambda at case.cpp:4:12)> run<(lambda at case.cpp:4:12)>(int a, class ts); 
template<>
R<(lambda at case.cpp:5:12)> run<(lambda at case.cpp:5:12)>(int a, class ts); 
template<>
R<(lambda at case.cpp:4:12), (lambda at case.cpp:5:12)> run<(lambda at case.cpp:4:12), (lambda at case.cpp:5:12)>(int a, class ts, class ts); 
template<>
R<(lambda at case.cpp:4:12), (lambda at case.cpp:5:12), (lambda at case.cpp:6:12), (lambda at case.cpp:7:12)> run<(lambda at case.cpp:4:12), (lambda at case.cpp:5:12), (lambda at case.cpp:6:12), (lambda at case.cpp:7:12)>(int a, class ts, class ts, class ts, class ts); 
template<>
R<(lambda at case.cpp:4:12), (lambda at case.cpp:5:12), (lambda at case.cpp:6:12), (lambda at case.cpp:7:12), (lambda at case.cpp:8:12), (lambda at case.cpp:9:12), (lambda at case.cpp:4:12)> run<(lambda at case.cpp:4:12), (lambda at case.cpp:5:12), (lambda at case.cpp:6:12), (lambda at case.cpp:7:12), (lambda at case.cpp:8:12), (lambda at case.cpp:9:12), (lambda at case.cpp:4:12)>(int a, class ts, class ts, class ts, class ts, class ts, class ts, class ts); 
template<>
R<(lambda at other.cpp:4:12)> run<(lambda at other.cpp:4:12)>(int a, class ts); 
template<>
R<(lambda at other.cpp:5:12), (lambda at other.cpp:6:12)> run<(lambda at other.cpp:5:12), (lambda at other.cpp:6:12)>(int a, class ts, class ts); 
template<>
R<(lambda at other.cpp:4:12), (lambda at other.cpp:5:12), (lambda at other.cpp:6:12)> run<(lambda at other.cpp:4:12), (lambda at other.cpp:5:12), (lambda at other.cpp:6:12)>(int a, class ts, class ts, class ts); 
template<>
R<(lambda at other.cpp:4:12), (lambda at other.cpp:5:12), (lambda at other.cpp:6:12), (lambda at other.cpp:4:12), (lambda at other.cpp:5:12), (lambda at other.cpp:6:12)> run<(lambda at other.cpp:4:12), (lambda at other.cpp:5:12), (lambda at other.cpp:6:12), (lambda at other.cpp:4:12), (lambda at other.cpp:5:12), (lambda at other.cpp:6:12)>(int a, class ts, class ts, class ts, class ts, class ts, class ts);
struct Grid {
    int a; int b; int c; int d; int e; int f; int g;
    template<typename F>
    int each(F fn); 
    template<>
    int each<(lambda at case.cpp:4:12)>(class fn); 
    template<>
    int each<(lambda at case.cpp:5:12)>(class fn); 
    template<>
    int each<(lambda at case.cpp:6:12)>(class fn); 
    template<>
    int each<(lambda at case.cpp:7:12)>(class fn); 
    template<>
    int each<(lambda at case.cpp:8:12)>(class fn); 
    template<>
    int each<(lambda at case.cpp:9:12)>(class fn); 
    template<>
    int each<(lambda at other.cpp:4:12)>(class fn); 
    template<>
    int each<(lambda at other.cpp:5:12)>(class fn);
};
// ---- other.cpp
int two(Grid &grid, int k);
