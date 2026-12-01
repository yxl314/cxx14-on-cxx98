// D 类（不提供）：`not1` 在 C++11 被废弃、C++17 移除（docs/cxx14差分-02-STL.md
// §7）。本库按 P6 红线不实现/不转发；请用取反函数对象（logical_not / 自写谓词）。
#include <cxx14/functional/functional.hpp>

struct IsPos
{
	bool operator()(int x) const { return x > 0; }
};

// NEG-EXPECT: not a member of|no member named|not declared|has not been declared
int main()
{
	IsPos p;
	return cxx14::not1(p)(1) ? 0 : 1; // NEG-LINE: D 类 not1 不存在
}
