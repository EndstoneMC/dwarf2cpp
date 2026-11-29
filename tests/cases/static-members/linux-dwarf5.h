// ---- case.cpp
struct Point {
    int x; int y;
};
struct Config {
    static const int max_items = 4;
    static const int min_items = 1;
    static constexpr double ratio = 1.5;
    static constexpr float scale = 2.5;
    static const bool enabled = true;
    static const char letter = 'z';
    static const unsigned long long mask = 18446744073709551615;
    static const char *const label;
    static const int table[2];
    static const Point origin;
    static inline int counter = 6;
    static const char * name;
    static int defined_out_of_line;
    static int declared_only;
    int instance;
};
Config config;
int use(int i);
Table<int> table;
// ---- table.h
template<typename T>
struct Table; 
template<>
struct Table<int> {
    static const float load; static constexpr float load = 0.875;
    int value;
};
// ---- use_table.cpp
float load();
