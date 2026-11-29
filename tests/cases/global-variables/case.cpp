int counter = 1;
const int limit = 10;
constexpr int answer = 42;
constexpr double pi = 3.14159;
static int hidden = 3;
extern int declared_elsewhere;
inline int inline_var = 7;
int array[3] = {1, 2, 3};
const char *name = "x";
const char *const fixed_name = "y";
double ratio = 0.5;
extern "C" int c_var = 5;
int *pointer = &counter;

namespace config {
int level = 2;
extern const int max_level = 9;
}  // namespace config

int use(int i) {
  return declared_elsewhere + hidden++ + limit + answer + inline_var + fixed_name[i] + static_cast<int>(pi * i);
}
