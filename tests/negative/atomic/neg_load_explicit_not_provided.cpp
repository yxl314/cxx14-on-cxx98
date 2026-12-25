#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic<int> a(0);
	const int v = cxx14::atomic_load_explicit(&a, 5);
	(void)v;
	return 0;
}
