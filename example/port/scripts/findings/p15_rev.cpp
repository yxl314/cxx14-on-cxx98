#include <cxx14/cxx14.hpp>
#include <vector>
int main(){ std::vector<int> v(3); cxx14::reverse_iterator<std::vector<int>::iterator> r(v.end()); return *r; }
