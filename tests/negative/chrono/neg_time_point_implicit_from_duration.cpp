#include <cxx14/chrono/chrono.hpp>

int main()
{
	cxx14::chrono::system_clock::time_point tp =
	    cxx14::chrono::seconds(1);
	(void)tp;
	return 0;
}
