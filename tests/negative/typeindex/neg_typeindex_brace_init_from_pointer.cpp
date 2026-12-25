#include <cxx14/typeindex/typeindex.hpp>

#include <typeinfo>

void neg_typeindex_brace_init_from_pointer()
{
  cxx14::type_index value = { &typeid(int) };
  (void)value;
}
