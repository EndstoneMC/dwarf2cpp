// ---- case.cpp
struct Holder {
    int before;
    Holder::Nested *nested;
};
Holder holder;
struct Owner {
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
    int take(Dynamic::Piece *);
};
template<typename T>
struct Box;
template<>
struct Box<float> {
    float value;
};
Box<float> box_float;
Box<int> *box_int_pointer;
struct Lonely;
Lonely<int> *lonely_pointer;
struct Templates {
    Templates::Inner<int> *inner;
};
Templates templates;
int use(Dynamic &dynamic);
struct Outer {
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
