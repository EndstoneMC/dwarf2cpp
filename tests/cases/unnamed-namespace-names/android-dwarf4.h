int sink(int);
namespace {
struct Hidden {
    int v;
};
namespace Inner {
int inner(int x);
} // namespace Inner
int helper(Hidden h);
} // namespace anonymous
namespace outer {
namespace {
struct Deep {
    int w;
};
} // namespace anonymous
} // namespace outer
using namespace (anonymous namespace)::Inner;
namespace alias = (anonymous namespace)::Inner;
using (anonymous namespace)::Hidden;
template<typename T>
struct Box; 
template<>
struct Box<(anonymous namespace)::Hidden> {
    (anonymous namespace)::Hidden value;
};
struct Derived : (anonymous namespace)::Hidden {
    int extra;
};
template<typename T>
int pick(T t); 
template<>
int pick<(anonymous namespace)::Hidden>((anonymous namespace)::Hidden t);
static (anonymous namespace)::Hidden global_hidden;
static Box<(anonymous namespace)::Hidden> boxed;
namespace outer {
static (anonymous namespace)::Deep make(int x);
} // namespace outer
int use(int k);
