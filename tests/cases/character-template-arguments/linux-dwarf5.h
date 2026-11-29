template<wchar_t A, char8_t B, char16_t C, char32_t D>
struct Letters; 
template<>
struct Letters<, , , > {
    int x;
};
Letters<, , , > plain;
Letters<, , , > escaped;
Letters<, , , > numeric;
Letters<, , , > wide;
Letters<, , , > negative;
template<char16_t C>
int code; 
template<>
int code<>;
int use();
