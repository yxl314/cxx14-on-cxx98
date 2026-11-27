// ===========================================================================
// neg_container_list_copy_moveonly.cpp —— list 拷贝构造要求元素可拷贝
//
// 本库 C++98 列表的拷贝构造走逐元素拷贝（与 GCC list(const list&) 相同）；
// 元素把拷贝构造设为私有后不可拷贝，因此 list<M> 的拷贝构造实例化必须失败，
// 而不是静默按位复制。
// ===========================================================================
// NEG-EXPECT: is private|no match|deleted

#include <cxx14/container/container.hpp>

struct M
{
	M() { }
	M(const cxx14::tag<M> &) { }
	bool operator==(const M &) const { return true; }

private:
	M(const M &); // NEG-LINE: GCC4.4 把“不可访问”诊断落在声明处
	M &operator=(const M &);
};

int main()
{
	cxx14::list<M> a;
	cxx14::list<M> b(a); // M 不可拷贝，list<M> 拷贝构造应失败
	return 0;
}
