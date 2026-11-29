enum Mode : unsigned char {
    Off,
    On,
    Auto,
};
struct Flags {
    unsigned int a : 1;
    unsigned int b : 3;
    int : 4; int c : 5;
    int : 0; int d : 2;
    bool e : 1;
    Mode mode : 2;
    unsigned long long wide : 40;
    char after;
};
struct Packed {
    unsigned char low : 4; unsigned char high : 4;
    short value;
};
Flags flags;
Packed packed;
