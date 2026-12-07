// 探针 A（预期编译失败）：cxx14::reverse_iterator::operator-> 对“代理引用 +
// 自定义 operator->”的迭代器是 C++14 `&(operator*())`/addressof 语义：
// `__addressof(Proxy 临时)` 无法绑定 Proxy& → 实例化即硬错误。
#include "ProbeIt.inc"
#include <cxx14/iterator/iterator.hpp>
int main()
{
	int a[3] = {11, 22, 33};
	cxx14::reverse_iterator<ProxyIt> r(ProxyIt{a + 3});
	int* p = r.operator->();
	return p ? *p : 0;
}
