struct Movable {
    Movable();
    explicit Movable(int);
    Movable(const Movable &) = delete;
    Movable(Movable &&);
    Movable & operator=(const Movable &) = delete;
    Movable & operator=(Movable && other);
    ~Movable();
    int value;
};
struct Defaulted {
    Defaulted();
    Defaulted(const Defaulted &);
    Defaulted & operator=(const Defaulted &);
    ~Defaulted();
    int x;
};
struct Converting {
    Converting(int);
    Converting(const char *, int);
    int value;
};
Defaulted defaulted;
