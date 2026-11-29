struct __attribute__((packed)) Misaligned {
  char c;
  int i;
};

struct __attribute__((packed)) Short {
  int i;
  char c;
};

struct __attribute__((packed, aligned(4))) PackedAligned {
  char c;
  short s;
  char d;
};

struct __attribute__((packed)) Bits {
  unsigned char a : 6;
  unsigned char b : 6;
  char tail;
};

#pragma pack(push, 1)
struct Pragma1 {
  char c;
  double d;
};
#pragma pack(pop)

#pragma pack(push, 2)
struct Pragma2 {
  char c;
  int i;
};
#pragma pack(pop)

struct Outer {
  char c;
  Misaligned m;
  int after;
};

struct __attribute__((packed)) Unaffected {
  char a[4];
  int i;
};

union __attribute__((packed)) PackedUnion {
  char c[5];
  int i;
};

struct Natural {
  char c;
  int i;
};

Misaligned misaligned;
Short short_value;
PackedAligned packed_aligned;
Bits bits;
Pragma1 pragma1;
Pragma2 pragma2;
Outer outer;
Unaffected unaffected;
PackedUnion packed_union;
Natural natural;
