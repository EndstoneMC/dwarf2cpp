struct Offsets {
    char before_127[127];
    char at_127;
    char at_128;
    char before_255[126];
    char at_255;
    char before_32768[32512];
    char at_32768;
    char before_4294967295[4294934526];
    char at_4294967295;
};

struct Size127 {
    char data[127];
};

struct Size128 {
    char data[128];
};

struct Size255 {
    char data[255];
};

struct Size32768 {
    char data[32768];
};

struct Size4294967295 {
    char data[4294967295];
};

enum Sign { Negative = -1 };

struct Incomplete;

Offsets *offsets;
Size127 *size_127;
Size128 *size_128;
Size255 *size_255;
Size32768 *size_32768;
Size4294967295 *size_4294967295;
Sign sign;
Incomplete *incomplete;

unsigned long sizes() {
    return sizeof(Offsets) + sizeof(Size127) + sizeof(Size128) + sizeof(Size255) + sizeof(Size32768) +
           sizeof(Size4294967295);
}
