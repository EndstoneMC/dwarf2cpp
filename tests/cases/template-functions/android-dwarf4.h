struct Holder {
    template<typename U>
    void assign<double>(double value); 
    template<typename U>
    void assign<int>(int value);
    template<typename U>
    bool operator<<int>(int other) const;
};
template<typename T>
float convert<float>(int value); 
template<typename T>
long convert<long>(int value);
template<typename... A>
int count<int, double>(int args, double args);
struct Sink {
    template<typename... A>
    void push<int, char>(int values, char values);
};
