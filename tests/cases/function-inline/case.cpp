int sink(int value);

inline int add(int a, int b) { return sink(a) + b; }
inline __attribute__((noinline)) int multiply(int a, int b) { return sink(a * b); }
constexpr __attribute__((noinline)) int square(int x) { return x * x; }
static inline int subtract(int a, int b) { return sink(a - b); }

struct Counter {
  int get() const { return sink(value); }
  inline void reset();
  __attribute__((noinline)) void step() { value = add(value, 1); }
  void bump();
  int value;
};

inline void Counter::reset() { value = sink(0); }
void Counter::bump() { value = add(value, 2); }

int use(Counter &counter, int x) {
  counter.reset();
  counter.step();
  return multiply(x, subtract(x, 1)) + square(x) + counter.get();
}
