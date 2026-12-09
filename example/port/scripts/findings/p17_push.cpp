#include <cxx14/cxx14.hpp>
struct S { int v; S(int x):v(x){} S(cxx14::tag<S>) : v(0) {} S(const S&) : v(1) {} };
int main(){ cxx14::vector<S> v; v.push_back(cxx14::move(*(S*)0)); return 0; }
