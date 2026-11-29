template <__int128 N>
struct Big {
    int x;
};

Big<(__int128)1 << 100> big;

template <typename T>
struct Box {
    T value;
};

template <template <typename> class... Ts>
struct Pack {
    int x;
};

Pack<Box, Box> pack;

template <template <typename> class T>
int size_of = sizeof(T<int>);

int use()
{
    return size_of<Box>;
}

template <typename T>
Box<T> boxed{};

template <typename T>
Box<T>* boxed_ptr = nullptr;

Box<int>* use_boxed()
{
    return &boxed<int>;
}

Box<float>* use_boxed_float()
{
    return &boxed<float>;
}

Box<int>* use_boxed_ptr()
{
    return boxed_ptr<int>;
}

template <typename T>
constexpr T zero = T(0);

struct Limits {
    template <typename T>
    static constexpr T max_value = T(100);
};

int use_zero() { return zero<int> + (int)zero<double> + Limits::max_value<int> + (int)Limits::max_value<long>; }
