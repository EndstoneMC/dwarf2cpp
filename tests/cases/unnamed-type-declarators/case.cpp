struct { int y; } *pointer;
const struct { int z; } *const_pointer;
struct { int w; } array[2];
struct { int v; } *pointers[3];
enum { Up, Down } *direction;
typedef struct { int h; } *Handle;
Handle handle;

struct Holder {
  struct { int a; } *member;
  union { int b; float c; } values[2];
};
Holder holder;

int sink();
struct { int d; } (*array_pointer)[2];
struct { int s; } *__restrict restricted;
struct { int r; } &&temporary = {sink()};
struct { int e; } *opaque;

int use() {
  return pointer->y + const_pointer->z + array[1].w + pointers[0]->v + *direction + handle->h + holder.member->a +
         holder.values[1].b + (*array_pointer)[1].d + restricted->s + temporary.r + (opaque != nullptr);
}
