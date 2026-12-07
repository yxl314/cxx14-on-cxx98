/* ===========================================================================
 * copy_n 输入迭代器分派补测（D11 缺口 algorithm-011）。
 *
 * 背景：第三轮 D11 变异回收发现 `copy_n` 只有指针/随机访问用例，**输入迭代器
 * （单遍）路径无测试**。本 TU 用宿主 `std::istream_iterator<int>`（C++98 可用
 * 的输入迭代器）+ `cxx14::back_inserter` 覆盖：
 *   - 单遍输入迭代器逐元素读取/写出（值、返回迭代器位置）；
 *   - n = 0 不触碰输入（流位置不变）；
 *   - 恰好消费 n 个输入（第 n+1 个仍可读）；
 *   - 与宿主 `std::copy_n` 对拍（同输入分别跑 cxx14 / std，结果逐项相同）。
 *
 * 红证据：对 include 树副本的 `copy_n` 循环体做语义变异（`*__result = *__first`
 * → `*__result = *__first + 1` 或循环边界反转）→ 本 TU FAIL；原实现 PASS。
 * =========================================================================== */

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/iterator/iterator.hpp>
#include <cxx14/container/container.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <sstream>
#include <vector>

namespace
{

typedef cxx14::vector<int> vec_type;

/* 宿主 std::istream_iterator 是单遍输入迭代器：copy_n 必须按输入迭代器语义
 * 逐元素前进，不得对同一元素重复解引用/回退。 */
TEST(CopyNInputIterator, ReadsExactCountFromIstream)
{
	std::istringstream is("11 22 33 44 55");
	std::istream_iterator<int> first(is);
	vec_type out;

	cxx14::copy_n(first, 3, cxx14::back_inserter(out));

	ASSERT_EQ(3u, out.size());
	EXPECT_EQ(11, out[0]);
	EXPECT_EQ(22, out[1]);
	EXPECT_EQ(33, out[2]);

	/* 恰好消费 3 个（istream_iterator 构造即预读 11；copy_n 消费 22/33/44）
	 * → 下一个可读值是 55，流未失效。 */
	std::istream_iterator<int> next(is);
	ASSERT_TRUE(next != std::istream_iterator<int>());
	EXPECT_EQ(55, *next);
}

TEST(CopyNInputIterator, ReturnsOutputIteratorAfterN)
{
	std::istringstream is("1 2 3 4");
	std::istream_iterator<int> first(is);
	vec_type out;
	out.resize(4, -1);

	vec_type::iterator end = cxx14::copy_n(first, 2, out.begin());

	EXPECT_EQ(out.begin() + 2, end);
	EXPECT_EQ(1, out[0]);
	EXPECT_EQ(2, out[1]);
	EXPECT_EQ(-1, out[2]); /* 未被写 */
	EXPECT_EQ(-1, out[3]);
}

TEST(CopyNInputIterator, ZeroCountDoesNotConsumeInput)
{
	std::istringstream is("7 8 9");
	std::istream_iterator<int> first(is);
	vec_type out;
	out.push_back(100);

	cxx14::back_insert_iterator<vec_type> end =
	    cxx14::copy_n(first, 0, cxx14::back_inserter(out));

	EXPECT_EQ(1u, out.size());
	EXPECT_EQ(100, out[0]);
	(void)end;

	/* 输入未被 copy_n 消费（istream_iterator 构造已预读 7 并缓存在 first 中）
	 * → 新迭代器读到 8。 */
	std::istream_iterator<int> next(is);
	ASSERT_TRUE(next != std::istream_iterator<int>());
	EXPECT_EQ(8, *next);
	EXPECT_EQ(7, *first); /* 原迭代器仍指向首个元素 */
}

TEST(CopyNInputIterator, HostStdCopyNParity)
{
	std::istringstream is_cxx("5 6 7 8 9");
	std::istringstream is_std("5 6 7 8 9");

	vec_type out_cxx;
	::std::vector<int> out_std;
	::std::copy(::std::istream_iterator<int>(is_std),
	            ::std::istream_iterator<int>(), ::std::back_inserter(out_std));

	cxx14::copy_n(::std::istream_iterator<int>(is_cxx), 5,
	              cxx14::back_inserter(out_cxx));

	ASSERT_EQ(out_std.size(), out_cxx.size());
	for (::std::size_t i = 0; i < out_std.size(); ++i)
		EXPECT_EQ(out_std[i], out_cxx[i]) << "index " << i;
}

TEST(CopyNInputIterator, CharFromIstream)
{
	std::istringstream is("abcdef");
	::std::string out;

	cxx14::copy_n(::std::istream_iterator<char>(is), 4,
	              cxx14::back_inserter(out));

	EXPECT_EQ("abcd", out);
}

} // namespace
