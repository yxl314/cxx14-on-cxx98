#include <cxx14/atomic/atomic.hpp>
#include <cxx14/cstddef.hpp>

static_assert(alignof(cxx14::atomic<long long>) > alignof(cxx14::max_align_t),
              "standard atomic types must not be over-aligned beyond max_align_t");
