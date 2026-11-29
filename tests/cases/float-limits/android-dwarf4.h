struct Floats {
    static constexpr float max = 3.4028235e+38;
    static constexpr float lowest = -3.4028235e+38;
    static constexpr float min = 1.1754944e-38;
    static constexpr float denormal = 1e-45;
    static constexpr float infinity = __builtin_huge_valf();
    static constexpr float negative_infinity = -__builtin_huge_valf();
    static constexpr float nan = __builtin_nanf("");
    static constexpr float negative_nan = -__builtin_nanf("");
    static constexpr float payload_nan = __builtin_nanf("0x123");
    static constexpr float signaling_nan = __builtin_nansf("0x5");
    int value;
};
struct Doubles {
    static constexpr double max = 1.7976931348623157e+308;
    static constexpr double min = 2.2250738585072014e-308;
    static constexpr double denormal = 5e-324;
    static constexpr double infinity = __builtin_huge_val();
    static constexpr double negative_infinity = -__builtin_huge_val();
    static constexpr double nan = __builtin_nan("");
    static constexpr double payload_nan = __builtin_nan("0x123");
    static constexpr double signaling_nan = __builtin_nans("0x5");
    int value;
};
struct LongDoubles {
    static constexpr long double max = 1.18973149535723176508575932662800702E+4932L;
    static constexpr long double min = 3.3621031431120935062626778173217526E-4932L;
    static constexpr long double denormal = 6.47517511943802511092443895822764655E-4966L;
    static constexpr long double infinity = __builtin_huge_vall();
    static constexpr long double negative_infinity = -__builtin_huge_vall();
    static constexpr long double nan = __builtin_nanl("");
    static constexpr long double payload_nan = __builtin_nanl("0x123");
    static constexpr long double signaling_nan = __builtin_nansl("0x5");
    int value;
};
Floats floats;
Doubles doubles;
LongDoubles long_doubles;
