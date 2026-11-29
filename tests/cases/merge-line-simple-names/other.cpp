#include "shared.h"

Wide wide;

int two(Wide &w) { return w.pick(1.0); }

Box<3> other3; Box<4> other4; Box<5> box5; Box<6> box6; Box<7> box7; Box<8> box8; Box<9> box9;

int high() {
  return scaled<3> + scaled<4> + scaled<5> + scaled<6> + scaled<7> + scaled<8> + scaled<9> + twice<1>() + twice<2>() +
         twice<3>();
}
