template<typename T>
struct Box {
    T value;
};
extern template struct Box<int>;
extern template struct Box<float>;
extern template struct Box<int *>;
extern template struct Box<int *(*)(char)>;
extern template struct Box<long *(*)(short)>;
template<>
struct Box<char>;
template<typename T>
using Boxed = Box<T>;
template<typename T>
using Array<char> = char[4];
template<typename T, int N>
using Array<int, 2> = int[2];
Boxed<int> boxed_int;
Boxed<float> boxed_float;
Array<char> chars;
struct Registry {
    template<typename T>
    using Entry<int> = Box<int *>;
    Registry::Entry<int> first;
};
Registry registry;
template<typename K, typename V>
using Callback = Box<K *(*)(V)>;
Callback<int, char> callback_int;
Callback<long, short> callback_long;
Array<int, 2> ints;
namespace ns {
template<typename T>
using Ref = const Box<T> &;
} // namespace ns
void take(ns::Ref<int> a, ns::Ref<char> b);
