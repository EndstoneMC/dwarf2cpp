struct Base {
  virtual ~Base();
  virtual void run() = 0;
  virtual int value(int x) const;
  int base_field;
};

struct Mixin {
  virtual void mix();
  int mixin_field;
};

class Derived final : public Base, protected Mixin {
public:
  Derived();
  ~Derived() override;
  void run() override;
  int value(int x) const final;

protected:
  void mix() override;
  int protected_field;

private:
  int private_field;
};

struct Shared {
  int shared;
};

struct Left : virtual Shared {
  virtual ~Left();
  int left;
};

struct Right : virtual Shared {
  virtual ~Right();
  int right;
};

struct Diamond : Left, Right {
  Diamond();
  int diamond;
};

class PrivateBase : private Shared {
public:
  PrivateBase();
};

Base::~Base() {}
int Base::value(int x) const { return x + base_field; }
void Mixin::mix() {}
Derived::Derived() : protected_field(1), private_field(2) {}
Derived::~Derived() {}
void Derived::run() {}
int Derived::value(int x) const { return x + private_field; }
void Derived::mix() {}
Left::~Left() {}
Right::~Right() {}
Diamond::Diamond() : diamond(3) {}
PrivateBase::PrivateBase() {}
