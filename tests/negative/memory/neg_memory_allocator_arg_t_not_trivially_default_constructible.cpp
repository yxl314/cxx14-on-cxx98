#include <cxx14/memory/memory.hpp>

static_assert(!cxx14::is_trivially_default_constructible<cxx14::allocator_arg_t>::value,
              "allocator_arg_t default ctor must stay defaulted");

int main() { return 0; }
