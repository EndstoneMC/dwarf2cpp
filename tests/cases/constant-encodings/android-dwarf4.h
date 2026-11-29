using f32 = float;
using f64 = double;
enum class Mode {
    Off,
    On,
};
enum Flags {
    FlagA = 1,
    FlagB,
};
struct Limits {
    static constexpr f32 half = 1056964608;
    static constexpr f64 third = 4599676419421066581;
    static constexpr float tiny = 0.0;
    static constexpr double huge = 1000000000000000052504760255204420248704468581108159154915854115511802457988908195786371375080447864043704443832883878176942523235360430575644792184786706982848387200926575803737830233794788090059368953234970799945081119038967640880074652742780142494579258788820056842838115669472196386865459400540160.0;
    static constexpr double negative = -2.25;
    static const Mode mode = 1;
    static const Flags both = 3;
    static const Flags first = 1;
    static const char quote = ''';
    static const char backslash = '\';
    static const unsigned char high = 200;
    static const signed char minus = -5;
    static const char8_t utf8 = 97;
    static const char16_t utf16 = 98;
    static const char32_t utf32 = 99;
    static const wchar_t wide = 100;
    int value;
};
Limits limits;
