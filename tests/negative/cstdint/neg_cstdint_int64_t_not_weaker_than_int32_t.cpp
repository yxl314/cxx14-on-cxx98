#include <cxx14/cstdint.hpp>

static_assert(alignof(cxx14::int64_t) < alignof(cxx14::int32_t),
              "int64_t must not be weaker-aligned than int32_t");
