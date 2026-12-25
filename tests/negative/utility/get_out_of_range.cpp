#include <cxx14/utility/utility.hpp>

void case_get2()
{
	cxx14::pair<int, int> p(1, 2);
	(void)cxx14::get<2>(p);
}
