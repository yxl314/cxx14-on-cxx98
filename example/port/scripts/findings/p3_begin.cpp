#include <cxx14/cxx14.hpp>
#include <cstddef>
struct MemberOnlyRange { int a[3]; int* begin(){return a;} int* end(){return a+3;} const int* begin() const {return a;} const int* end() const {return a+3;} };
int main(){ MemberOnlyRange r; (void)cxx14::begin(r); return 0; }
