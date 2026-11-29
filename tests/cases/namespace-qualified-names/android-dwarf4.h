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
    Item item;
    Item * next;
    other::Foreign foreign;
    Item get() const;
    void set(const Item & value);
};
Item Holder::get() const;
void Holder::set(const Item & value);
Item make(int id);
Item global_item;
Item * global_pointer;
other::Foreign global_foreign;
namespace inner {
struct Deep {
    ns::Item item;
    ns::Item * pointer;
};
Deep deep;
ns::Item convert(const Deep & value);
} // namespace inner
} // namespace ns
ns::Item outside;
ns::inner::Deep outside_deep;
