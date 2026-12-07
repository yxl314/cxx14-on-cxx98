#include <cxx14/move/move.hpp>
struct PC { int v; explicit PC(int x):v(x){} PC(const PC&o):v(o.v){} PC& operator=(const PC&o){v=o.v;return *this;} };
int main(){ PC a(1), b(2); cxx14::rvalue<PC> old = cxx14::exchange(a, cxx14::move(b)); (void)old; }
