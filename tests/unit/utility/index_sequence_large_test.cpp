/* ===========================================================================
 * utility 契约测试：make_integer_sequence/make_index_sequence 的大 N 边界。
 *
 * 历史逃逸点（BUG-UTILITY-005，P1）：旧实现把 GCC 6.4 的 O(log N) 包展开结构
 * 移植成“逐元素递归”，实例化深度 O(N) 撞默认模板深度——GCC N≥897 硬错、
 * clang N≥1022 硬错、clang-18 在 N=1024 直接 ICE/SIGSEGV。修复后改**惰性区间
 * 编码**（只存起值+长度，元素 I 由 O(1) 算术取得），默认 -ftemplate-depth 下
 * N=16384 可用（与 std C++14 同规模）。
 *
 * 本 TU 即回归：编译期若重新出现深度/ICE 问题 → 构建失败（先红后绿）。
 * 验证资源上限（编译时间/内存，timeout + ulimit）见契约文件 §5 与报告。
 * =========================================================================== */

#include <cxx14/utility/utility.hpp>

#include <gtest/gtest.h>

#include <cstddef>

namespace
{

enum
{
	kLargeN = 16384
};

} // namespace

TEST(UtilityIndexSequenceLarge, MakeIndexSequence16384)
{
	typedef cxx14::make_index_sequence<kLargeN>::type S;

	/* 长度 O(1)，不随 N 物化元素表 */
	EXPECT_EQ((std::size_t)kLargeN, (std::size_t)cxx14::tuple_size<S>::value);

	/* 首/中/末元素值（元素由 tuple_element 的 O(1) 算术取得） */
	EXPECT_EQ(0, ((int)cxx14::seq_at<S, 0>::value));
	EXPECT_EQ(8192, ((int)cxx14::seq_at<S, 8192>::value));
	EXPECT_EQ(kLargeN - 1, ((int)cxx14::seq_at<S, kLargeN - 1>::value));

	/* 元素类型契约在大 N 下仍成立 */
	EXPECT_TRUE((cxx14::is_same<
	             cxx14::seq_at<S, kLargeN - 1>::value_type, std::size_t>::value));
}

TEST(UtilityIndexSequenceLarge, MakeIntegerSequence16384)
{
	typedef cxx14::make_integer_sequence<int, kLargeN>::type S;

	EXPECT_EQ((std::size_t)kLargeN, (std::size_t)cxx14::tuple_size<S>::value);
	EXPECT_EQ(0, ((int)cxx14::seq_at<S, 0>::value));
	EXPECT_EQ(8189, ((int)cxx14::seq_at<S, 8189>::value));
	EXPECT_EQ(kLargeN - 1, ((int)cxx14::seq_at<S, kLargeN - 1>::value));
}

/* 序列包装（integer_sequence/index_sequence）在大 N 下只做 O(1) 适配 */
TEST(UtilityIndexSequenceLarge, WrappedSequence16384)
{
	typedef cxx14::make_index_sequence<kLargeN>::type S;
	typedef cxx14::integer_sequence<std::size_t, S> W;
	typedef cxx14::index_sequence<S> IW;

	EXPECT_EQ((std::size_t)kLargeN, W::size);
	EXPECT_EQ((std::size_t)kLargeN, IW::size);
	EXPECT_TRUE((cxx14::is_same<W::value_type, std::size_t>::value));
	EXPECT_EQ(kLargeN - 1, ((int)cxx14::seq_at<S, kLargeN - 1>::value));
}
