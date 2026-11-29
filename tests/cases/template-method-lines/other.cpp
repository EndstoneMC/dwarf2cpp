#include "shared.h"

Box<int> early;

int first() { return early.count() + early.count(2) + early.other(); }
