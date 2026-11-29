namespace std {
inline namespace __1 {
template<typename T>
struct allocator {
    int x;
};
extern template struct allocator<int>;
extern template struct allocator<vector<int> >;
extern template struct allocator<float>;
template<>
struct allocator<char>;
template<>
struct char_traits<char>;
template<typename C, typename Traits = char_traits<char>, typename Alloc = allocator<char>>
struct basic_string;
template<>
struct basic_string<char, char_traits<char>, allocator<char> > {
    char *data;
};
template<typename T, typename Alloc = allocator<T>>
struct vector {
    T *begin;
    Alloc alloc;
};
extern template struct vector<int, allocator<int> >;
extern template struct vector<vector<int>, allocator<vector<int> > >;
extern template struct vector<float, allocator<float> >;
template<>
struct vector<Explicit, allocator<Explicit> >;
struct error_code {
    int value;
};
} // namespace __1
} // namespace std
namespace gsl {
template<typename T, unsigned long Extent = 18446744073709551615UL>
struct span {
    T *data;
};
extern template struct span<int, 18446744073709551615UL>;
extern template struct span<int, 4UL>;
} // namespace gsl
namespace glm {
enum qualifier {
    packed_highp,
    defaultp = 0,
};
template<int L, typename T, qualifier Q = packed_highp>
struct vec {
    T v[L];
};
extern template struct vec<2, int, packed_highp>;
extern template struct vec<3, float, packed_highp>;
struct Bounds {
    vec3 min;
    vec3 max;
};
} // namespace glm
namespace Bedrock {
template<typename T, typename E = std::error_code>
struct Result;
template<>
struct Result<int, std::error_code> {
    int value;
    std::error_code error;
};
struct Loader {
    Result<int> last;
};
} // namespace Bedrock
namespace lib {
template<typename T, int Capacity = 8>
struct Buffer {
    T items[Capacity];
};
extern template struct Buffer<char, 8>;
extern template struct Buffer<int, 8>;
extern template struct Buffer<int, 4>;
template<typename T>
struct Outer;
template<>
struct Outer<int> {
    template<typename U, typename V = float>
    struct Inner;
    template<>
    struct Inner<float, float> {
        float u;
        float v;
    };
};
struct Owner {
    Buffer<int> small;
    Buffer<int, 4> tiny;
};
} // namespace lib
struct Holder {
    std::vector<int> ints;
    std::vector<std::vector<int>> nested;
    std::vector<float> written_out;
    std::string name;
    gsl::span<int> dynamic;
    gsl::span<int, 4UL> fixed;
    glm::ivec2 cell;
    Bedrock::Result<int> result;
    lib::Buffer<char> buffer;
    lib::Outer<int>::Inner<float> inner;
    std::vector<Explicit, std::allocator<Explicit> > *declared_only;
};
Holder holder;
glm::Bounds bounds;
Bedrock::Loader loader;
lib::Owner owner;
