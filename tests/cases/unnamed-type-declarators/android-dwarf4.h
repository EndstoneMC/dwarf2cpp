static (unnamed struct at case.cpp:1) *pointer = 0; struct {
    int y;
};
static const (unnamed struct at case.cpp:2) *const_pointer = 0; struct {
    int z;
};
static (unnamed struct at case.cpp:3) array[2]; struct {
    int w;
};
static (unnamed struct at case.cpp:4) *pointers[3]; struct {
    int v;
};
static (unnamed enum at case.cpp:5) *direction = 0; enum {
    Up,
    Down,
};
using Handle = (unnamed struct at case.cpp:6) *; struct {
    int h;
};
static Handle handle = 0;
struct Holder {
    Holder::(unnamed struct at case.cpp:10) *member; struct {
        int a;
    };
    Holder::(unnamed union at case.cpp:11) values[2]; union {
        int b; float c;
    };
};
Holder holder;
int use();
