enum class Wide : __int128 {
    Small = 1,
    Big = 1267650600228229401496703205376,
    Negative = -3,
};
struct Blocks {
    static constexpr long double ratio = 1.5L;
    static constexpr long double tenth = 0.100000000000000000000000000000000005L;
    static const __int128 big = 1267650600228229401496703205381;
    static const __int128 negative = -7;
    static const unsigned __int128 ubig = 170141183460469231731687303715884105728;
    static const Wide wide = Wide::Big;
    int value;
};
Blocks blocks;
Wide wide;
