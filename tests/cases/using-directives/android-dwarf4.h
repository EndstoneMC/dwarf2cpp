namespace outer {
inline namespace v1 {
struct Versioned {
    int v;
};
} // namespace v1
namespace deep {
namespace nested {
struct Leaf {
    int l;
};
} // namespace nested
} // namespace deep
int outer_value;
int outer_function(int x);
} // namespace outer
namespace alias = outer::deep;
using namespace outer;
using outer_value;
using outer_function;
using outer::deep::nested::Leaf;
namespace user {
using namespace outer::deep;
using outer::deep::nested::Leaf;
outer::deep::nested::Leaf leaf;
} // namespace user
outer::v1::Versioned versioned;
outer::deep::nested::Leaf leaf;
int read();
