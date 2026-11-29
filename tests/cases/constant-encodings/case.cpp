using f32 = float;
typedef double f64;

enum class Mode { Off, On };
enum Flags : unsigned { FlagA = 1, FlagB = 2 };

struct Limits {
  static constexpr f32 half = 0.5f;
  static constexpr f64 third = 1.0 / 3.0;
  static constexpr float tiny = 1e-10f;
  static constexpr double huge = 1e300;
  static constexpr double negative = -2.25;
  static constexpr Mode mode = Mode::On;
  static constexpr Flags both = static_cast<Flags>(FlagA | FlagB);
  static constexpr Flags first = FlagA;
  static constexpr char quote = '\'';
  static constexpr char backslash = '\\';
  static constexpr unsigned char high = 200;
  static constexpr signed char minus = -5;
  static constexpr char8_t utf8 = u8'a';
  static constexpr char16_t utf16 = u'b';
  static constexpr char32_t utf32 = U'c';
  static constexpr wchar_t wide = L'd';
  int value;
};

Limits limits;
