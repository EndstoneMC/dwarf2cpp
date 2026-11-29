template<typename T>
class Holder; 
template<>
class Holder<int> : public Base {
public:
    virtual void reset() = 0;

private:
    int value_;
    int * next_;
    static const int capacity = 4;

public:
    Holder();
    virtual ~Holder();
    int get() const;
    void set(const int & value);
    static int count();
};
template<typename T>
class Holder; 
template<>
class Holder<double> : public Base {
public:
    virtual void reset() = 0;

private:
    double value_;
    double * next_;
    static const int capacity = 4;

public:
    Holder();
    virtual ~Holder();
    double get() const;
    void set(const double & value);
    static int count();
};
template<typename K, typename V>
struct Pair; 
template<>
struct Pair<int, float> {
    int key;
    float value;
    struct Node {
        Pair<int, float> * owner;
    };
    Pair<int, float>::Node node;
}; 
template<>
struct Pair<char, long> {
    char key;
    long value;
    struct Node {
        Pair<char, long> * owner;
    };
    Pair<char, long>::Node node;
};
template<typename K, typename V>
struct Pair; 
template<>
struct Pair<int, int> {
    int both[2];
}; 
template<>
struct Pair<char, char> {
    char both[2];
};
Pair<int, float> a;
Pair<char, long> b;
Pair<int, int> c;
Pair<char, char> d;
template<typename T>
struct Tagged; 
template<>
struct Tagged<int> {
    enum Kind {
        small,
        large,
    };
    Tagged<int>::Kind kind;
    int value;
}; 
template<>
struct Tagged<float> {
    enum Kind {
        small,
        large,
    };
    Tagged<float>::Kind kind;
    float value;
};
Tagged<int> t1;
Tagged<float> t2;
