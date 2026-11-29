struct { int x; } unnamed_struct;
union { int i; float f; } unnamed_union;
enum { Red, Green } unnamed_enum;
struct { int y; } *pointer_to_unnamed;
struct { int z; } array_of_unnamed[2];

template <typename T> struct Box {
  T value;
};

Box<decltype(unnamed_struct)> boxed;

__attribute__((used, noinline)) static int take(decltype(unnamed_enum) e, decltype(pointer_to_unnamed) p,
                                                const decltype(unnamed_struct) &s) {
  return e + p->y + s.x;
}

int use() {
  return unnamed_struct.x + unnamed_union.i + unnamed_enum + pointer_to_unnamed->y + array_of_unnamed[1].z +
         boxed.value.x + take(unnamed_enum, pointer_to_unnamed, unnamed_struct);
}
