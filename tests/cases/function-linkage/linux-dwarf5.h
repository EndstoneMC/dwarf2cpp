int sink(int);
int c_declared(int);
int c_defined(int x);
[[noreturn]] void c_abort();
int c_in_namespace(int x);
namespace api {
int external(int x);
} // namespace api
int internal_helper(int x);
int inlined_helper(int x);
int c_block_static(int x);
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
