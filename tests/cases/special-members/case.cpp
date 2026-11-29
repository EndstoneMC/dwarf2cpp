struct Movable {
  Movable();
  explicit Movable(int value);
  Movable(const Movable &) = delete;
  Movable(Movable &&other) noexcept;
  Movable &operator=(const Movable &) = delete;
  Movable &operator=(Movable &&other) noexcept;
  ~Movable();
  int value;
};

struct Defaulted {
  Defaulted() = default;
  Defaulted(const Defaulted &) = default;
  Defaulted &operator=(const Defaulted &) = default;
  ~Defaulted() = default;
  int x;
};

struct Converting {
  Converting(int value);
  Converting(const char *text, int length = 0);
  int value;
};

Movable::Movable() : value(0) {}
Movable::Movable(int value) : value(value) {}
Movable::Movable(Movable &&other) noexcept : value(other.value) {}
Movable &Movable::operator=(Movable &&other) noexcept {
  value = other.value;
  return *this;
}
Movable::~Movable() {}

Converting::Converting(int value) : value(value) {}
Converting::Converting(const char *text, int length) : value(length) {}

Defaulted defaulted;
