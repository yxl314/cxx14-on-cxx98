// ===========================================================================
// neg_carrier_over_aligned.cpp —— 载体就地存储不支持 >128 字节的对齐：必须
// 编译期拒绝，而不是把对象静默放在错位地址上（E.4）。
//
// 规格来源：《参考移动模块分析.md》E.4；实现：move_detail::align_holder 的
// 主模板故意没有 type，只有 1/2/4/8/16/32/64/128 八个对齐桶；__alignof__(T)
// 落在这八档之外时，实例化 aligned_buffer<T>（rvalue<T> 的成员）即报错。
//
// 注意：GCC 4.4 对 __attribute__((aligned(N))) 的“依赖表达式 N”会报错，所以
// 实现里每个桶写死字面量；本用例的 256 是字面量，GCC 4.4 可正常解析该类型。
// ===========================================================================
// NEG-EXPECT: no type named 'type'|align_holder<256

#include <cxx14/move/move.hpp>

struct OverAligned
{
	int x;
} __attribute__((aligned(256)));

int main()
{
	OverAligned v;
	v.x = 1;
	cxx14::rvalue<OverAligned> r(v); // NEG-LINE: >128 对齐的载体应被拒绝
	(void)r;
	return 0;
}
