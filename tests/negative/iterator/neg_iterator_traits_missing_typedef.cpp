#include <cxx14/iterator/iterator.hpp>

struct SparseIter
{
	typedef int value_type;
	typedef long difference_type;
};

int main()
{
	typedef cxx14::iterator_traits<SparseIter>::pointer P;
	P p = 0;
	(void)p;
	return 0;
}
