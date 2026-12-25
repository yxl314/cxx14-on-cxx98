#include <cxx14/utility/utility.hpp>

void case_const_assign()
{
	cxx14::pair<const int, int> a(1, 2);
	cxx14::pair<int, int> b(3, 4);
	a = b;
}
