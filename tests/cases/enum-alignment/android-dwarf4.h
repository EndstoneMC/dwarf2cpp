enum __attribute__((aligned(8))) Small : unsigned char {
    A,
    B,
};
enum class __attribute__((aligned(4))) Scoped : short {
    X,
};
Small small;
Scoped scoped;
