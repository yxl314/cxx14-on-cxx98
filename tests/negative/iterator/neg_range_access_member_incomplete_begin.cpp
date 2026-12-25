#include <cxx14/iterator/iterator.hpp>

struct incomplete_element;

struct IncompleteMemberRange
{
	incomplete_element begin();
	incomplete_element end();
};

int main()
{
	IncompleteMemberRange r;
	(void)cxx14::begin(r);
	return 0;
}
