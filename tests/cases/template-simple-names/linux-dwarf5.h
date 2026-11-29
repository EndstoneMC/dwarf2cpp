template<typename T>
struct Box; 
template<>
struct Box<int> {
    int value;
}; 
template<>
struct Box<float> {
    float value;
};
Box<int> ints;
Box<float> floats;
template<typename T, int N>
struct Array; 
template<>
struct Array<char, 4> {
    char items[4];
}; 
template<>
struct Array<Box<int>, 2> {
    Box<int> items[2];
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
