struct Defaulted {
    Defaulted(int value);
    Defaulted(const Defaulted &) = default;
    Defaulted(Defaulted &&) = default;
    ~Defaulted() = default;
    int value;
};
struct MoveOnly {
    MoveOnly(int value);
    MoveOnly(const MoveOnly &) = default;
    MoveOnly(MoveOnly &&) = default;
    int value;
};
struct Handle {
    Handle(int *value);
    Handle(Handle &&other) = default;
    ~Handle() = default;
    int *value;
};
struct Owner {
    Owner(int value);
    Owner(const Owner &other);
    int value;
};
struct Plain {
    Plain(int value);
    int value;
};
Defaulted::Defaulted(int value);
MoveOnly::MoveOnly(int value);
Handle::Handle(int *value);
Handle::Handle(Handle &&other);
Handle::~Handle();
template<typename T>
struct Box; 
template<>
struct Box<int> {
    Box(const Box<int> &) = default;
    int value;
    Box(int value);
    template<typename U>
    Box(Box<int> &other); 
    template<>
    Box<int>(Box<int> &other);
};
Owner::Owner(int value);
Owner::Owner(const Owner &other);
Plain::Plain(int value);
