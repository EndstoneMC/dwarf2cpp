struct Register {
    int read() volatile;
    int read_const() const volatile;
    void write(int value) volatile;
    void write_lvalue(int value) volatile &;
    int peek() const;
    void poke(int value);
    int raw;
};
