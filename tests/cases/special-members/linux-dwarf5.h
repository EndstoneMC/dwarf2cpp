struct Movable {
    Movable();
    explicit Movable(int value);
    Movable(const Movable &) = delete;
    Movable(Movable &&other);
    Movable &operator=(const Movable &) = delete;
    Movable &operator=(Movable &&other);
    ~Movable();
    int value;
};
struct Defaulted {
    Defaulted();
    Defaulted(const Defaulted &) = default;
    Defaulted &operator=(const Defaulted &);
    ~Defaulted() = default;
    int x;
};
struct Converting {
    Converting(int value);
    Converting(const char *text, int length);
    int value;
};
Movable::Movable();
Movable::Movable(int value);
Movable::Movable(Movable &&other);
Movable &Movable::operator=(Movable &&other);
Movable::~Movable();
Converting::Converting(int value);
Converting::Converting(const char *text, int length);
Defaulted defaulted;
