#include <cxx14/utility/utility.hpp>

void case_tuple_size_pair_polymorphic()
{
	cxx14::tuple_size<cxx14::pair<int, long> > value;
	(void)dynamic_cast<void*>(&value);
}
