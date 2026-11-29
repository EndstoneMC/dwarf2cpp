using Int16 __attribute__((aligned(16))) = int;
using Long32 __attribute__((aligned(32))) = long;
typedef struct {
    int x;
} Anon8 __attribute__((aligned(8)));
struct alignas(16) Gnu {
    int x;
};
struct alignas(64) Holder {
    alignas(16) Int16 value;
    alignas(32) Long32 wide;
    alignas(8) Anon8 anon;
};
Holder holder;
Gnu gnu;
