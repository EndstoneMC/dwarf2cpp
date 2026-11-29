namespace other {
struct Foreign {
  int f;
};
}  // namespace other

namespace ns {
struct Item {
  int id;
};

struct Holder {
  Item item;
  Item *next;
  other::Foreign foreign;
  Item get() const;
  void set(const Item &value);
};

Item Holder::get() const { return item; }
void Holder::set(const Item &value) { item = value; }

Item make(int id) { return Item{id}; }
Item global_item;
Item *global_pointer;
other::Foreign global_foreign;

namespace inner {
struct Deep {
  ns::Item item;
  Item *pointer;
};

Deep deep;
Item convert(const Deep &value) { return value.item; }
}  // namespace inner
}  // namespace ns

ns::Item outside;
ns::inner::Deep outside_deep;
