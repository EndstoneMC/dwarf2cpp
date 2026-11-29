struct Defaulted {
    Defaulted(int value);
    Defaulted(const Defaulted &);
    Defaulted(Defaulted &&);
    ~Defaulted();
    int value;
};
struct MoveOnly {
    MoveOnly(int value);
    MoveOnly(const MoveOnly &) = delete;
    MoveOnly(MoveOnly &&);
    int value;
};
struct Handle {
    Handle(int *value);
    Handle(Handle &&other);
    ~Handle();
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
    Box(const Box<int> &);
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
