class SameLine {
public:
    int a; int b; int c;
    void f(); void g();
};
struct Mixed {
    int x; int y;
};
class NestedEnum {
public:
    enum {
        Off,
        On,
    } state;
    struct {
        int v;
    } anon;
};
class TypedefEnum {

public:
    typedef enum {
        Low,
        High,
    } Level;
    TypedefEnum::Level level;
};
SameLine same_line;
Mixed mixed;
NestedEnum nested_enum;
TypedefEnum typedef_enum;
