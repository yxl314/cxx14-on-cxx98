#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic_flag f = ATOMIC_FLAG_INIT;
	(void)f;
	return 0;
}
