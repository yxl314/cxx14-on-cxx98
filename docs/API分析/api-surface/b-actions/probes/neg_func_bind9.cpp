#include <cxx14/functional/functional.hpp>
int f(int,int,int,int,int,int,int,int,int) { return 0; }
int main() { return cxx14::bind(&f, 1,2,3,4,5,6,7,8,9)(); }
