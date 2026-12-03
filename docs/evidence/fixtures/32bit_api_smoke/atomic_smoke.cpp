// 32-bit public API smoke: atomic<int>/atomic_flag (C++98).
#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic<int> a(1);
	if (a.load() != 1)
		return 1;
	a.store(5);
	if (a.load() != 5)
		return 2;
	if (a.fetch_add(2) != 5)
		return 3;
	if (a.load() != 7)
		return 4;
	int expected = 7;
	if (!a.compare_exchange_strong(expected, 11))
		return 5;
	if (a.load() != 11)
		return 6;
	expected = 0;
	if (a.compare_exchange_strong(expected, 12))
		return 7;
	if (expected != 11)
		return 8;
	cxx14::atomic_flag f;
	if (f.test_and_set())
		return 9;
	if (!f.test_and_set())
		return 10;
	f.clear();
	if (f.test_and_set())
		return 11;
	return 0;
}
