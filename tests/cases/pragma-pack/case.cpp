#pragma pack(push, 2)
struct Pack2 {
  char c;
  int i;
  char d;
  double x;
};

struct Pack2Bits {
  char c;
  int a : 20;
  int b : 20;
  int i;
};

union Pack2Union {
  char c[5];
  int i;
};

typedef struct {
  char c;
  int i;
} Pack2Typedef;

union Pack2Wide {
  double d;
  char c[8];
};

struct Pack2Holder {
  char c;
  struct {
    char c;
    int i;
  } inline_member;
};

template <class T>
struct Pack2Template {
  char c;
  T value;
};
#pragma pack(pop)

#pragma pack(push, 1)
struct Pack1Double {
  double d;
};
#pragma pack(pop)

#pragma pack(push, 4)
struct Outer {
  char c;
  struct Inner {
    char c;
    double d;
  } inner;
  double d;
};
#pragma pack(pop)

#pragma pack(push, 8)
struct Pack8 {
  char c;
  double d;
};
#pragma pack(pop)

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
