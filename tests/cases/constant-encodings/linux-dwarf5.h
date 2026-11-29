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
    static constexpr f32 half = 0.5;
    static constexpr f64 third = 0.3333333333333333;
    static constexpr float tiny = 1e-10;
    static constexpr double huge = 1e+300;
    static constexpr double negative = -2.25;
    static const Mode mode = Mode::On;
    static const Flags both = Flags(3);
    static const Flags first = Flags::FlagA;
    static const char quote = '\'';
    static const char backslash = '\\';
    static const unsigned char high = 200;
    static const signed char minus = -5;
    static const char8_t utf8 = u8'a';
    static const char16_t utf16 = u'b';
    static const char32_t utf32 = U'c';
    static const wchar_t wide = 100;
    int value;
};
Limits limits;
