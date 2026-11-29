struct Movable {
    Movable();
    explicit Movable(int value);
    Movable(const Movable &) = delete;
    Movable(Movable && other);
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
    Converting(int value);
    Converting(const char * text, int length);
    int value;
};
Defaulted defaulted;
