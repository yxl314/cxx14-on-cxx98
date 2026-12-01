// D 类（不提供）：`mem_fun_ref` 在 C++11 被废弃、C++17 移除
// （docs/cxx14差分-02-STL.md §7）。本库按 P6 红线不实现/不转发；请用
// C++11 起提供的 `cxx14::mem_fn`。
#include <cxx14/functional/functional.hpp>

struct Widget
{
	void poke();
};

// NEG-EXPECT: not a member of|no member named|no type named|not declared|has not been declared
int main()
{
	cxx14::mem_fun_ref(&Widget::poke); // NEG-LINE: D 类 mem_fun_ref 不存在
	return 0;
}
