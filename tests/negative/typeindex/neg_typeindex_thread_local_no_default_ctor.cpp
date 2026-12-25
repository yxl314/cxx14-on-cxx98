#include <cxx14/typeindex/typeindex.hpp>

void neg_typeindex_thread_local_no_default_ctor()
{
  thread_local cxx14::type_index value;
  (void)value;
}
