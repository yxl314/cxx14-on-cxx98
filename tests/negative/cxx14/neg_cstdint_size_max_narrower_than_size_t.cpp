#include <cxx14/cstddef.hpp>
#include <cxx14/cstdint.hpp>

static_assert(sizeof(SIZE_MAX) < sizeof(cxx14::size_t),
              "SIZE_MAX must match cxx14::size_t width");
