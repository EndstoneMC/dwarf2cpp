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
Awaiter operator co_await(Token token);
void * operator new(size_t size, Arena & arena);
bool operator<(const Token & lhs, const Token & rhs);
