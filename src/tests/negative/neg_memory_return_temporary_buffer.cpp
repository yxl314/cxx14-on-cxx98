// ===========================================================================
// neg_memory_return_temporary_buffer.cpp —— return_temporary_buffer 属 D 类（不提供）
//
// 规格来源：docs/cxx14差分-03-智能指针.md §4 / docs/cxx14模拟-03-智能指针.md §4
//   `get_temporary_buffer` / `return_temporary_buffer` C++17 废弃 → D 类不模拟。
// 本库不提供临时缓冲区设施；对 `cxx14::return_temporary_buffer` 的引用必须
// 编译失败（宿主 `::std::return_temporary_buffer` 与 cxx14 无关）。
// 对偶用例：neg_memory_get_temporary_buffer.cpp。
// ===========================================================================
// NEG-EXPECT: is not a member|no member named

#include <cxx14/memory/memory.hpp>

int main()
{
	int* p = 0;
	cxx14::return_temporary_buffer(p); // NEG-LINE: return_temporary_buffer 不提供
	return 0;
}
