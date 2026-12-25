#include <cxx14/cstdint.hpp>

static_assert(sizeof(cxx14::intptr_t) < sizeof(void *),
              "intptr_t must be wide enough to hold a void*");
