#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic<int> a;
	cxx14::atomic_init(&a, 1);
	return 0;
}
