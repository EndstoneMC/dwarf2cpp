template <typename T>
struct Box {
    T value;
};

template <typename T>
using Boxed = Box<T>;

template <typename T, int N = 4>
using Array = T[N];

Boxed<int> boxed_int;
Boxed<float> boxed_float;
Array<char> chars;

struct Registry {
    template <typename T>
    using Entry = Box<T*>;

    Entry<int> first;
};

Registry registry;
