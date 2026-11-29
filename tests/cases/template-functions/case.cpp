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

struct Converter {
    template <typename U>
    operator U() const;
};

template <typename U>
Converter::operator U() const { return U(); }

template Converter::operator int() const;

template <typename T>
void store(const T& value, T* out) { *out = value; }

template void store<int>(const int&, int*);

template <typename... A>
int forward_all(const A&... args) { return sizeof...(args); }

template int forward_all<int, char>(const int&, const char&);

template <typename T>
void keep(T *const slot, const T *view, T (*make)(T), T (&rows)[3]) {}

template void keep<int>(int *const, const int *, int (*)(int), int (&)[3]);

template <typename T>
T *first(T *values) { return values; }

template int *first<int>(int *);

struct Printer {
    void print(auto value);
};

void Printer::print(auto value) {}

template void Printer::print<int>(int);

template <typename T>
int mix(T first, const auto& second, auto... rest) { return 0; }

template int mix<char, double, int, long>(char, const double&, int, long);

void ignore(auto) {}

template void ignore<int>(int);
