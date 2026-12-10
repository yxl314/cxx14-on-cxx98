/* utility 契约测试：make_integer_sequence/make_index_sequence 的大 N 边界——
 * 惰性区间编码（只存起值+长度，元素 I 由 O(1) 算术取得），默认 -ftemplate-depth 下
 * N=16384 可用（与 std C++14 同规模）；编译期若重新出现实例化深度/ICE 问题即构建失败。 */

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
