template<typename T>
class Holder : public Base {
public:
    virtual void reset() = 0;
private:
    T value_;
    T * next_;
    static const int capacity = 4;
public:
    Holder();
    virtual ~Holder();
    T get() const;
    void set(const T & value);
    static int count();
};
template class Holder<int>;
template class Holder<double>;
template<typename K, typename V>
struct Pair {
    K key;
    V value;
    struct Node {
        Pair * owner;
    };
    Node node;
};
template<typename K>
struct Pair<K, K> {
    K both[2];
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
