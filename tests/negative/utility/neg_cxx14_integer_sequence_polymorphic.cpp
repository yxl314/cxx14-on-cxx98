#include <cxx14/utility/utility.hpp>

void case_integer_sequence_polymorphic()
{
	typedef cxx14::make_integer_sequence<int, 3>::type encoding;
	cxx14::integer_sequence<int, encoding> value;
	(void)dynamic_cast<void*>(&value);
}
