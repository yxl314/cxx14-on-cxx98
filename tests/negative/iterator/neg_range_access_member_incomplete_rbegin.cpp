#include <cxx14/iterator/iterator.hpp>

struct incomplete_element;

struct IncompleteReverseRange
{
	int* begin();
	int* end();
	incomplete_element rbegin();
	incomplete_element rend();
};

int main()
{
	IncompleteReverseRange r;
	(void)cxx14::rbegin(r);
	return 0;
}
