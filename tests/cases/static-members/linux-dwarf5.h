struct Point {
    int x; int y;
};
struct Config {
    static const int max_items = 4;
    static const int min_items = 1;
    static const double ratio = 1.5;
    static const float scale = 2.5;
    static const bool enabled = true;
    static const char letter = 'z';
    static const unsigned long long mask = 18446744073709551615;
    static const char *const label;
    static const int table[2];
    static const Point origin;
    static int counter = 6;
    static const char * name;
    static int defined_out_of_line;
    static int declared_only;
    int instance;
};
Config config;
int use(int i);
