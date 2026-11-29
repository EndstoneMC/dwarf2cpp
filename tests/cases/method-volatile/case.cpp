struct Register {
  int read() volatile;
  int read_const() const volatile;
  void write(int value) volatile;
  void write_lvalue(int value) volatile &;
  int peek() const;
  void poke(int value);
  int raw;
};

int Register::read() volatile { return raw; }
int Register::read_const() const volatile { return raw; }
void Register::write(int value) volatile { raw = value; }
void Register::write_lvalue(int value) volatile & { raw = value; }
int Register::peek() const { return raw; }
void Register::poke(int value) { raw = value; }
