int add(int a, int b) { return a + b; }
void log(const char *format, ...) {}
[[noreturn]] void fail() { __builtin_trap(); }
extern "C" int c_entry(int x) { return x; }
__attribute__((used)) static int helper(int x) { return x * 2; }
void no_params() {}
void unnamed_params(int, char) {}
int overload(int x) { return x; }
int overload(double x) { return static_cast<int>(x); }
void take_callback(int (*callback)(int), int (&values)[4], const char *const names[]) {}
const char *greeting() { return "hi"; }
int &first(int *values) { return values[0]; }

namespace math {
double scale(double value, double factor = 2.0) { return value * factor; }
namespace detail {
float clamp(float value, float low, float high) { return value < low ? low : value > high ? high : value; }
}  // namespace detail
}  // namespace math
