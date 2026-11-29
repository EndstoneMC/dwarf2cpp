struct Elsewhere {
  int value;
};
Elsewhere elsewhere;

struct Remote {
  Remote();
  virtual ~Remote();
  virtual int get();
};

Remote::~Remote() {}
