int add(int a, int b);
void log(const char *format, ...);
[[noreturn]] void fail();
extern "C" int c_entry(int x);
static int helper(int x);
void no_params();
void unnamed_params(int, char);
int overload(int x);
int overload(double x);
void take_callback(int (*callback)(int), int (&values)[4], const char *const *names);
const char *greeting();
int &first(int *values);
namespace math {
double scale(double value, double factor);
namespace detail {
float clamp(float value, float low, float high);
} // namespace detail
} // namespace math
