int sink(int) noexcept;
struct W {
  void same(int a);
  void other(int b);
  int inl(int c);
};

inline int W::inl(int c) { return sink(c) + 1; }
