#include <cxx14/memory/memory.hpp>

static_assert(!noexcept(cxx14::get_pointer_safety()),
              "get_pointer_safety must be noexcept (GCC 6.4 memory:147)");

int main() { return 0; }
