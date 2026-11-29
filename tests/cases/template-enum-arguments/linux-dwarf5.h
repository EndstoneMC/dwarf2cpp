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
extern template struct Paint<Red>;
extern template struct Paint<Blue>;
extern template struct Paint<Green>;
template<Mode M>
struct Switch; 
template<>
struct Switch<Mode::On> {
    int value;
};
template<Signed S>
struct Level; 
template<>
struct Level<Below> {
    int value;
};
template<Sparse S>
struct Slot; 
template<>
struct Slot<(Sparse)2> {
    int value;
};
Paint<Red> red;
Paint<Blue> blue;
Switch<Mode::On> on;
Level<Below> below;
Slot<(Sparse)2> gap;
} // namespace ns
ns::Paint<ns::Green> green;
ns::Paint<ns::Red> crimson;
