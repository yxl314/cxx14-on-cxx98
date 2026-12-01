// D 类（不提供）：`ptr_fun` 在 C++11 被废弃、C++17 移除（docs/cxx14差分-02-STL.md
// §7）。本库按 P6 红线不实现/不转发（函数对象直接传给算法即可）。
#include <cxx14/functional/functional.hpp>

static int twice(int x) { return 2 * x; }

// NEG-EXPECT: not a member of|no member named|not declared|has not been declared
int main()
{
	return cxx14::ptr_fun(twice)(1); // NEG-LINE: D 类 ptr_fun 不存在
}
