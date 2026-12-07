#include <cxx14/atomic/atomic.hpp>
int main()
{
	cxx14::atomic<int> a(0);
	cxx14::atomic<void *> p(0);
	return a.fetch_add(1) + (int)(long)p.load();
}
