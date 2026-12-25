#include <cxx14/typeindex/typeindex.hpp>

#include <typeinfo>

void ti_neg_before_member()
{
	cxx14::type_index a(typeid(int));
	cxx14::type_index b(typeid(double));
	bool result = a.before(b);
	(void)result;
}
