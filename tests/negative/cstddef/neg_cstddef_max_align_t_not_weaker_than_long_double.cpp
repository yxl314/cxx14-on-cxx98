#include <cxx14/cstddef.hpp>

static_assert(alignof(cxx14::max_align_t) < alignof(long double),
              "max_align_t must be at least as aligned as long double");
