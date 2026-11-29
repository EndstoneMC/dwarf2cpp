typedef decltype(sizeof(0)) size_t;

struct Awaiter {
  bool await_ready() const;
  void await_suspend(void *handle) const;
  int await_resume() const;
  int result;
};

struct Arena {
  char *base;
};

struct Resource {
  static void *operator new(size_t size);
  static void *operator new[](size_t size);
  static void *operator new(size_t size, Arena &arena);
  static void operator delete(void *ptr);
  static void operator delete[](void *ptr);
  Awaiter operator co_await() const;
  explicit operator bool() const;
  operator int() const;
  operator const char *() const;
  bool operator==(const Resource &other) const;
  Resource &operator=(const Resource &other);
  int operator()(int x) const;
  int operator[](int index) const;
  int handle;
};

char storage[64];

struct Token {
  int id;
};

void *Resource::operator new(size_t size) { return storage; }
void *Resource::operator new[](size_t size) { return storage; }
void *Resource::operator new(size_t size, Arena &arena) { return arena.base; }
void Resource::operator delete(void *ptr) {}
void Resource::operator delete[](void *ptr) {}
Awaiter Resource::operator co_await() const { return Awaiter{handle}; }
Resource::operator bool() const { return handle != 0; }
Resource::operator int() const { return handle; }
Resource::operator const char *() const { return nullptr; }
bool Resource::operator==(const Resource &other) const { return handle == other.handle; }
Resource &Resource::operator=(const Resource &other) {
  handle = other.handle;
  return *this;
}
int Resource::operator()(int x) const { return handle + x; }
int Resource::operator[](int index) const { return handle * index; }

Awaiter operator co_await(Token token) { return Awaiter{token.id}; }
void *operator new(size_t size, Arena &arena) { return arena.base; }
bool operator<(const Token &lhs, const Token &rhs) { return lhs.id < rhs.id; }
