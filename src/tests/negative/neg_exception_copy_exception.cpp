// D 类（不提供）：`copy_exception` 在 C++11 被废弃、C++17 移除
// （docs/cxx14差分-02-STL.md §7）。本库按 P6 红线不实现/不转发。本用例证明
// `cxx14::copy_exception` 不存在（等价语义用 make_exception_ptr）。
#include <cxx14/error/error.hpp>
#include <stdexcept>

// NEG-EXPECT: not a member of|no member named|not declared|has not been declared
int main()
{
	cxx14::copy_exception(std::runtime_error("x")); // NEG-LINE: D 类 copy_exception 不存在
	return 0;
}
