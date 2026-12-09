#include <cxx14/cxx14.hpp>
#include <iterator>
#include <type_traits>
int main(){ typedef cxx14::reverse_iterator<int*> C; typedef std::reverse_iterator<int*> S; static_assert(std::is_same<C,S>::value, "reverse_iterator 与宿主 std 是不同类型"); return 0; }
