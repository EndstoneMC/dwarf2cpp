namespace ns {
enum Color {
    Red,
    Green,
    Blue,
    Crimson = 0,
};
enum class Mode : unsigned char {
    Off,
    On,
};
enum Signed {
    Below = -1,
    Zero,
};
enum Sparse {
    SparseA = 1,
    SparseB = 4,
};
template<Color C>
struct Paint {
    int value;
};
extern template struct Paint<(Color)0>;
extern template struct Paint<(Color)2>;
extern template struct Paint<(Color)1>;
template<Mode M>
struct Switch; 
template<>
struct Switch<(Mode)1> {
    int value;
};
template<Signed S>
struct Level; 
template<>
struct Level<(Signed)-1> {
    int value;
};
template<Sparse S>
struct Slot; 
template<>
struct Slot<(Sparse)2> {
    int value;
};
Paint<(Color)0> red;
Paint<(Color)2> blue;
Switch<(Mode)1> on;
Level<(Signed)-1> below;
Slot<(Sparse)2> gap;
} // namespace ns
ns::Paint<(ns::Color)1> green;
ns::Paint<(ns::Color)0> crimson;
