int sink(int);
int add(int a, int b);
int multiply(int a, int b);
int square(int x);
static int subtract(int a, int b);
struct Counter {
    int get() const;
    void reset();
    void step();
    void bump();
    int value;
};
void Counter::reset();
void Counter::bump();
int use(Counter &counter, int x);
