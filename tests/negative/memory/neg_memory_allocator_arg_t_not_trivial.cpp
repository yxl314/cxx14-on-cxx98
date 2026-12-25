#include <cxx14/memory/memory.hpp>

static_assert(!cxx14::is_trivial<cxx14::allocator_arg_t>::value,
              "allocator_arg_t must stay trivial (GCC 6.4 = default)");

int main() { return 0; }
