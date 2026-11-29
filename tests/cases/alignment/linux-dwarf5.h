using Int16 alignas(16) = int;
using Long32 alignas(32) = long;
typedef struct {
    int x;
} Anon8 alignas(8);
struct Gnu alignas(16) {
    int x;
};
struct Holder alignas(64) {
    alignas(16) Int16 value;
    alignas(32) Long32 wide;
    alignas(8) Anon8 anon;
};
Holder holder;
Gnu gnu;
