_Pragma("pack(push, 2)") struct Pack2 {
    _Pragma("pack(pop)")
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
typedef _Pragma("pack(push, 2)") struct {
    _Pragma("pack(pop)")
    char c;
    int i;
} Pack2Typedef;
_Pragma("pack(push, 2)") union Pack2Wide {
    _Pragma("pack(pop)")
    double d;
    char c[8];
};
struct alignas(2) Pack2Holder {
    char c;
    alignas(2) _Pragma("pack(push, 2)") struct {
        _Pragma("pack(pop)")
        char c;
        int i;
    } inline_member;
};
template<typename T>
struct Pack2Template;
template<>
_Pragma("pack(push, 2)") struct Pack2Template<int> {
    _Pragma("pack(pop)")
    char c;
    int value;
};
_Pragma("pack(push, 1)") struct Pack1Double {
    _Pragma("pack(pop)")
    double d;
};
_Pragma("pack(push, 4)") struct Outer {
    _Pragma("pack(pop)")
    char c;
    _Pragma("pack(push, 4)") struct Inner {
        _Pragma("pack(pop)")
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
