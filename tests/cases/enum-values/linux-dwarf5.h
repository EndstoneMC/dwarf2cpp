enum Gap {
    GapA,
    GapB = 5,
    GapC,
    GapD = 5,
    GapE,
};
enum class Flags : unsigned int {
    None,
    One,
    Two,
    Four = 4,
    Eight = 8,
};
enum Countdown {
    CountdownA = 3,
    CountdownB = 2,
    CountdownC = 1,
    CountdownD = 0,
};
enum Signed {
    SignedA = -2,
    SignedB,
    SignedC,
    SignedD = -1,
};
Gap gap;
Flags flags;
Countdown countdown;
Signed sign;
