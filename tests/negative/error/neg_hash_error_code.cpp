#include <cxx14/cxx14.hpp>

int main()
{
	cxx14::error_code ec(1, cxx14::generic_category());
	cxx14::hash<cxx14::error_code> hasher;
	return (int)hasher(ec);
}
