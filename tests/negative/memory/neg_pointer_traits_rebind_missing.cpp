#include <cxx14/memory/memory.hpp>

struct NoRebindPtr
{
  typedef int element_type;
  int *raw;
};

typedef cxx14::pointer_traits<NoRebindPtr>::rebind<char>::other bad_ptr;
