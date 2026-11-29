template<typename T>
struct Box {
    T value;
};
extern template struct Box<int>;
extern template struct Box<float>;
extern template struct Box<int *>;
template<typename T>
using Boxed = Box<T>;
template<typename T>
using Array<char> = char[4];
Boxed<int> boxed_int;
Boxed<float> boxed_float;
Array<char> chars;
struct Registry {
    template<typename T>
    using Entry<int> = Box<int *>;
    Registry::Entry<int> first;
};
Registry registry;
