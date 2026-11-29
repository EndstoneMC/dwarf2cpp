namespace std {
inline namespace __1 {
template <class T>
struct allocator {
    int x;
};

template <class C>
struct char_traits {
    int x;
};

template <class C, class Traits = char_traits<C>, class Alloc = allocator<C>>
struct basic_string {
    C *data;
};

template <class T, class Alloc = allocator<T>>
struct vector {
    T *begin;
    Alloc alloc;
};

struct error_code {
    int value;
};
}  // namespace __1
}  // namespace std

namespace gsl {
template <class T, unsigned long Extent = 18446744073709551615UL>
struct span {
    T *data;
};
}  // namespace gsl

namespace glm {
enum qualifier { packed_highp, defaultp = packed_highp };

template <int L, class T, qualifier Q = defaultp>
struct vec {
    T v[L];
};

struct Bounds {
    vec<3, float> min;
    vec<3, float> max;
};
}  // namespace glm

namespace Bedrock {
template <class T, class E = std::error_code>
struct Result {
    T value;
    E error;
};

struct Loader {
    Result<int> last;
};
}  // namespace Bedrock

namespace lib {
template <class T, int Capacity = 8>
struct Buffer {
    T items[Capacity];
};

template <class T>
struct Outer {
    template <class U, class V = U>
    struct Inner {
        U u;
        V v;
    };
};

struct Owner {
    Buffer<int> small;
    Buffer<int, 4> tiny;
};
}  // namespace lib

struct Explicit;

struct Holder {
    std::vector<int> ints;
    std::vector<std::vector<int>> nested;
    std::vector<float, std::allocator<float>> written_out;
    std::basic_string<char> name;
    gsl::span<int> dynamic;
    gsl::span<int, 4> fixed;
    glm::vec<2, int> cell;
    Bedrock::Result<int> result;
    lib::Buffer<char> buffer;
    lib::Outer<int>::Inner<float> inner;
    std::vector<Explicit> *declared_only;
};

Holder holder;
glm::Bounds bounds;
Bedrock::Loader loader;
lib::Owner owner;
