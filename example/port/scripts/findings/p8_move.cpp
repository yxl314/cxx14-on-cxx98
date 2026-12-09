#include <cxx14/cxx14.hpp>
struct S { int v; S(int x):v(x){} S(const S&){} S(cxx14::tag<S>){} };
void take(S&&) {}
int main(){ S s(1); take(cxx14::move(s)); return 0; }   // std::move 可绑定 T&&；cxx14::move 返回 tag<S>
