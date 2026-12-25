#include <cxx14/cstdint.hpp>

static_assert(alignof(cxx14::intptr_t) < alignof(void *),
              "intptr_t must be at least as aligned as void*");
