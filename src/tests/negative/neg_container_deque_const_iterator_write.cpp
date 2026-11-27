// const deque 的 begin()/cbegin() 必须是 const_iterator，不能通过它写元素。
#include <cxx14/container/container.hpp>

// NEG-EXPECT: assignment of read-only|read-only location|no match
int main()
{
	const cxx14::deque<int> d(3, 1);
	*d.begin() = 2; // NEG-LINE: const_iterator 不能写
	return 0;
}
