#include <cxx14/cxx14.hpp>
#include <utility>
int main(){ std::pair<int,int> p(1,2); int x = cxx14::get<0>(p); (void)x; return 0; }  // cxx14::get 不接受宿主 std::pair
