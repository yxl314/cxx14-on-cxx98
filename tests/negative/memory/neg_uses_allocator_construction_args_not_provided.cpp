#include <cxx14/memory/memory.hpp>

struct UaType
{
  typedef cxx14::allocator<int> allocator_type;
};

void case_uses_allocator_construction_args()
{
  cxx14::uses_allocator_construction_args<UaType>(
      cxx14::allocator<int>());
}
