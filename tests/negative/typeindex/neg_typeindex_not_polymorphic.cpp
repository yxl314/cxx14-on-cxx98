#include <cxx14/typeindex/typeindex.hpp>

#include <typeinfo>

void neg_typeindex_not_polymorphic()
{
  cxx14::type_index value(typeid(int));
  (void)dynamic_cast<void *>(&value);
}
