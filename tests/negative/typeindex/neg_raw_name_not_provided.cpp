#include <cxx14/typeindex/typeindex.hpp>

#include <typeinfo>

void ti_neg_raw_name()
{
	const char *raw = cxx14::type_index(typeid(int)).raw_name();
	(void)raw;
}
