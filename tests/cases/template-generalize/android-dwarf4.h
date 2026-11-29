// declaration only
struct Base {
    ~Base();
};
template<typename T>
class Holder : public Base {
public:
    virtual void reset() = 0;
private:
    T value_;
    T *next_;
    static const int capacity = 4;
public:
    Holder();
    virtual ~Holder();
    T get() const;
    void set(const T &value);
    static int count();
};
template class Holder<int>;
template class Holder<double>;
template<typename K, typename V>
struct Pair {
    K key;
    V value;
    struct Node {
        Pair *owner;
    };
    Node node;
};
extern template struct Pair<int, float>;
extern template struct Pair<char, long>;
template<typename K>
struct Pair<K, K> {
    K both[2];
};
extern template struct Pair<int, int>;
extern template struct Pair<char, char>;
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
namespace store {
template<typename T>
union Slot {
    T value;
    unsigned char first;
};
extern template union Slot<int>;
extern template union Slot<double>;
Slot<int> si;
Slot<double> sd;
} // namespace store
template<typename T>
struct Shapes {
    T *const fixed;
    const T *view;
    T (*rows)[3];
    T *table[2];
    T (*make)(const T &, ...);
    T Shapes::*field;
    int (Shapes::*method)(T) const;
    const T *const *both;
    void take(T &&, T **);
};
extern template struct Shapes<int>;
extern template struct Shapes<char>;
Shapes<int> s1;
Shapes<char> s2;
template<typename T>
struct Lanes {
    __attribute__((__vector_size__(4 * sizeof(float)))) float wide;
    T tag;
};
extern template struct Lanes<int>;
extern template struct Lanes<char>;
Lanes<int> lanes_int;
Lanes<char> lanes_char;
