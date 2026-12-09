#include <cxx14/cxx14.hpp>
#include <iterator>
#include <type_traits>
#include <cstdio>
int main(){
  typedef cxx14::iterator_traits<int*>::iterator_category c14;
  printf("tag same as std: %d, cxx14 base_of std: %d, std base_of cxx14: %d\n",
    (int)std::is_same<c14, std::random_access_iterator_tag>::value,
    (int)std::is_base_of<std::random_access_iterator_tag, c14>::value,
    (int)std::is_base_of<c14, std::random_access_iterator_tag>::value);
  return 0; }
