// 32-bit public API smoke: chrono clock/duration arithmetic.
#include <cxx14/chrono/chrono.hpp>

int main()
{
	cxx14::chrono::milliseconds ms(3);
	if (ms.count() != 3)
		return 1;
	cxx14::chrono::nanoseconds ns =
	    cxx14::chrono::duration_cast<cxx14::chrono::nanoseconds>(ms);
	if (ns.count() != 3000000)
		return 2;

	cxx14::chrono::steady_clock::time_point start =
	    cxx14::chrono::steady_clock::now();
	volatile unsigned long spin = 0;
	cxx14::chrono::microseconds elapsed(0);
	while (elapsed.count() < 500)
	{
		++spin;
		elapsed = cxx14::chrono::duration_cast<cxx14::chrono::microseconds>(
		    cxx14::chrono::steady_clock::now() - start);
	}
	if (elapsed.count() < 500)
		return 3;
	(void)spin;
	return 0;
}
