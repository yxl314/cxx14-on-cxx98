#include <cxx14/variadic/variadic.hpp>

int main()
{
  typedef CXX14_TYPELIST((cxx14::typelist<int, cxx14::null_type>)) via_parens;
  return static_cast<int>(cxx14::tuple_size<via_parens>::value);
}
