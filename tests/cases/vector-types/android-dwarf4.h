using float4 = __attribute__((__vector_size__(4 * sizeof(float)))) float;
using float3 = __attribute__((__vector_size__(3 * sizeof(float)))) float;
struct Vectors {
    char c;
    __attribute__((__vector_size__(4 * sizeof(float)))) float plain;
    float4 named;
    const __attribute__((__vector_size__(4 * sizeof(float)))) float *pointer_to_const;
    __attribute__((__vector_size__(4 * sizeof(float)))) float *pointer;
    __attribute__((__vector_size__(4 * sizeof(float)))) float array[2];
    __attribute__((__vector_size__(4 * sizeof(float)))) float (*pointer_to_array)[2];
    __attribute__((__vector_size__(2 * sizeof(int)))) int ints;
    __attribute__((__vector_size__(4 * sizeof(double)))) double wide;
    float3 padded;
    __attribute__((__vector_size__(3 * sizeof(float)))) float unnamed_padded;
};
Vectors vectors;
float4 scale(float4 v, __attribute__((__vector_size__(4 * sizeof(float)))) float w);
