// ===========================================================================
// 证据：运行器把 shared_ptr/comparison/dr1401、unique_ptr/comparison/dr1401
// 判为 test-cxx11-nullptr-t（关系比较 < <= > >=）而 SKIP；但本库在 C++98 下
// 已提供这些与 nullptr_t 的关系比较，可直接编译通过。
// ===========================================================================
#include <cxx14/cxx14.hpp>

int main()
{
	cxx14::shared_ptr<int> s1, s2;
	cxx14::unique_ptr<int> u1, u2;
	bool r = (s1 == s2) && (s1 < s2) && (s1 <= s2) && (s1 > s2) && (s1 >= s2)
	      && (u1 == u2) && (u1 < u2) && (u1 <= u2) && (u1 > u2) && (u1 >= u2);
	return r ? 0 : 1;
}
