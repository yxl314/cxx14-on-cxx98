// promise 不可拷贝（GCC: promise(const promise&) = delete；本库私有未定义声明）。
// NEG-EXPECT: private|is private|私有|declared
#include <cxx14/concurrency/concurrency.hpp>

int main()
{
	cxx14::promise<int> p;
	cxx14::promise<int> q(p); // NEG-LINE: 拷贝构造必须失败
	(void)q;
	return 0;
}
