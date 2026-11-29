int sink(int);
extern "C" int c_declared(int);
extern "C" int c_defined(int x);
extern "C" [[noreturn]] void c_abort();
extern "C" int c_in_namespace(int x);
namespace api {
int external(int x);
} // namespace api
static int internal_helper(int x);
static int inlined_helper(int x);
static int c_block_static(int x);
namespace {
int unnamed_helper(int x);
struct Hidden {
    int v;
};
} // namespace anonymous
template<typename T>
int pick(T t); 
template<>
int pick<(anonymous namespace)::Hidden>((anonymous namespace)::Hidden t); 
template<>
int pick<int>(int t);
int main();
