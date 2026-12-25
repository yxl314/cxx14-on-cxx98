#include <cxx14/typeindex/typeindex.hpp>

#include <iostream>
#include <typeinfo>

void ti_neg_operator_stream()
{
	std::cout << cxx14::type_index(typeid(int));
}
