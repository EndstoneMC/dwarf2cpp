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
    Empty empty;
    int value;
};
struct EmptyLast {
    int value;
    Empty empty;
};
struct TwoEmpty {
    Empty empty;
    Other other;
};
struct SameEmpty {
    Empty first;
    Empty second;
    int value;
};
struct TailReuse {
    Tail tail;
    char after;
};
struct Plain {
    Empty empty;
    int value;
};
struct Nested {
    int value;
    TwoEmpty pair;
};
EmptyFirst empty_first;
EmptyLast empty_last;
TwoEmpty two_empty;
SameEmpty same_empty;
TailReuse tail_reuse;
Plain plain;
Nested nested;
