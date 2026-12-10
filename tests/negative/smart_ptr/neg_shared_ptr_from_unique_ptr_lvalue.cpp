// 负向用例：shared_ptr 只能接管 unique_ptr 右值，不能从左值“拷贝”所有权。
// C++98 移植用 rvalue<unique_ptr<T> > 表示右值来源；左值必须编译失败，
// 否则两个智能指针会同时认为自己拥有对象。
// NEG-EXPECT: no matching function|no matching constructor
#include <cxx14/smart_ptr/smart_ptr.hpp>
int main()
{
	cxx14::unique_ptr<int> u(new int(1));
	cxx14::shared_ptr<int> sp(u); // NEG-LINE: 左值 unique_ptr 不能被接管
	return sp.use_count();
}
