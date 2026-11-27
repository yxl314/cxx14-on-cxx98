// C++14 std::deque 没有 vector 风格的 reserve/capacity 接口；C++98 改造版不得
// 误加这些成员（否则会诱导用户写出与标准 deque 不兼容的代码）。
#include <cxx14/container/container.hpp>

// NEG-EXPECT: has no member|no member named
int main()
{
	cxx14::deque<int> d;
	d.reserve(10); // NEG-LINE: deque 没有 reserve
	return 0;
}
