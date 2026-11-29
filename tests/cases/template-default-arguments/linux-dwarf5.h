namespace std {
inline namespace __1 {
template<typename T>
struct allocator; 
template<>
struct allocator<int> {
    int x;
}; 
template<>
struct allocator<std::vector<int> > {
    int x;
}; 
template<>
struct allocator<float> {
    int x;
};
template<typename C, typename Traits = std::char_traits<char>, typename Alloc = std::allocator<char>>
struct basic_string; 
template<>
struct basic_string<char, std::char_traits<char>, std::allocator<char> > {
    char * data;
};
template<typename T, typename Alloc = std::allocator<int>>
struct vector; 
template<>
struct vector<int, std::allocator<int> > {
    int * begin;
    std::allocator<int> alloc;
}; 
template<>
struct vector<std::vector<int>, std::allocator<std::vector<int> > > {
    std::vector<int> * begin;
    std::allocator<std::vector<int> > alloc;
}; 
template<>
struct vector<float, std::allocator<float> > {
    float * begin;
    std::allocator<float> alloc;
};
struct error_code {
    int value;
};
} // namespace __1
} // namespace std
namespace gsl {
template<typename T, unsigned long Extent = 18446744073709551615>
struct span; 
template<>
struct span<int, 18446744073709551615UL> {
    int * data;
}; 
template<>
struct span<int, 4UL> {
    int * data;
};
} // namespace gsl
namespace glm {
enum qualifier {
    packed_highp = 0,
    defaultp = 0,
};
template<int L, typename T, glm::qualifier Q = 0>
struct vec; 
template<>
struct vec<2, int, (glm::qualifier)0> {
    int v[2];
}; 
template<>
struct vec<3, float, (glm::qualifier)0> {
    float v[3];
};
struct Bounds {
    glm::vec3 min;
    glm::vec3 max;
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
    Bedrock::Result<int> last;
};
} // namespace Bedrock
namespace lib {
template<typename T, int Capacity = 8>
struct Buffer; 
template<>
struct Buffer<char, 8> {
    char items[8];
}; 
template<>
struct Buffer<int, 8> {
    int items[8];
}; 
template<>
struct Buffer<int, 4> {
    int items[4];
};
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
    lib::Buffer<int> small;
    lib::Buffer<int, 4> tiny;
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
    std::vector<Explicit, std::allocator<Explicit> > * declared_only;
};
Holder holder;
glm::Bounds bounds;
Bedrock::Loader loader;
lib::Owner owner;
