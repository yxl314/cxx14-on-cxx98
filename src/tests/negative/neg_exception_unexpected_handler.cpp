// D 类（不提供）：`unexpected_handler` 类型在 C++11 被废弃、C++17 移除
// （docs/cxx14差分-02-STL.md §7）。本库按 P6 红线不实现/不转发；detail/ 的
// Itanium ABI 布局镜像内部用等价函数指针类型 `void (*)()` 书写，不经由公共名。
#include <cxx14/error/error.hpp>

// NEG-EXPECT: not a member of|no member named|no type named|not declared|has not been declared
int main()
{
	cxx14::unexpected_handler h = 0; // NEG-LINE: D 类 unexpected_handler 不存在
	(void)h;
	return 0;
}
