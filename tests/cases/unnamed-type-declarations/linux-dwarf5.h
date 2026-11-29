static struct {
    int x;
} unnamed_struct;
static union {
    int i; float f;
} unnamed_union;
static enum {
    Red,
    Green,
} unnamed_enum = Red;
static struct {
    int y;
} *pointer_to_unnamed = 0;
static struct {
    int z;
} array_of_unnamed[2];
template<typename T>
struct Box;
template<>
struct Box<(unnamed struct at case.cpp:1:1)> {
    struct {
        int x;
    } value;
};
static Box<(unnamed struct at case.cpp:1:1)> boxed;
static int take((unnamed enum at case.cpp:3) e, (unnamed struct at case.cpp:4) *p, const (unnamed struct at case.cpp:1:1) &s);
int use();
