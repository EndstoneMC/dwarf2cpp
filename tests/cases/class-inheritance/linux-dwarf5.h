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
class Derived : public Base, protected Mixin {
public:
    Derived();
    virtual ~Derived();
    virtual void run();
    virtual int value(int x) const;

protected:
    virtual void mix();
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
class PrivateBase : Shared {
public:
    PrivateBase();
};
