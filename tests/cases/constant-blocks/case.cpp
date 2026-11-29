enum class Wide : __int128 { Small = 1, Big = static_cast<__int128>(1) << 100, Negative = -3 };

struct Blocks {
  static constexpr long double ratio = 1.5L;
  static constexpr long double tenth = 0.1L;
  static constexpr __int128 big = (static_cast<__int128>(1) << 100) + 5;
  static constexpr __int128 negative = -7;
  static constexpr unsigned __int128 ubig = static_cast<unsigned __int128>(1) << 127;
  static constexpr Wide wide = Wide::Big;
  int value;
};

Blocks blocks;
Wide wide;
