// D 类（不提供）：`unary_function` 基类在 C++11 被废弃、C++17 移除
// （docs/cxx14差分-02-STL.md §7）。本库按 P6 红线不实现/不转发；自定义函数
// 对象直接写 first_argument_type/result_type 等成员 typedef。
#include <cxx14/functional/functional.hpp>

// NEG-EXPECT: does not name a template type|no template named|not a member of|not declared
int main()
{
	typedef cxx14::unary_function<int, int> Base; // NEG-LINE: D 类 unary_function 不存在
	(void)sizeof(Base);
	return 0;
}
