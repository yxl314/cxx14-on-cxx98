// D 类（不提供）：`rel_ops` 命名空间在 C++20 被废弃（docs/cxx14差分-02-STL.md
// §7）。本库按 P6 红线不实现/不转发。本用例证明 `cxx14::rel_ops` 不存在。
#include <cxx14/utility/utility.hpp>

// NEG-EXPECT: not a namespace-name|no namespace named|not a member of|not declared|expected namespace name
int main()
{
	using namespace cxx14::rel_ops; // NEG-LINE: D 类 rel_ops 命名空间不存在
	return 0;
}
