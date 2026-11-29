template <int N>
int scaled = N * 2;

template <int N>
struct Box {
  int values[N + 1];
};

template <int N>
[[gnu::noinline]] int twice() { return N * 2; }

#define FIELDS int a; int b; int c; int d; int e; int f; int g; int h; int i; int j;
#define GETTERS int get() const; int get(); int get(int) const; int get(long) const; int set(int); int set(long); int take() &; int take() &&;

struct Wide {
  FIELDS GETTERS
  template <typename U>
  int pick(U u) { return a + static_cast<int>(u); }
};
