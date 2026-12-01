// D 类（不提供）：`not2` 在 C++11 被废弃、C++17 移除（docs/cxx14差分-02-STL.md
// §7）。本库按 P6 红线不实现/不转发；请用取反函数对象（logical_not / 自写谓词）。
#include <cxx14/functional/functional.hpp>

struct Less
{
	bool operator()(int a, int b) const { return a < b; }
};

// NEG-EXPECT: not a member of|no member named|not declared|has not been declared
int main()
{
	Less p;
	return cxx14::not2(p)(1, 2) ? 0 : 1; // NEG-LINE: D 类 not2 不存在
}
