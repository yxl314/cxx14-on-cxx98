#include <cxx14/utility/utility.hpp>

void case_index_sequence_polymorphic()
{
	cxx14::index_sequence<cxx14::make_index_sequence<3>::type> value;
	(void)dynamic_cast<void*>(&value);
}
