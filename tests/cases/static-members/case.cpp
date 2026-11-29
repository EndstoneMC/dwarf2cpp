#include "table.h"

struct Point {
  int x, y;
};

struct Config {
  static constexpr int max_items = 4;
  static const int min_items = 1;
  static constexpr double ratio = 1.5;
  static constexpr float scale = 2.5f;
  static constexpr bool enabled = true;
  static constexpr char letter = 'z';
  static constexpr unsigned long long mask = 0xFFFFFFFFFFFFFFFFull;
  static constexpr const char *label = "cfg";
  static constexpr int table[2] = {1, 2};
  static constexpr Point origin = {1, 2};
  static inline int counter = 6;
  static inline const char *name = "config";
  static int defined_out_of_line;
  static int declared_only;
  int instance;
};

int Config::defined_out_of_line = 7;
Config config;

int use(int i) {
  return Config::max_items + Config::min_items + Config::table[i] + Config::counter + Config::defined_out_of_line +
         Config::declared_only + static_cast<int>(Config::ratio * Config::scale) + Config::label[i] + Config::name[i] +
         Config::origin.y;
}

Table<int> table;
