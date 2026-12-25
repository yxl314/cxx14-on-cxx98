#include <cxx14/utility/utility.hpp>

void case_piecewise_construct_tag_polymorphic()
{
	cxx14::piecewise_construct_t value;
	(void)dynamic_cast<void*>(&value);
}
