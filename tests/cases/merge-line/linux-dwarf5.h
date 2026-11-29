// ---- case.cpp
int Wide::get() const;
int Wide::get(int k) const;
int Wide::get(long k) const;
int Wide::set(int k);
int Wide::set(long k);
int one(Wide &w);
Box<0> box0; Box<1> box1; Box<2> box2; Box<3> box3; Box<4> box4;
int low();
// ---- other.cpp
Wide wide;
int two(Wide &w);
Box<3> other3; Box<4> other4; Box<5> box5; Box<6> box6; Box<7> box7; Box<8> box8; Box<9> box9;
int high();
// ---- shared.h
template<int N>
int scaled;
template<>
int scaled<0>;
template<>
int scaled<1>;
template<>
int scaled<2>;
template<>
int scaled<3>;
template<>
int scaled<4>;
template<>
int scaled<5>;
template<>
int scaled<6>;
template<>
int scaled<7>;
template<>
int scaled<8>;
template<>
int scaled<9>;
template<int N>
struct Box;
template<>
struct Box<0> {
    int values[1];
};
template<>
struct Box<1> {
    int values[2];
};
template<>
struct Box<2> {
    int values[3];
};
template<>
struct Box<3> {
    int values[4];
};
template<>
struct Box<4> {
    int values[5];
};
template<>
struct Box<5> {
    int values[6];
};
template<>
struct Box<6> {
    int values[7];
};
template<>
struct Box<7> {
    int values[8];
};
template<>
struct Box<8> {
    int values[9];
};
template<>
struct Box<9> {
    int values[10];
};
template<int N>
int twice();
template<>
int twice<0>();
template<>
int twice<1>();
template<>
int twice<2>();
template<>
int twice<3>();
struct Wide {
    int a; int b; int c; int d; int e; int f; int g; int h; int i; int j; int get() const; int get(); int get(int k) const; int get(long k) const; int set(int k); int set(long k); int take() &; int take() &&;
    template<typename U>
    int pick(U u);
    template<>
    int pick<int>(int u);
    template<>
    int pick<double>(double u);
};
