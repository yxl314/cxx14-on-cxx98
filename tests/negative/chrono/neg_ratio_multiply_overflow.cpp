#include <cxx14/chrono/chrono.hpp>

namespace
{
const cxx14::intmax_t k_max = cxx14::intmax_t(cxx14::uint64_t(-1) >> 1);
}

int main()
{
	typedef cxx14::ratio_multiply<cxx14::ratio<k_max, 1>,
				      cxx14::ratio<2, 1> > bad_t;
	bad_t b;
	(void)b;
	return 0;
}
