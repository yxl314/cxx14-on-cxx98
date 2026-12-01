// D 类（不提供）：`random_shuffle` 在 C++14 被废弃、C++17 移除
// （docs/cxx14差分-02-STL.md §7）。本库按 P6 红线不实现/不转发；随机重排请用
// C++11 起提供的 `cxx14::shuffle`。本用例证明 `cxx14::random_shuffle` 不存在。
#include <cxx14/algorithm/algorithm.hpp>

// NEG-EXPECT: not a member of|no member named|not declared|has not been declared
int main()
{
	int a[3] = {1, 2, 3};
	cxx14::random_shuffle(a, a + 3); // NEG-LINE: D 类 random_shuffle 不存在
	return 0;
}
