// D 类（不提供）：`uncaught_exception()` 在 C++17 被废弃、C++20 移除
// （docs/cxx14差分-02-STL.md §7）。本库按 P6 红线不实现/不转发；库内部需要
// 判断栈展开时直接调用宿主标准库 `::std::uncaught_exception()`。本用例证明
// `cxx14::uncaught_exception` 不存在。
#include <cxx14/error/error.hpp>

// NEG-EXPECT: not a member of|no member named|not declared|has not been declared
int main()
{
	return cxx14::uncaught_exception() ? 1 : 0; // NEG-LINE: D 类 uncaught_exception 不存在
}
