// weak_ptr 不能从裸指针构造：libstdc++ 的 weak_ptr 只有接收
// shared_ptr/weak_ptr 的构造，没有 T* 构造（观察裸指针前须先变成
// shared_ptr，所有权语义才明确）。
// NEG-EXPECT: no matching function|no matching constructor
#include <cxx14/smart_ptr/smart_ptr.hpp>
int main()
{
	int* raw = new int(1);
	cxx14::weak_ptr<int> w(raw); // NEG-LINE: weak_ptr 没有裸指针构造
	delete raw;
	return 0;
}
