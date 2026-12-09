#include <cxx14/cxx14.hpp>
struct Base { virtual ~Base(){} }; struct D : Base {};
int main(){ cxx14::unique_ptr<D> src(new D); cxx14::unique_ptr<Base> dst(cxx14::move(src)); return dst ? 0 : 1; }
