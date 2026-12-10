// R04（B 类·需库补公开头）：cxx14 把定宽整型放在 cxx14::detail/platform/compiler/stdint.hpp
// （头注释明示"内部 detail，不新增公开头"），公开面只有少数几个被 atomic/chrono 顺手
// 用 using 提升（size_t/int64_t/uint64_t/uintptr_t/intptr_t 可用），而
// uint32_t/int32_t/uint8_t/... 与 max_align_t 无公开路径。CQ 保留宿主
// <cstdint>/<cstddef> 整组（同一设施不混用）。
// 编译：g++ -std=c++11 -I<worktree>/include -fsyntax-only r04_no_public_cstdint_cstddef.cpp
#include <cxx14/cxx14.hpp>
int main() {
	cxx14::uint32_t u32 = 0;	// EXPECTED: no public cxx14::uint32_t
	cxx14::max_align_t* ma = 0;	// EXPECTED: no public cxx14::max_align_t
	(void)u32; (void)ma;
}
