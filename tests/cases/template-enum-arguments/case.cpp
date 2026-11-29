namespace ns {
enum Color { Red, Green, Blue, Crimson = 0 };
enum class Mode : unsigned char { Off, On };
enum Signed { Below = -1, Zero };
enum Sparse { SparseA = 1, SparseB = 4 };

template <Color C> struct Paint {
  int value;
};
template <Mode M> struct Switch {
  int value;
};
template <Signed S> struct Level {
  int value;
};
template <Sparse S> struct Slot {
  int value;
};

Paint<Red> red;
Paint<Blue> blue;
Switch<Mode::On> on;
Level<Below> below;
Slot<static_cast<Sparse>(2)> gap;
}  // namespace ns

ns::Paint<ns::Green> green;
ns::Paint<ns::Crimson> crimson;
