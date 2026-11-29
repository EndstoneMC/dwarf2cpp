struct Holder {
    template<typename U>
    void assign(U value); 
    template<>
    void assign<double>(double value); 
    template<>
    void assign<int>(int value);
    template<typename U>
    bool operator<(U other) const; 
    template<>
    bool operator< <int>(int other) const;
};
template<typename T>
T convert(int value); 
template<>
float convert<float>(int value); 
template<>
long convert<long>(int value);
template<typename... A>
int count(A ...args); 
template<>
int count<int, double>(int args, double args);
struct Sink {
    template<typename... A>
    void push(A ...values); 
    template<>
    void push<int, char>(int values, char values);
};
struct Converter {
    template<typename U>
    operator U() const; 
    template<>
    operator int<int>() const;
};
template<typename T>
void store(const T &value, T *out); 
template<>
void store<int>(const int &value, int *out);
template<typename... A>
int forward_all(const A &...args); 
template<>
int forward_all<int, char>(const int &args, const char &args);
template<typename T>
void keep(T *slot, const T *view, T (*make)(T), T (&rows)[3]); 
template<>
void keep<int>(int *const slot, const int *view, int (*make)(int), int (&rows)[3]);
template<typename T>
T *first(T *values); 
template<>
int *first<int>(int *values);
struct Printer {
    template<typename value:auto>
    void print(value:auto value); 
    template<>
    void print<int>(int value);
};
template<typename T, typename second:auto, typename... rest:auto>
int mix(T first, const second:auto &second, rest:auto ...rest); 
template<>
int mix<char, double, int, long>(char first, const double &second, int rest, long rest);
template<typename auto:1>
void ignore(auto:1); 
template<>
void ignore<int>(int);
