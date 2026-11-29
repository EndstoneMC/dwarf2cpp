struct Register {
    int read() volatile;
    int read_const() const volatile;
    void write(int value) volatile;
    void write_lvalue(int value) volatile &;
    int peek() const;
    void poke(int value);
    int raw;
};
int Register::read() volatile;
int Register::read_const() const volatile;
void Register::write(int value) volatile;
void Register::write_lvalue(int value) volatile &;
int Register::peek() const;
void Register::poke(int value);
