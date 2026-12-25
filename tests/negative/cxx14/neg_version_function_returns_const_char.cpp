#include <cxx14/cxx14.hpp>

void probe()
{
  char* mutable_version = cxx14::smart_ptr_module_version();
  (void)mutable_version;
}
