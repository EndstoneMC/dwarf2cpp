struct Base {
    virtual ~Base();
    int id;
};

template <typename T>
class Holder : public Base {
public:
    Holder();
    ~Holder() override;
    T get() const;
    void set(const T& value);
    static int count();
    virtual void reset() = 0;

private:
    T value_;
    T* next_;
    static constexpr int capacity = 4;
};

template <typename T>
Holder<T>::Holder() {}
template <typename T>
Holder<T>::~Holder() {}
template <typename T>
T Holder<T>::get() const { return value_; }
template <typename T>
void Holder<T>::set(const T& value) { value_ = value; }
template <typename T>
int Holder<T>::count() { return capacity; }

template class Holder<int>;
template class Holder<double>;

template <typename K, typename V>
struct Pair {
    K key;
    V value;
    struct Node {
        Pair* owner;
    };
    Node node;
};

template <typename T>
struct Pair<T, T> {
    T both[2];
};

Pair<int, float> a;
Pair<char, long> b;
Pair<int, int> c;
Pair<char, char> d;

template <typename T>
struct Tagged {
    enum Kind { small, large };
    Kind kind;
    T value;
};

Tagged<int> t1;
Tagged<float> t2;
