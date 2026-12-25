#include <cxx14/utility/utility.hpp>

struct neg_pair_derived : cxx14::pair<int, long>
{
	void swap(cxx14::pair<int, long>&) override {}
};
