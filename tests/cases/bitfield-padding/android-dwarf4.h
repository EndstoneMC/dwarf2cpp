struct Gaps {
    char tag;
    int : 8; int a : 3;
    int : 5; int b : 4;
    int : 0; int c : 1;
};
struct Pointer {
    void *p;
    unsigned int : 4; unsigned int flag : 1;
};
struct Units {
    char a : 1;
    char : 8; char b : 1;
    short : 16; short c : 3;
};
struct Natural {
    char a : 7;
    char b : 2;
    int c : 30;
    int d : 3;
};
struct Virtual {
    virtual ~Virtual();
    int a : 3;
};
struct Derived : Gaps {
    int d : 3;
};
union Union {
    int a : 3;
    char b : 2;
};
Virtual::~Virtual();
Gaps gaps;
Pointer pointer;
Units units;
Natural natural;
Derived derived;
Union union_value;
