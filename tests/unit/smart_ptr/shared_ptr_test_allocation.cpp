#include <cstddef>
#include <cstdlib>
#include <new>

#include "support/allocator_replacement_spec.hpp"

namespace
{
  bool& allocation_failure_armed_impl()
  {
    static bool armed = false;
    return armed;
  }
}

bool& allocation_failure_armed()
{
  return allocation_failure_armed_impl();
}

void* operator new(std::size_t size) CXX14_SUPPORT_ALLOCATION_THROW_SPEC
{
  if (allocation_failure_armed())
    {
      allocation_failure_armed() = false;
      throw std::bad_alloc();
    }
  void* memory = std::malloc(size == 0 ? 1 : size);
  if (memory == 0)
    throw std::bad_alloc();
  return memory;
}

void operator delete(void* pointer) throw()
{
  std::free(pointer);
}
