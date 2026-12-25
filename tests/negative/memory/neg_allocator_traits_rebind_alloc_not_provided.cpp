#include <cxx14/memory/memory.hpp>

typedef cxx14::allocator_traits<cxx14::allocator<int> >::rebind_alloc<char>
    bad_rebind_alloc;
