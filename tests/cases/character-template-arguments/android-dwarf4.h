template<wchar_t A, char8_t B, char16_t C, char32_t D>
struct Letters {
    int x;
};
extern template struct Letters<L'w', u8'x', u'y', U'z'>;
extern template struct Letters<L'\n', u8'\'', u'\\', U'\t'>;
extern template struct Letters<L'\x7f', u8'\xff', u'\xe9', U'\U0001f600'>;
extern template struct Letters<L'\u20ac', u8'\x00', u'\uffff', U'\U0010ffff'>;
extern template struct Letters<L'\Uffffffff', u8'"', u'\a', U'\x80'>;
Letters<L'w', u8'x', u'y', U'z'> plain;
Letters<L'\n', u8'\'', u'\\', U'\t'> escaped;
Letters<L'\x7f', u8'\xff', u'\xe9', U'\U0001f600'> numeric;
Letters<L'\u20ac', u8'\x00', u'\uffff', U'\U0010ffff'> wide;
Letters<L'\Uffffffff', u8'"', u'\a', U'\x80'> negative;
template<char16_t C>
int code; 
template<>
int code<u'a'>; 
template<>
int code<u'\u4e2d'>;
int use();
