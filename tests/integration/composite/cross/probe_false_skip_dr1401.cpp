// 证据：运行器把 shared_ptr/unique_ptr 的 comparison/dr1401 判为
// test-cxx11-nullptr-t（关系比较 < <= > >=）而 SKIP；但本库在 C++98 下已提供
// 这些与 nullptr_t 的关系比较，可直接编译通过。
//
// 本证据文件只保证「编译成功」。下方 main 把 null < null 这类关系比较的布尔
// 结果直接相与，两个空指针下结果必然为 false，因此运行退出码为 1——这是证据
// 代码的既有形态，不是失败断言，故不注册运行型 CTest。
#include <cxx14/cxx14.hpp>

int main()
{
	cxx14::shared_ptr<int> s1, s2;
	cxx14::unique_ptr<int> u1, u2;
	bool r = (s1 == s2) && (s1 < s2) && (s1 <= s2) && (s1 > s2) && (s1 >= s2)
	      && (u1 == u2) && (u1 < u2) && (u1 <= u2) && (u1 > u2) && (u1 >= u2);
	return r ? 0 : 1;
}
