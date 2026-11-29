struct Floats {
  static constexpr float max = 3.40282347e+38f;
  static constexpr float lowest = -3.40282347e+38f;
  static constexpr float min = 1.17549435e-38f;
  static constexpr float denormal = 1.40129846e-45f;
  static constexpr float infinity = __builtin_inff();
  static constexpr float negative_infinity = -__builtin_inff();
  static constexpr float nan = __builtin_nanf("");
  static constexpr float negative_nan = -__builtin_nanf("");
  static constexpr float payload_nan = __builtin_nanf("0x123");
  static constexpr float signaling_nan = __builtin_nansf("0x5");
  int value;
};

struct Doubles {
  static constexpr double max = 1.7976931348623157e+308;
  static constexpr double min = 2.2250738585072014e-308;
  static constexpr double denormal = 4.9406564584124654e-324;
  static constexpr double infinity = __builtin_inf();
  static constexpr double negative_infinity = -__builtin_inf();
  static constexpr double nan = __builtin_nan("");
  static constexpr double payload_nan = __builtin_nan("0x123");
  static constexpr double signaling_nan = __builtin_nans("0x5");
  int value;
};

struct LongDoubles {
  static constexpr long double max = __LDBL_MAX__;
  static constexpr long double min = __LDBL_MIN__;
  static constexpr long double denormal = __LDBL_DENORM_MIN__;
  static constexpr long double infinity = __builtin_infl();
  static constexpr long double negative_infinity = -__builtin_infl();
  static constexpr long double nan = __builtin_nanl("");
  static constexpr long double payload_nan = __builtin_nanl("0x123");
  static constexpr long double signaling_nan = __builtin_nansl("0x5");
  int value;
};

Floats floats;
Doubles doubles;
LongDoubles long_doubles;
