template<typename T>
struct Box {
    T value;
};
extern template struct Box<int>;
extern template struct Box<float>;
extern template struct Box<int *>;
template<typename T>
using Boxed = Box<int>; 
template<typename T>
using Boxed = Box<float>;
template<typename T>
using Array = char[4];
Boxed<int> boxed_int;
Boxed<float> boxed_float;
Array<char> chars;
struct Registry {
    template<typename T>
    using Entry = Box<int *>;
    Entry<int> first;
};
Registry registry;
