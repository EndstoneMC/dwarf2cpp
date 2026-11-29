enum __attribute__((aligned(8))) Small : unsigned char {
    A = 0,
    B = 1,
};
enum class __attribute__((aligned(4))) Scoped : short {
    X = 0,
};
Small small;
Scoped scoped;
