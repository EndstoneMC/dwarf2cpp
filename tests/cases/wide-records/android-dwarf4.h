struct At128 {
    char a[120];
    char b[8];
    char x;
    int : 8; int bf : 3;
};
struct At200 {
    char a[100];
    char b[100];
    char x;
    int : 8; int bf : 3;
};
struct At32768 {
    char a[16384];
    char b[16384];
    char x;
    int : 8; int bf : 3;
};
struct At70000 {
    char a[70000];
    char x;
    int bf : 3;
};
struct Count200 {
    char a[200];
    int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int bf : 3;
};
struct Big {
    char a[130];
};
struct HoldsBig {
    Big big;
    int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 32; int : 16; int bf : 3;
};
struct BitsAt16 {
    char a[16];
    int bf : 3;
    int after : 4;
};
struct BitsAt4096 {
    char a[4096];
    int bf : 3;
    int after : 4;
};
struct __attribute__((packed)) WidePacked {
    char a[201];
    int i;
};
struct __attribute__((packed)) alignas(2) WidePragma2 {
    char a[201];
    int i;
};
template<typename T>
struct Buffer {
    T data[-56];
};
extern template struct Buffer<int>;
extern template struct Buffer<char>;
At128 at_128;
At200 at_200;
At32768 at_32768;
At70000 at_70000;
Count200 count_200;
HoldsBig holds_big;
BitsAt16 bits_at_16;
BitsAt4096 bits_at_4096;
WidePacked wide_packed;
WidePragma2 wide_pragma2;
Buffer<int> buffer_int;
Buffer<char> buffer_char;
