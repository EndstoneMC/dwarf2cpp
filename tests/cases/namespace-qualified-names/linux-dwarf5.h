namespace other {
struct Foreign {
    int f;
};
} // namespace other
namespace ns {
struct Item {
    int id;
};
struct Holder {
    ns::Item item;
    ns::Item * next;
    other::Foreign foreign;
    ns::Item get() const;
    void set(const ns::Item & value);
};
ns::Item make(int id);
ns::Item global_item;
ns::Item * global_pointer;
other::Foreign global_foreign;
namespace inner {
struct Deep {
    ns::Item item;
    ns::Item * pointer;
};
ns::inner::Deep deep;
ns::Item convert(const ns::inner::Deep & value);
} // namespace inner
} // namespace ns
ns::Item outside;
ns::inner::Deep outside_deep;
