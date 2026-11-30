// packaged_task 不可拷贝（GCC: packaged_task(const packaged_task&) = delete）。
// NEG-EXPECT: private|is private|私有|declared
#include <cxx14/concurrency/concurrency.hpp>

int main()
{
	cxx14::packaged_task<int()> pt;
	cxx14::packaged_task<int()> pt2(pt); // NEG-LINE: 拷贝构造必须失败
	(void)pt2;
	return 0;
}
