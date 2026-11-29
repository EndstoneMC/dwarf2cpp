template<typename T>
struct Box {
    T value;
};
extern template struct Box<int>;
extern template struct Box<float>;
Box<int> ints;
Box<float> floats;
template<typename T, int N>
struct Array {
    T items[N];
};
extern template struct Array<char, 4>;
extern template struct Array<Box<int>, 2>;
Array<char, 4> chars;
Array<Box<int>, 2> boxes;
template<typename T>
int size_of; 
template<>
int size_of<Box<int> >; 
template<>
int size_of<char>;
int use();
