int shared = 1;
__attribute__((used)) static int hidden = 2;
thread_local int per_thread = 3;
__attribute__((used)) static thread_local int hidden_per_thread = 4;
const int limit = 5;
__attribute__((used)) static const int static_limit = 6;
__attribute__((used)) static const volatile int static_device = 7;
constexpr double ratio = 0.5;
inline constexpr int inline_limit = 8;
__attribute__((used)) static int &hidden_alias = hidden;

namespace {
__attribute__((used)) int unnamed = 9;
__attribute__((used)) thread_local int unnamed_per_thread = 10;
}  // namespace

namespace storage {
__attribute__((used)) static long scoped = 11;
thread_local long scoped_per_thread = 12;
}  // namespace storage

struct Counter {
  static int total;
  static thread_local int calls;
};
int Counter::total = 13;
thread_local int Counter::calls = 14;

int use(int i) { return limit + static_limit + inline_limit + static_cast<int>(ratio * i) + per_thread + hidden_alias; }
