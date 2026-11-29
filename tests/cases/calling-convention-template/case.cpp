template <typename T> struct Box {
  Box(T value);
  Box(const Box &) = default;
  ~Box() = default;
  T value;
};

template <typename T> Box<T>::Box(T value) : value(value) {}
template struct Box<int>;
template struct Box<long>;
