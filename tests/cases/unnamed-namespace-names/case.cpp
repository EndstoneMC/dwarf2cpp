int sink(int) noexcept;
namespace {
struct Hidden {
  int v;
};
namespace Inner {
[[gnu::noinline]] int inner(int x) { return sink(x); }
}  // namespace Inner
[[gnu::noinline]] int helper(Hidden h) { return sink(h.v); }
}  // namespace
namespace outer {
namespace {
struct Deep {
  int w;
};
}  // namespace
Deep make(int x);
}  // namespace outer
using namespace Inner;
namespace alias = Inner;
using ::Hidden;
template <class T>
struct Box {
  T value;
};
struct Derived : Hidden {
  int extra;
};
template <class T>
[[gnu::noinline]] int pick(T t) {
  return sink(sizeof(t));
}
Hidden global_hidden;
Box<Hidden> boxed;
outer::Deep outer::make(int x) { return {sink(x)}; }
int use(int k) {
  Derived d{{k}, k};
  return inner(k) + alias::inner(k) + helper({k}) + pick(Hidden{k}) + outer::make(k).w + global_hidden.v + boxed.value.v +
         d.extra;
}
