#include <cxx14/bitset/bitset.hpp>

int main()
{
	cxx14::bitset<8> b;
	cxx14::bitset<8>::reference r = b[0];
	(void)dynamic_cast<void *>(&r);
	return 0;
}
