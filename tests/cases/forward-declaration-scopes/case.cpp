struct Holder {
  struct Nested;
  int before;
  Nested *nested;
};
Holder holder;

struct Owner {
  struct Unused;
  int value;
};
Owner owner;
Owner::Unused *unused_pointer;

struct Split {
  struct Part;
  Part *part;
};
Split split;

struct Dynamic {
  struct Piece;
  Dynamic();
  virtual ~Dynamic();
  int take(Piece *);
};

template <typename T>
struct Box {
  T value;
};
Box<float> box_float;
Box<int> *box_int_pointer;

template <typename T>
struct Lonely;
Lonely<int> *lonely_pointer;

struct Templates {
  template <typename T>
  struct Inner;
  Inner<int> *inner;
};
Templates templates;

int use(Dynamic &dynamic) { return dynamic.take(nullptr); }

struct Outer {
  struct Remote {
    Remote();
    virtual ~Remote();
    int take(int);
  };
  Remote *remote;
};
Outer outer;

int call(Outer::Remote &remote) { return remote.take(1); }
