// reverse_iterator 保留底层迭代器的 const 性：const int* 的反向迭代器不可写。
#include <cxx14/iterator/iterator.hpp>

// NEG-EXPECT: assignment of read-only location|read-only
int main()
{
	const int arr[3] = {1, 2, 3};
	cxx14::reverse_iterator<const int*> r(arr + 3);
	*r = 9; // NEG-LINE: 底层是 const int*
	return 0;
}
