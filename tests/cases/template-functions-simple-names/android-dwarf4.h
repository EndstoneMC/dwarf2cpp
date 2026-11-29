struct Holder {
    template<typename U>
    void assign(U value); 
    template<>
    void assign(double value); 
    template<>
    void assign(int value);
    template<typename U>
    bool operator<(U other) const; 
    template<>
    bool operator< <int>(int other) const;
};
template<typename T>
T convert(int value); 
template<>
float convert(int value); 
template<>
long convert(int value);
template<typename... A>
int count(A... args); 
template<>
int count(int args, double args);
struct Sink {
    template<typename... A>
    void push(A... values); 
    template<>
    void push(int values, char values);
};
struct Converter {
    template<typename U>
    operator U() const; 
    template<>
    operator int<int>() const;
};
template<typename T>
void store(T const&value, T*out); 
template<>
void store(const int &value, int *out);
template<typename... A>
int forward_all(A const&... args); 
template<>
int forward_all(const int &args, const char &args);
