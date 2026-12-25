#include <cxx14/cstdint.hpp>

static_assert(INT64_MAX > 9223372036854775807LL,
              "INT64_MAX must equal 2^63-1");
