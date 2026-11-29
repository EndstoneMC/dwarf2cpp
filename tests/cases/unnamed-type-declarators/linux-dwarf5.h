static struct {
    int y;
} *pointer = 0;
static const struct {
    int z;
} *const_pointer = 0;
static struct {
    int w;
} array[2];
static struct {
    int v;
} *pointers[3];
static enum {
    Up,
    Down,
} *direction = 0;
typedef struct {
    int h;
} *Handle;
static Handle handle = 0;
struct Holder {
    struct {
        int a;
    } *member;
    union {
        int b; float c;
    } values[2];
};
Holder holder;
int sink();
static struct {
    int d;
} (*array_pointer)[2] = 0;
static struct {
    int s;
} *__restrict restricted = 0;
struct {
    int r;
} &&temporary;
struct structure;
static structure  *opaque = 0;
int use();
