#include <cxx14/typeindex/typeindex.hpp>

#include <typeinfo>

void neg_typeindex_volatile_member_not_callable()
{
  volatile cxx14::type_index value(typeid(int));
  const char *name = value.name();
  (void)name;
}
