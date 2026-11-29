int a, b;
struct S {
  int v;
  int w;
};

template <auto V> int var = 0;
template <int N, int *P> int mix = N;
template <int &R> int ref = 0;
template <auto... Vs> int pack = 0;

int use() {
  return var<&a> + var<&b> + var<nullptr> + var<1.5> + var<2.5> + var<0.5f> + var<2.5L> + var<S{1}> + var<S{2}> +
         var<&S::v> + var<&S::w> + var<(__int128)1 << 100> + var<(unsigned __int128)1 << 101> + mix<1, &a> +
         mix<2, &b> + ref<a> + ref<b> + pack<&a, 1.5> + pack<&b>;
}
