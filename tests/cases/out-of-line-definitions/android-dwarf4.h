// ---- case.cpp
void W::same(int a);
struct L {
    void here(int d);
};
void W::other(int b);
void L::here(int d);
int use(int k);
// ---- header.h
int sink(int);
struct W {
    void same(int a);
    void other(int b);
    int inl(int c);
};
inline int W::inl(int c);
