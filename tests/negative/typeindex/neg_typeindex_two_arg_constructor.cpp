#include <cxx14/typeindex/typeindex.hpp>

#include <typeinfo>

void neg_typeindex_two_arg_constructor()
{
  cxx14::type_index value(typeid(int), typeid(double));
  (void)value;
}
