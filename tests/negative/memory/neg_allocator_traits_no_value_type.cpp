#include <cxx14/memory/memory.hpp>

struct NoValueTypeAlloc
{
};

typedef cxx14::allocator_traits<NoValueTypeAlloc>::value_type bad_value_type;
