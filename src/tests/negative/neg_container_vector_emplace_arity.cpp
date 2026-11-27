// cxx14::vector 的 emplace/emplace_back 用 0~8 元定长重载替代 GCC C++11 的
// 变参模板（C++98 无变参模板）。9 元调用必须编译失败（接口边界）。
#include <cxx14/container/container.hpp>

// NEG-EXPECT: no matching (member )?function|no matching function
int main()
{
	cxx14::vector<int> v;
	v.emplace_back(1, 2, 3, 4, 5, 6, 7, 8, 9); // NEG-LINE: 超过 8 元上限
	return static_cast<int>(v.size());
}
