#include <cxx14/cxx14.hpp>

struct X { int v; X(): v(1) {} };

int main()
{
    X x;
    X&& r = cxx14::move(x);
    (void) r;
}
