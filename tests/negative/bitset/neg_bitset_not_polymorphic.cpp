#include <cxx14/bitset/bitset.hpp>

int main()
{
	cxx14::bitset<8> b;
	(void)dynamic_cast<void *>(&b);
	return 0;
}
