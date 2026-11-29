int sink(int);
struct S {
    int v;
    int get(this const S &self, int a);
    int byval(this S self);
    template<typename Self>
    int deduced(this Self &&self, int b); 
    template<>
    int deduced<S &>(this S &self, int b);
    int plain(int c) const;
    static int st(int d);
};
int S::get(this const S &self, int a);
int S::byval(this S self);
int S::plain(int c) const;
int S::st(int d);
int use(S &s, int k);
