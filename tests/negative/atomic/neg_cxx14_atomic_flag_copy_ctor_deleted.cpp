#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic_flag a;
	cxx14::atomic_flag b(a);
	(void)b;
	return 0;
}
