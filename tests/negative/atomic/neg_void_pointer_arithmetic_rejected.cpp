#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic<void *> p(0);
	const void *old = p.fetch_add(1);
	(void)old;
	return 0;
}
