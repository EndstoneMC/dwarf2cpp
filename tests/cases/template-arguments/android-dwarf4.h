template<__int128 N>
struct Big; 
template<>
struct Big<(__int128)1267650600228229401496703205376> {
    int x;
};
Big<(__int128)1267650600228229401496703205376> big;
template<template<typename...> class... Ts>
struct Pack; 
template<>
struct Pack<Box, Box> {
    int x;
};
Pack<Box, Box> pack;
template<template<typename> class T>
int size_of; 
template<>
int size_of;
int use();
