int shared;
static int hidden;
thread_local int per_thread;
static thread_local int hidden_per_thread;
const int limit = 5;
const int static_limit;
static const volatile int static_device;
const double ratio = 0.5;
const int inline_limit = 8;
static int &hidden_alias;
namespace {
int unnamed;
thread_local int unnamed_per_thread;
} // namespace anonymous
namespace storage {
static long scoped;
thread_local long scoped_per_thread;
} // namespace storage
struct Counter {
    static int total;
    static thread_local int calls;
};
int use(int i);
