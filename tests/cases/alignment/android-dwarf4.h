using Int16 = int;
using Long32 = long;
typedef struct {
    int x;
} Anon8;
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
