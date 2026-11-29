using size_t = unsigned long;
struct Awaiter {
    bool await_ready() const;
    void await_suspend(void *) const;
    int await_resume() const;
    int result;
};
struct Arena {
    char * base;
};
struct Resource {
    static void * operator new(size_t size);
    static void * operator new[](size_t size);
    static void * operator new(size_t size, Arena & arena);
    static void operator delete(void * ptr);
    static void operator delete[](void * ptr);
    Awaiter operator co_await() const;
    explicit operator bool() const;
    operator int() const;
    operator const char *() const;
    bool operator==(const Resource & other) const;
    Resource & operator=(const Resource & other);
    int operator()(int x) const;
    int operator[](int index) const;
    int handle;
};
char storage[64];
struct Token {
    int id;
};
void * Resource::operator new(size_t size);
void * Resource::operator new[](size_t size);
void * Resource::operator new(size_t size, Arena & arena);
void Resource::operator delete(void * ptr);
void Resource::operator delete[](void * ptr);
Awaiter Resource::operator co_await() const;
Resource::operator bool() const;
Resource::operator int() const;
Resource::operator const char *() const;
bool Resource::operator==(const Resource & other) const;
Resource & Resource::operator=(const Resource & other);
int Resource::operator()(int x) const;
int Resource::operator[](int index) const;
Awaiter operator co_await(Token token);
void * operator new(size_t size, Arena & arena);
bool operator<(const Token & lhs, const Token & rhs);
