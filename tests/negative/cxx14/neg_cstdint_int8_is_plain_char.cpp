#include <cxx14/cstdint.hpp>
#include <cxx14/type_traits/type_traits.hpp>

static_assert(cxx14::is_same<cxx14::int8_t, char>::value,
              "int8_t must be distinct from plain char");
