class SameLine {
public:
    int a;

private:
    int b;

protected:
    int c;

public:
    void f();

private:
    void g();
};
struct Mixed {
    int x;

private:
    int y;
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
