int shared;
static int hidden;
int per_thread;
static int hidden_per_thread;
const int limit = 5;
const int static_limit;
static const volatile int static_device;
const double ratio = 0.5;
const int inline_limit = 8;
static int &hidden_alias;
namespace {
int unnamed;
int unnamed_per_thread;
} // namespace anonymous
namespace storage {
static long scoped;
long scoped_per_thread;
} // namespace storage
struct Counter {
    static int total;
    static int calls;
};
int use(int i);
