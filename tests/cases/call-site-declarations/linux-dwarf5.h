static struct {
    int operator()(int) const; int operator()(int) const;
} functor;
namespace {
struct Hidden {
    int peek(int); int peek(int);
};
} // namespace anonymous
class Poly {
public:
    virtual ~Poly();
    virtual int vf(int);

private:
    int vf(int);

public:
    int get(int);

private:
    int get(int);
};
Poly::~Poly();
struct Plain {
    int get(int) const;
};
int use(Poly &p, Plain &q, int k);
