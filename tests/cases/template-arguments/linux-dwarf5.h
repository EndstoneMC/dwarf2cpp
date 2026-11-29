template<__int128 N>
struct Big; 
template<>
struct Big<(__int128)1267650600228229401496703205376> {
    int x;
};
Big<(__int128)1267650600228229401496703205376> big;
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
template<template<typename...> class... Ts>
struct Pack; 
template<>
struct Pack<Box, Box> {
    int x;
};
Pack<Box, Box> pack;
template<template<typename...> class T>
int size_of; 
template<>
int size_of<Box>;
int use();
template<typename T>
Box<int> boxed; 
template<>
Box<int> boxed<int>; 
template<>
Box<float> boxed<float>;
template<typename T>
Box<int> * boxed_ptr; 
template<>
Box<int> * boxed_ptr<int>;
Box<int> * use_boxed();
Box<float> * use_boxed_float();
Box<int> * use_boxed_ptr();
