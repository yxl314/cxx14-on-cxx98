#include <cxx14/chrono/chrono.hpp>

int main()
{
	cxx14::chrono::seconds s = cxx14::chrono::floor<cxx14::chrono::seconds>(
	    cxx14::chrono::milliseconds(1500));
	(void)s;
	return 0;
}
