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

template <typename K, typename V>
using Callback = Box<K *(*)(V)>;

Callback<int, char> callback_int;
Callback<long, short> callback_long;

Array<int, 2> ints;

namespace ns {
template <typename T>
using Ref = const Box<T> &;
} // namespace ns

void take(ns::Ref<int> a, ns::Ref<char> b) {}
