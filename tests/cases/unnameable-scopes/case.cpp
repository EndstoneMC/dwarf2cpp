#pragma clang diagnostic ignored "-Wnon-c-typedef-for-linkage"

int sink(int) noexcept;

typedef struct {
  int f(int a);
} Unnamed;

int Unnamed::f(int a) { return sink(a); }

int local(int k) {
  struct Local {
    int g(int b);
  };
  if (k > 0) {
    struct Nested {
      __attribute__((noinline)) int h(int c) { return sink(c); }
    };
    return Nested().h(k);
  }
  return sink(k);
}

auto lambda = [](int d) { return sink(d); };

int use(int k) { return Unnamed().f(k) + lambda(k) + local(k); }
