int sink(int);
int add(int a, int b);
int multiply(int a, int b);
int square(int x);
int subtract(int a, int b);
struct Counter {
    int get() const;
    void reset();
    void step();
    void bump();
    int value;
};
int use(Counter & counter, int x);
