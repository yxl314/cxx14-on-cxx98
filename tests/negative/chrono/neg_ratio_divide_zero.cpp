#include <cxx14/chrono/chrono.hpp>

int main()
{
	typedef cxx14::ratio_divide<cxx14::ratio<1, 2>,
				    cxx14::ratio<0, 1> > bad_t;
	bad_t b;
	(void)b;
	return 0;
}
