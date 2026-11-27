// ===========================================================================
// neg_weak_ptr_from_raw.cpp —— weak_ptr 不能从裸指针构造
//
// 规格来源：GCC 6.4 bits/shared_ptr.h 的 weak_ptr 只有
//   weak_ptr(const shared_ptr<_Tp1>&) / weak_ptr(const weak_ptr<_Tp1>&)
// 两个接受外部对象的构造；没有 T* 构造（裸指针的观察者必须先变成
// shared_ptr，所有权语义才明确）。C++11/98 行为一致。
// ===========================================================================
// NEG-EXPECT: no matching function|no matching constructor
#include <cxx14/smart_ptr/smart_ptr.hpp>
int main()
{
	int* raw = new int(1);
	cxx14::weak_ptr<int> w(raw); // NEG-LINE: weak_ptr 没有裸指针构造
	delete raw;
	return 0;
}
