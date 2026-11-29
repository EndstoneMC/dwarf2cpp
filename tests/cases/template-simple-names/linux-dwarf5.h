template<typename T>
struct Box; 
template<>
struct Box {
    int value; float value;
};
Box<int> ints;
Box<float> floats;
template<typename T, int N>
struct Array; 
template<>
struct Array {
    char items[4]; Box<int> items[2];
};
Array<char, 4> chars;
Array<Box<int>, 2> boxes;
template<typename T>
int size_of; 
template<>
int size_of;
int use();
