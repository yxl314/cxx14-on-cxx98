// C++17 [unord.req]/[assoc.req]：node handle、extract/merge/contains 属 C++17/20，
// 本库按约定不实现（C++14 公开面不含），调用必须编译失败。
#include <cxx14/container/container.hpp>

// NEG-EXPECT: no member named|has no member
int main()
{
	cxx14::set<int> s;
	s.extract(1); // NEG-LINE: C++17 extract 未实现，应无此成员
	return 0;
}
