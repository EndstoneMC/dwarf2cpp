struct Complex {
    _Complex float f;
    _Complex double d;
    _Complex long double ld;
    _Complex _Float16 h;
    _Complex char c;
    _Complex short s;
    _Complex int i;
    _Complex long long ll;
    _Complex float *pointer;
    const _Complex double *pointer_to_const;
    _Complex float array[2];
};

typedef _Complex double complex_double;

template <typename T>
struct Box {
    T value;
};

Complex complexes;
complex_double named;
Box<_Complex float> boxed;

_Complex double conjugate(_Complex double z, _Complex float w) { return ~z * w; }
