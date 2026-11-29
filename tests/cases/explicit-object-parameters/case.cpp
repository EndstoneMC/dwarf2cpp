int sink(int) noexcept;

struct S {
  int v;
  int get(this const S &self, int a);
  int byval(this S self);
  template <class Self>
  int deduced(this Self &&self, int b) {
    return sink(self.v + b);
  }
  int plain(int c) const;
  static int st(int d);
};

int S::get(this const S &self, int a) { return sink(self.v + a); }
int S::byval(this S self) { return sink(self.v); }
int S::plain(int c) const { return sink(v + c); }
int S::st(int d) { return sink(d); }

int use(S &s, int k) { return s.get(k) + s.byval() + s.deduced(k) + s.plain(k) + S::st(k); }
