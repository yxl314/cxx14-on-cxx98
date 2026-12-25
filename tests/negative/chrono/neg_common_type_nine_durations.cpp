#include <cxx14/chrono/chrono.hpp>

int main()
{
	typedef cxx14::common_type<
	    cxx14::chrono::seconds, cxx14::chrono::milliseconds,
	    cxx14::chrono::microseconds, cxx14::chrono::nanoseconds,
	    cxx14::chrono::minutes, cxx14::chrono::hours,
	    cxx14::chrono::seconds, cxx14::chrono::milliseconds,
	    cxx14::chrono::microseconds> bad_t;
	bad_t b;
	(void)b;
	return 0;
}
