// 探针 B（应编译运行）：现代 std::reverse_iterator::operator-> 用
// `_S_to_pointer(__tmp)`（C++20 语义），对同一迭代器返回真实元素指针 int*。
#include "ProbeIt.inc"
#include <cstdio>
int main()
{
	int a[3] = {11, 22, 33};
	std::reverse_iterator<ProxyIt> r(ProxyIt{a + 3});
	int* p = r.operator->();
	std::printf("std arrow=%d\n", *p);
	return *p == 33 ? 0 : 1;
}
