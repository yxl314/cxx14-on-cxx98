// C++14 [thread.thread.class]：thread 不可拷贝构造（GCC 6.4 原文
// `thread(thread&) = delete; thread(const thread&) = delete;`）。
// C++98 用私有未定义声明表达同一拒绝。
#include <cxx14/concurrency/concurrency.hpp>

// NEG-EXPECT: is private
void noop() { }

int main()
{
	cxx14::thread t1(noop);
	cxx14::thread t2(t1); // NEG-LINE: thread 拷贝构造必须编译失败
	t1.join();
	return 0;
}
