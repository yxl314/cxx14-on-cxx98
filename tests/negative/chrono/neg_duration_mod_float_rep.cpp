#include <cxx14/chrono/chrono.hpp>

int main()
{
	cxx14::chrono::duration<double> d(10.0);
	d %= 3.0;
	return 0;
}
