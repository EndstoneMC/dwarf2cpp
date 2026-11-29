using float4 = float[4];
using float3 = float[3];
struct Vectors {
    char c;
    float plain[4];
    float4 named;
    const float (*pointer_to_const)[4];
    float (*pointer)[4];
    float array[2][4];
    float (*pointer_to_array)[2][4];
    int ints[2];
    double wide[4];
    float3 padded;
    float unnamed_padded[3];
};
Vectors vectors;
float4 scale(float4 v, float w[4]);
