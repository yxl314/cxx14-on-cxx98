#include "unit/algorithm/exception_fallback_test_allocation.hpp"

#include <cstdlib>
#include <new>

#include "support/allocator_replacement_spec.hpp"

namespace algorithm_test_allocation
{

namespace
{

bool& failure_flag()
{
  static bool value = false;
  return value;
}

std::size_t& failure_threshold()
{
  static std::size_t value = 0;
  return value;
}

}

bool& failure_enabled() { return failure_flag(); }
std::size_t& failure_min_bytes() { return failure_threshold(); }

}

void* operator new(std::size_t size) CXX14_SUPPORT_ALLOCATION_THROW_SPEC
{
  if (algorithm_test_allocation::failure_enabled()
      && size >= algorithm_test_allocation::failure_min_bytes())
    throw std::bad_alloc();
  void* memory = std::malloc(size == 0 ? 1 : size);
  if (memory == 0) throw std::bad_alloc();
  return memory;
}

void operator delete(void* memory) throw()
{
  std::free(memory);
}

void* operator new[](std::size_t size) CXX14_SUPPORT_ALLOCATION_THROW_SPEC
{
  if (algorithm_test_allocation::failure_enabled()
      && size >= algorithm_test_allocation::failure_min_bytes())
    throw std::bad_alloc();
  void* memory = std::malloc(size == 0 ? 1 : size);
  if (memory == 0) throw std::bad_alloc();
  return memory;
}

void operator delete[](void* memory) throw()
{
  std::free(memory);
}
