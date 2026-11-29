struct Holder {
    template <typename U>
    void assign(U value);

    template <typename U>
    bool operator<(U other) const;
};

template <typename U>
void Holder::assign(U value) {}

template <typename U>
bool Holder::operator<(U other) const { return false; }

template void Holder::assign<double>(double);
template void Holder::assign<int>(int);
template bool Holder::operator< <int>(int) const;

template <typename T>
T convert(int value) { return T(value); }

template float convert<float>(int);
template long convert<long>(int);

template <typename... A>
int count(A... args) { return sizeof...(args); }

template int count<int, double>(int, double);

struct Sink {
    template <typename... A>
    void push(A... values);
};

template <typename... A>
void Sink::push(A... values) {}

template void Sink::push<int, char>(int, char);
