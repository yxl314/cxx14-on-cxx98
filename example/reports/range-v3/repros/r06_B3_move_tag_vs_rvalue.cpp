#include <cxx14/cxx14.hpp>
struct M { M() {} M(M&&) {} M(const M&) = delete; };
int main() { M a; M b(cxx14::move(a)); return 0; }
