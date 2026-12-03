// ===========================================================================
// neg_carrier_over_aligned.cpp —— 载体就地存储只接受 1..256 对齐桶：超出范围
// 的对齐必须在实例化期编译期拒绝，而不是把对象静默放在错位地址上（E.4）。
//
// 契约来源（P21 统一对齐存储后）：move 载体的就地存储统一为
// detail::aligned_buffer<T>（<cxx14/detail/aligned_buffer.hpp>），底层复用规范
// cxx14::aligned_storage<sizeof(T), alignof(T)>；对齐桶为
// 1/2/4/8/16/32/64/128/256，主模板 aligned_storage_impl 只声明不定义，
// 对齐落在桶外（>256）时实例化 aligned_storage::type 即编译期报
// 「invalid use of incomplete type / implicit instantiation of undefined
// template」——不会静默错位，也不回退到堆分配。
//
// 与旧用例的差异（P21 前）：旧约束是“旧 carrier 只到 128 对齐”，当时
// aligned(256) 即触发失败；P21 起 256 档已支持，故本用例改用 512 触发同一条
// 真实约束（负向用例保留，不是删除）。1..256（含 over-aligned 256 档）的正向
// 覆盖在 src/tests/unit/move/move_align_test.cpp 的 A256 用例。
//
// 实现里每个对齐桶写死字面量（GCC 4.4 不接受 __attribute__((aligned(N))) 的
// 依赖表达式），本用例的 512 同样是字面量，GCC 4.4 可正常解析该类型。
// ===========================================================================
// NEG-EXPECT: (incomplete type|undefined template).*aligned_storage_impl<512

#include <cxx14/move/move.hpp>

struct OverAligned512
{
	int x;
} __attribute__((aligned(512)));

int main()
{
	OverAligned512 v;
	v.x = 1;
	cxx14::rvalue<OverAligned512> r(v); // NEG-LINE: >256 对齐落在桶外，应被拒绝
	(void)r;
	return 0;
}
