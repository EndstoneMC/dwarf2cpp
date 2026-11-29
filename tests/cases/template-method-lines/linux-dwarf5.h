// ---- case.cpp
template<typename T>
int helper();
template<>
int helper<int>();
int late();
// ---- other.cpp
Box<int> early;
int first();
// ---- shared.h
template<typename T>
struct Box;
template<>
struct Box<int> {
    int count();
    int count(int);
    int other();
    int v;
    int count();
};
