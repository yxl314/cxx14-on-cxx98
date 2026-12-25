#include <cxx14/cstdint.hpp>

namespace
{

template <typename A, typename B>
struct same_type
{
  enum { value = 0 };
};

template <typename A>
struct same_type<A, A>
{
  enum { value = 1 };
};

}

static_assert(!same_type<cxx14::int32_t, ::int32_t>::value,
              "cxx14::int32_t must be the same type as host ::int32_t");
