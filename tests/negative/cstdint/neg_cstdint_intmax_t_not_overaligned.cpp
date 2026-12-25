#include <cxx14/cstddef.hpp>
#include <cxx14/cstdint.hpp>

static_assert(alignof(cxx14::intmax_t) > alignof(cxx14::max_align_t),
              "intmax_t must not be over-aligned beyond max_align_t");
