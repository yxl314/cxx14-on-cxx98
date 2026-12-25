#include <cxx14/utility/utility.hpp>

void case_get_type_ambiguous()
{
	cxx14::pair<int, int> p(1, 2);
	(void)cxx14::get<int>(p);
}
