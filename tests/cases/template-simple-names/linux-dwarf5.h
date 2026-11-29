template<typename T>
struct Box {
    T value;
};
Box<int> ints;
Box<float> floats;
template<typename T, int N>
struct Array {
    T items[N];
};
Array<char, 4> chars;
Array<Box<int>, 2> boxes;
template<typename T>
int size_of; 
template<>
int size_of<Box<int> >; 
template<>
int size_of<char>;
int use();
