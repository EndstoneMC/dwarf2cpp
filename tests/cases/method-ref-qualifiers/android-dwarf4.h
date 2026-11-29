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
