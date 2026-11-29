struct Split {
  struct Part;
  Part *part;
};

struct Split::Part {
  int value;
};
Split::Part part;
