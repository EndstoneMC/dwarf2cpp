#include "shared.h"

int Wide::get() const { return a; }
int Wide::get(int k) const { return b + k; }
int Wide::get(long k) const { return c + static_cast<int>(k); }
int Wide::set(int k) { return d = k; }
int Wide::set(long k) { return e = static_cast<int>(k); }

int one(Wide &w) { return w.pick(1); }

Box<0> box0; Box<1> box1; Box<2> box2; Box<3> box3; Box<4> box4;

int low() { return scaled<0> + scaled<1> + scaled<2> + scaled<3> + scaled<4> + twice<0>() + twice<1>() + twice<2>(); }
