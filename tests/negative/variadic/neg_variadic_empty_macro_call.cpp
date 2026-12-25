#include <cxx14/variadic/variadic.hpp>

int main()
{
  typedef CXX14_TYPELIST() empty_list;
  return static_cast<int>(cxx14::tuple_size<empty_list>::value);
}
