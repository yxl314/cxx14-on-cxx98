#include <cxx14/memory/memory.hpp>

void case_uninitialized_default_construct()
{
  int storage[1];
  cxx14::uninitialized_default_construct(storage, storage + 1);
}
