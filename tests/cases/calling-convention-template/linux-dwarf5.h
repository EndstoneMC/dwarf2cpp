template<typename T>
struct Box {
    Box(const Box &) = default;
    ~Box() = default;
    T value;
    Box(T value);
};
template struct Box<int>;
template struct Box<long>;
