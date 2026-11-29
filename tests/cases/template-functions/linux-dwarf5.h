struct Holder {
    template<typename U>
    void assign(double value); 
    template<>
    void assign<double>(double value); 
    template<>
    void assign<int>(int value);
    template<typename U>
    bool operator<(int other) const; 
    template<>
    bool operator< <int>(int other) const;
};
template<typename T>
float convert(int value); 
template<>
float convert<float>(int value); 
template<>
long convert<long>(int value);
template<typename... A>
int count(A... args); 
template<>
int count<int, double>(int args, double args);
struct Sink {
    template<typename... A>
    void push(A... values); 
    template<>
    void push<int, char>(int values, char values);
};
struct Converter {
    template<typename U>
    operator int() const; 
    template<>
    operator int<int>() const;
};
template<typename T>
void store(const int & value, int * out); 
template<>
void store<int>(const int & value, int * out);
template<typename... A>
int forward_all(const int & args, const char & args); 
template<>
int forward_all<int, char>(const int & args, const char & args);
