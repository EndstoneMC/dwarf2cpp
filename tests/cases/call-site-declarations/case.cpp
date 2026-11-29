int sink(int) noexcept;
struct {
  int operator()(int x) const;
} functor;
namespace {
struct Hidden {
  int peek(int x);
};
}  // namespace
class Poly {
 public:
  virtual ~Poly();
  virtual int vf(int x);
  int get(int x);
};
Poly::~Poly() {}
struct Plain {
  int get(int x) const;
};
int use(Poly &p, Plain &q, int k) {
  Hidden h;
  return functor(k) + h.peek(k) + p.get(k) + p.Poly::vf(k) + q.get(k);
}
