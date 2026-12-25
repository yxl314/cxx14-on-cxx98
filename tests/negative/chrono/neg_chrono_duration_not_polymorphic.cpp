#include <cxx14/chrono/chrono.hpp>

int main()
{
	cxx14::chrono::duration<int> d(1);
	(void)dynamic_cast<void *>(&d);
	return 0;
}
