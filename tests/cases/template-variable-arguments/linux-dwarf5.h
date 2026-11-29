int a; int b;
struct S {
    int v;
    int w;
};
template<int *V>
int var;
template<>
int var<>;
template<std::nullptr_t V>
int var;
template<double V>
int var;
template<float V>
int var;
template<long double V>
int var;
template<S V>
int var;
template<int S::*V>
int var;
template<__int128 V>
int var;
template<unsigned __int128 V>
int var;
template<int N, int *P>
int mix;
template<>
int mix<1, >;
template<>
int mix<2, >;
template<int &R>
int ref;
template<>
int ref<>;
template<auto... Vs>
int pack;
template<>
int pack<, >;
template<int *... Vs>
int pack;
template<>
int pack<>;
int use();
