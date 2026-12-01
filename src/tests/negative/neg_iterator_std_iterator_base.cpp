// D 类（不提供）：`std::iterator` 基类在 C++17 被废弃、C++20 移除
// （docs/cxx14差分-02-STL.md §7）。本库按 P6 红线不实现/不转发，自研迭代器
// 直接声明五件套 typedef。本用例证明 `cxx14::iterator` 入口不存在。
#include <cxx14/iterator/iterator.hpp>

// NEG-EXPECT: does not name a template type|no template named|not a member of|not declared
int main()
{
	typedef cxx14::iterator<cxx14::input_iterator_tag, int> InputBase; // NEG-LINE: D 类基类不存在
	(void)sizeof(InputBase);
	return 0;
}
