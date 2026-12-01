// D 类（不提供）：`bind2nd` 在 C++11 被废弃、C++17 移除（docs/cxx14差分-02-STL.md
// §7）。本库按 P6 红线不实现/不转发；请用 C++11 起提供的 `cxx14::bind`。
#include <cxx14/functional/functional.hpp>

static int take2(int a, int b) { return a - b; }

// NEG-EXPECT: not a member of|no member named|not declared|has not been declared
int main()
{
	return cxx14::bind2nd(take2, 10)(3); // NEG-LINE: D 类 bind2nd 不存在
}
