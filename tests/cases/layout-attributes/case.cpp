struct Empty {};

struct alignas(32) Aligned {
  int x;
};

struct AlignedMember {
  char c;
  alignas(16) int y;
};

struct __attribute__((packed)) Packed {
  char c;
  int i;
};

struct NoUniqueAddress {
  [[no_unique_address]] Empty empty;
  int value;
};

class Access {
  int private_field;

protected:
  int protected_field;

public:
  int public_field;
  friend struct Friend;
};

struct Friend {
  int f;
};

Aligned aligned;
AlignedMember aligned_member;
Packed packed;
NoUniqueAddress no_unique_address;
Access access;
Friend friend_value;
