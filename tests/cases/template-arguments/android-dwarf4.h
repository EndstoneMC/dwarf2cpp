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
int size_of;
int use();
template<typename T>
Box boxed; 
template<>
Box<int> boxed;
Box<int> * use_boxed();
