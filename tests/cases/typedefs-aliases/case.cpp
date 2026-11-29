typedef int Int;
using Long = long;
typedef unsigned char Byte, *BytePtr;
typedef struct {
  int x, y;
} Point;
typedef int (*Callback)(int, void *);
using Handler = void (*)(const char *);
typedef int Array4[4];
typedef Int Nested;

struct Table {
  typedef int Key;
  using Value = const char *;
  Key key;
  Value value;
  Callback callback;
};

using TableAlias = Table;
typedef Table *TablePtr;
using MemberPtr = int Table::*;

Int i;
Long l;
Byte b;
BytePtr bp;
Point p;
Callback cb;
Handler h;
Array4 arr;
Nested n;
TableAlias ta;
TablePtr tp;
MemberPtr mp;
