#include <cxx14/iterator/iterator.hpp>

struct BeginOnlyRange
{
	int data[2];
	int* begin() { return data; }
};

int main()
{
	BeginOnlyRange r;
	int* last = cxx14::end(r);
	(void)last;
	return 0;
}
