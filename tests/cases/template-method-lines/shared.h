template <typename T>
struct Box {
  int count();
  int count(int);
  int other();
  T v;
};

template <typename T>
int Box<T>::count() { return 1; }

template <typename T>
int Box<T>::count(int k) { return k; }

template <typename T>
int Box<T>::other() { return 2; }
