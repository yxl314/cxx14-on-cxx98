#include <cxx14/chrono/chrono.hpp>

namespace
{
const cxx14::intmax_t k_max = cxx14::intmax_t(cxx14::uint64_t(-1) >> 1);
const cxx14::intmax_t k_near = k_max - 1;
}

int main()
{
	typedef cxx14::ratio_add<cxx14::ratio<1, k_max>,
				 cxx14::ratio<1, k_near> > bad_t;
	bad_t b;
	(void)b;
	return 0;
}
