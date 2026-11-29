typedef float float4 __attribute__((vector_size(16)));
typedef float float3 __attribute__((ext_vector_type(3)));

struct Vectors {
    char c;
    float __attribute__((vector_size(16))) plain;
    float4 named;
    const float __attribute__((vector_size(16))) *pointer_to_const;
    float __attribute__((vector_size(16))) *pointer;
    float __attribute__((vector_size(16))) array[2];
    float __attribute__((vector_size(16))) (*pointer_to_array)[2];
    int __attribute__((vector_size(8))) ints;
    double __attribute__((vector_size(32))) wide;
    float3 padded;
    float __attribute__((ext_vector_type(3))) unnamed_padded;
};

Vectors vectors;

float4 scale(float4 v, float __attribute__((vector_size(16))) w) { return v * w; }
