#include <cxx14/typeindex/typeindex.hpp>

void neg_typeindex_hash_const_not_default_constructible()
{
  cxx14::hash<const cxx14::type_index> hasher;
  (void)hasher;
}
