#include <cxx14/cxx14.hpp>
struct MoveOnly { int v; MoveOnly(int x):v(x){} MoveOnly(MoveOnly&&)=delete; MoveOnly(const MoveOnly&)=delete; };
int main(){ MoveOnly a(1); (void)cxx14::exchange(a, MoveOnly(2)); return 0; }  // std::exchange 只要求可移动
