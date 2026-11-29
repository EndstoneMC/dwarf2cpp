namespace outer {
inline namespace v1 {
struct Versioned {
  int v;
};
}  // namespace v1

namespace deep::nested {
struct Leaf {
  int l;
};
}  // namespace deep::nested

int outer_value = 1;
int outer_function(int x) { return x; }
}  // namespace outer

namespace alias = outer::deep;
using namespace outer;
using outer::outer_value;
using outer::outer_function;
using outer::deep::nested::Leaf;

namespace user {
using namespace alias;
using alias::nested::Leaf;
Leaf leaf;
}  // namespace user

Versioned versioned;
Leaf leaf;
int read() { return outer_value + outer_function(2); }
