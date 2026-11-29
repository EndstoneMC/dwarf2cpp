template<typename T>
struct Box {
    T value;
};
extern template struct Box<int>;
extern template struct Box<float>;
extern template struct Box<int *>;
extern template struct Box<int *(*)(char)>;
extern template struct Box<long *(*)(short)>;
template<typename T>
using Boxed<int> = Box<int>; 
template<typename T>
using Boxed<float> = Box<float>;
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
    Entry<int> first;
};
Registry registry;
template<typename K, typename V>
using Callback<int, char> = Box<int *(*)(char)>; 
template<typename K, typename V>
using Callback<long, short> = Box<long *(*)(short)>;
Callback<int, char> callback_int;
Callback<long, short> callback_long;
Array<int, 2> ints;
namespace ns {
template<typename T>
using Ref<int> = const Box<int> &; 
template<typename T>
using Ref<char> = const Box<char> &;
} // namespace ns
void take(Ref<int> a, Ref<char> b);
