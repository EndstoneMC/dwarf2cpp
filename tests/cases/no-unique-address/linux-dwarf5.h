struct Empty {
};
struct Other {
};
struct Tail {
    Tail();
    int i;
    char c;
};
Tail::Tail();
struct EmptyFirst {
    [[no_unique_address]] Empty empty;
    int value;
};
struct EmptyLast {
    int value;
    [[no_unique_address]] Empty empty;
};
struct TwoEmpty {
    [[no_unique_address]] Empty empty;
    [[no_unique_address]] Other other;
};
struct SameEmpty {
    [[no_unique_address]] Empty first;
    [[no_unique_address]] Empty second;
    int value;
};
struct TailReuse {
    [[no_unique_address]] Tail tail;
    char after;
};
struct Plain {
    Empty empty;
    int value;
};
struct Nested {
    int value;
    [[no_unique_address]] TwoEmpty pair;
};
EmptyFirst empty_first;
EmptyLast empty_last;
TwoEmpty two_empty;
SameEmpty same_empty;
TailReuse tail_reuse;
Plain plain;
Nested nested;
