#include <cxx14/cstddef.hpp>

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

static_assert(!same_type<cxx14::size_t, decltype(sizeof(0))>::value,
              "cxx14::size_t must name the host size_t type");
