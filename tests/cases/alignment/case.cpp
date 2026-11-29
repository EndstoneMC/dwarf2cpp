typedef int Int16 __attribute__((aligned(16)));
using Long32 __attribute__((aligned(32))) = long;

typedef struct {
  int x;
} Anon8 __attribute__((aligned(8)));

struct __attribute__((aligned(16))) Gnu {
  int x;
};

struct alignas(64) Holder {
  Int16 value;
  Long32 wide;
  Anon8 anon;
};

Holder holder;
Gnu gnu;
