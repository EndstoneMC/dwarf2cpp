OnlyPointer *only_pointer;
Opaque *opaque_pointer;
namespace outer {
Inner *inner_pointer;
} // namespace outer
struct Holder {
    Holder::Nested *nested;
};
Holder holder;
int use();
