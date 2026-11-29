struct alignas(2) Pack2 {
    char c;
    int i;
    char d;
    double x;
};
struct __attribute__((packed)) alignas(2) Pack2Bits {
    char c;
    int a : 20;
    int b : 20;
    int i;
};
union __attribute__((packed)) alignas(2) Pack2Union {
    char c[5];
    int i;
};
typedef struct alignas(2) {
    char c;
    int i;
} Pack2Typedef;
union alignas(2) Pack2Wide {
    double d;
    char c[8];
};
struct alignas(2) Pack2Holder {
    char c;
    alignas(2) struct alignas(2) {
        char c;
        int i;
    } inline_member;
};
template<typename T>
struct Pack2Template;
template<>
struct alignas(2) Pack2Template<int> {
    char c;
    int value;
};
struct alignas(1) Pack1Double {
    double d;
};
struct alignas(4) Outer {
    char c;
    struct alignas(4) Inner {
        char c;
        double d;
    };
    alignas(4) Outer::Inner inner;
    double d;
};
struct alignas(8) Pack8 {
    char c;
    double d;
};
Pack2 pack2;
Pack2Bits pack2_bits;
Pack2Union pack2_union;
Pack2Typedef pack2_typedef;
Outer outer;
Pack8 pack8;
Pack2Wide pack2_wide;
Pack2Holder pack2_holder;
Pack2Template<int> pack2_template;
Pack1Double pack1_double;
