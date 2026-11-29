struct Register {
    int read();
    int read_const() const;
    void write(int value);
    void write_lvalue(int value) &;
    int peek() const;
    void poke(int value);
    int raw;
};
