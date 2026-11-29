struct Defaulted {
  Defaulted(int value);
  Defaulted(const Defaulted &) = default;
  Defaulted(Defaulted &&) = default;
  ~Defaulted() = default;
  int value;
};

struct MoveOnly {
  MoveOnly(int value);
  MoveOnly(const MoveOnly &) = delete;
  MoveOnly(MoveOnly &&) = default;
  int value;
};

struct [[clang::trivial_abi]] Handle {
  Handle(int *value);
  Handle(Handle &&other);
  ~Handle();
  int *value;
};

template <typename T> struct Box {
  Box(T value);
  Box(const Box &) = default;
  template <typename U = T> Box(Box &other);
  T value;
};

struct Owner {
  Owner(int value);
  Owner(const Owner &other);
  int value;
};

struct Plain {
  Plain(int value);
  int value;
};

Defaulted::Defaulted(int value) : value(value) {}
MoveOnly::MoveOnly(int value) : value(value) {}
Handle::Handle(int *value) : value(value) {}
Handle::Handle(Handle &&other) : value(other.value) { other.value = nullptr; }
Handle::~Handle() { delete value; }
template <typename T> Box<T>::Box(T value) : value(value) {}
template <typename T> template <typename U> Box<T>::Box(Box &other) : value(other.value) {}
template struct Box<int>;
template Box<int>::Box(Box<int> &);
Owner::Owner(int value) : value(value) {}
Owner::Owner(const Owner &other) : value(other.value) {}
Plain::Plain(int value) : value(value) {}
