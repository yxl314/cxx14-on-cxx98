#include <cxx14/utility/utility.hpp>

struct non_copyable_element
{
	non_copyable_element() {}
	non_copyable_element(const non_copyable_element &) = delete;
	non_copyable_element &operator=(const non_copyable_element &) = delete;
};

void case_noncopyable_pair_copy_ctor()
{
	cxx14::pair<non_copyable_element, int> a;
	cxx14::pair<non_copyable_element, int> b(a);
}
