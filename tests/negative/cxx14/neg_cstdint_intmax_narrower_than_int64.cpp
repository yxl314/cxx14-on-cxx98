#include <cxx14/cstdint.hpp>

static_assert(sizeof(cxx14::intmax_t) < sizeof(cxx14::int64_t),
              "intmax_t must not be narrower than int64_t");
