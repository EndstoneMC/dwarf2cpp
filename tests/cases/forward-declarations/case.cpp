struct OnlyPointer;
OnlyPointer *only_pointer;

enum class Opaque : int;
Opaque *opaque_pointer;

struct Dynamic {
  Dynamic();
  virtual ~Dynamic();
  virtual int get();
};

namespace outer {
struct Inner;
Inner *inner_pointer;
}  // namespace outer

struct Holder {
  struct Nested;
  Nested *nested;
};
Holder holder;

int use() {
  Dynamic dynamic;
  return dynamic.get();
}
