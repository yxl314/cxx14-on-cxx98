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

typedef decltype(static_cast<int *>(0) - static_cast<int *>(0)) host_ptrdiff;

static_assert(!same_type<cxx14::ptrdiff_t, host_ptrdiff>::value,
              "cxx14::ptrdiff_t must name the host ptrdiff_t type");
