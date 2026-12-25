#include <cstddef>
#include <cstdlib>
#include <new>

#include "support/allocator_replacement_spec.hpp"

namespace
{
  unsigned long g_new_calls = 0;
}

unsigned long rvalue_test_new_calls()
{
  return g_new_calls;
}

void* operator new(std::size_t size) CXX14_SUPPORT_ALLOCATION_THROW_SPEC
{
  ++g_new_calls;
  void* raw = std::malloc(size == 0 ? 1 : size);
  if (raw == 0)
  {
    throw std::bad_alloc();
  }
  return raw;
}

void* operator new[](std::size_t size) CXX14_SUPPORT_ALLOCATION_THROW_SPEC
{
  void* raw = std::malloc(size == 0 ? 1 : size);
  if (raw == 0)
  {
    throw std::bad_alloc();
  }
  return raw;
}

void operator delete(void* raw) throw()
{
  std::free(raw);
}

void operator delete[](void* raw) throw()
{
  std::free(raw);
}
