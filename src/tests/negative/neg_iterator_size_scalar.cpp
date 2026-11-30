// 范围访问契约：size/empty/data 只接受容器或数组；标量没有 size()，必须拒绝。
#include <cxx14/iterator/iterator.hpp>

// NEG-EXPECT: no matching function
int main()
{
	return cxx14::size(42); // NEG-LINE: 标量无 size()
}
