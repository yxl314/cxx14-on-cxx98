#include <cxx14/cxx14.hpp>
int main(){ int x = 1; int&& r = cxx14::move(x); (void)r; return 0; }
