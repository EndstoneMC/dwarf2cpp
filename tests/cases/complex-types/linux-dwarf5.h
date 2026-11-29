struct __attribute__((packed)) Complex {
    complex f;
    complex d;
    complex ld;
    complex h;
    complex c;
    complex s;
    complex i;
    complex ll;
    complex *pointer;
    const complex *pointer_to_const;
    complex array[2];
};
using complex_double = complex;
template<typename T>
struct Box;
template<>
struct Box<_Complex float> {
    complex value;
};
Complex complexes;
complex_double named;
Box<_Complex float> boxed;
complex conjugate(complex z, complex w);
