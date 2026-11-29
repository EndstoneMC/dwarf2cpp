// ---- case.cpp
struct Holder {
    int before;
    struct Nested;
    Holder::Nested *nested;
};
Holder holder;
struct Owner {
    struct Unused;
    int value;
};
Owner owner;
Owner::Unused *unused_pointer;
struct Split {
    Split::Part *part;
};
Split split;
// declaration only
struct Dynamic {
    struct Piece;
    int take(Dynamic::Piece *);
};
template<typename T>
struct Box;
template<>
struct Box<float> {
    float value;
};
template<>
struct Box<int>;
Box<float> box_float;
Box<int> *box_int_pointer;
template<>
struct Lonely<int>;
Lonely<int> *lonely_pointer;
struct Templates {
    template<>
    struct Inner<int>;
    Templates::Inner<int> *inner;
};
Templates templates;
int use(Dynamic &dynamic);
struct Outer {
    // declaration only
    struct Remote {
        int take(int);
    };
    Outer::Remote *remote;
};
Outer outer;
int call(Outer::Remote &remote);
// ---- split.cpp
struct Split {
    Split::Part *part;
    struct Part {
        int value;
    };
};
Split::Part part;
