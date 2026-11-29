int hfree(int headerName);
extern "C" int hc(int headerC);

struct H {
  H(int hw);
  ~H();
  void m(int declName);
  int im(int a) { return a + 1; }
  static int sm(int s);
};
