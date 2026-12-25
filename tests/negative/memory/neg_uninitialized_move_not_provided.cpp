#include <cxx14/memory/memory.hpp>

void case_uninitialized_move()
{
  int src[1];
  src[0] = 7;
  int dst[1];
  cxx14::uninitialized_move(src, src + 1, dst);
}
