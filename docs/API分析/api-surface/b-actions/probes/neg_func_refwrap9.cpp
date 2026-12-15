#include <cxx14/functional/functional.hpp>
struct R { typedef int result_type; int operator()(int,int,int,int,int,int,int,int,int) const { return 0; } };
int main() { R r; cxx14::reference_wrapper<R> w(r); int a=1; return w(a,a,a,a,a,a,a,a,a); }
