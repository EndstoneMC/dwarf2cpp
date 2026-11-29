struct Widget {
  void lvalue() &;
  void rvalue() &&;
  void const_lvalue() const &;
  void const_rvalue() const &&;
  int unqualified() const;
  int overloaded() &;
  int overloaded() &&;
  int field;
};

void Widget::lvalue() & {}
void Widget::rvalue() && {}
void Widget::const_lvalue() const & {}
void Widget::const_rvalue() const && {}
int Widget::unqualified() const { return field; }
int Widget::overloaded() & { return 1; }
int Widget::overloaded() && { return 2; }
