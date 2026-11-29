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
using namespace Inner;
namespace alias = Inner;
using ::Hidden;
template<typename T>
struct Box; 
template<>
struct Box<Hidden> {
    Hidden value;
};
struct Derived : Hidden {
    int extra;
};
template<typename T>
int pick(T t); 
template<>
int pick<Hidden>(Hidden t);
static Hidden global_hidden;
static Box<Hidden> boxed;
namespace outer {
static Deep make(int x);
} // namespace outer
int use(int k);
