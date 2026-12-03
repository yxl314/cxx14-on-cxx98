/* ===========================================================================
 * Phase 2 集成测试 · 日常调用线 10：bitset + 算法
 *
 * 真实场景：位图处理管道——埃拉托斯特尼筛法、位集合交并差、位计数与
 * 字符串化，再经算法对从位集还原的整数序列做排序/查找/统计。调用链跨
 * 5 个模块：
 *   bitset（bitset/set/reset/flip/test/count/all/any/none/to_string/运算符） +
 *   algorithm（sort/find/count_if/all_of/any_of/none_of/set_intersection） +
 *   container（vector） + functional（谓词/组合函子） + iterator（迭代器/距离）
 * 黑盒：只 include 伞头。
 * =========================================================================== */

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

#include <string>

namespace
{

struct IsMultipleOf
{
	int base;
	explicit IsMultipleOf(int b) : base(b) {}
	bool operator()(int v) const { return v % base == 0; }
};

struct LessThan
{
	int limit;
	explicit LessThan(int l) : limit(l) {}
	bool operator()(int v) const { return v < limit; }
};

} // namespace

TEST(IntegrationBitsetAlgo, SieveOfEratosthenes)
{
	const int limit = 512;
	cxx14::bitset<limit> composite;
	composite.reset();

	/* 筛法：2 起步，标记倍数（bitset 写入 + 算法无依赖）。 */
	for (int p = 2; p * p < limit; ++p)
	{
		if (!composite.test(p))
		{
			for (int m = p * p; m < limit; m += p)
			{
				composite.set(m);
			}
		}
	}

	int primes = 0;
	for (int i = 2; i < limit; ++i)
	{
		if (!composite.test(i))
		{
			++primes;
		}
	}
	EXPECT_EQ(97, primes); /* π(512) = 97 */
	EXPECT_EQ((size_t)(limit - 2 - 97), composite.count()); /* 0/1 不参与筛选 */
	EXPECT_FALSE(composite.all());
	EXPECT_TRUE(composite.any());
	EXPECT_FALSE(composite.none());
	EXPECT_TRUE(composite.test(4));
	EXPECT_FALSE(composite.test(7));

	/* 位集 -> 质数序列（container + iterator），再用算法统计。 */
	cxx14::vector<int> prime_list;
	for (int i = 2; i < limit; ++i)
	{
		if (!composite.test(i))
		{
			prime_list.push_back(i);
		}
	}
	ASSERT_EQ(97u, prime_list.size());
	EXPECT_EQ(2, prime_list.front());
	EXPECT_EQ(509, prime_list.back());
	EXPECT_EQ(97u, (size_t)cxx14::distance(prime_list.begin(), prime_list.end()));

	/* 质数序列本身有序：is_sorted + binary_search 查命中/未命中。 */
	EXPECT_TRUE(cxx14::is_sorted(prime_list.begin(), prime_list.end()));
	EXPECT_TRUE(cxx14::binary_search(prime_list.begin(), prime_list.end(), 257));
	EXPECT_FALSE(cxx14::binary_search(prime_list.begin(), prime_list.end(), 255));
	EXPECT_EQ(1u, cxx14::count_if(prime_list.begin(), prime_list.end(), IsMultipleOf(257)));
	EXPECT_EQ(0u, cxx14::count_if(prime_list.begin(), prime_list.end(), IsMultipleOf(4)));
}

TEST(IntegrationBitsetAlgo, BitsetOperatorsAndQueries)
{
	cxx14::bitset<32> a(0xF0F0F0F0UL);
	cxx14::bitset<32> b(0x0FF00FF0UL);

	cxx14::bitset<32> both = a & b;    /* 0x00F000F0 */
	cxx14::bitset<32> either = a | b;  /* 0xFFF0FFF0 */
	cxx14::bitset<32> diff = a ^ b;    /* 0xFF00FF00 */
	cxx14::bitset<32> flipped = ~a;    /* 0x0F0F0F0F */

	EXPECT_EQ((size_t)8, both.count());
	EXPECT_EQ((size_t)24, either.count());
	EXPECT_EQ((size_t)16, diff.count());
	EXPECT_EQ((size_t)16, flipped.count());
	EXPECT_EQ(0x00F000F0UL, both.to_ulong());
	EXPECT_EQ(0xFFF0FFF0UL, either.to_ulong());
	EXPECT_EQ(0xFF00FF00UL, diff.to_ulong());
	EXPECT_EQ(0x0F0F0F0FUL, flipped.to_ulong());

	/* 位集合比较与 shift。 */
	EXPECT_TRUE((cxx14::bitset<32>(1) << 5).to_ulong() == 32UL);
	EXPECT_TRUE((cxx14::bitset<32>(32) >> 5).to_ulong() == 1UL);
	EXPECT_TRUE(a == cxx14::bitset<32>(0xF0F0F0F0UL));
	EXPECT_TRUE(a != b);

	/* to_string：长度/字符集校验，再用算法统计 '1'。 */
	std::string bits = cxx14::bitset<16>(0xA5A5UL).to_string();
	EXPECT_EQ((size_t)16, bits.size());
	EXPECT_EQ((size_t)8, (size_t)cxx14::count(bits.begin(), bits.end(), '1'));
	EXPECT_EQ('1', bits[0]);
}

TEST(IntegrationBitsetAlgo, SetIntersectionFromBitmaps)
{
	/* 两个位图还原为有序整数集合，再用算法做集合交/查找。 */
	cxx14::bitset<32> low(0x0000FFFFUL);
	cxx14::bitset<32> high(0xFFFF0000UL);

	cxx14::vector<int> odds;
	cxx14::vector<int> evens;
	for (int i = 0; i < 32; ++i)
	{
		if (low.test(i))
		{
			odds.push_back(i);
		}
		if (high.test(i))
		{
			evens.push_back(i);
		}
	}
	ASSERT_EQ(16u, odds.size());
	ASSERT_EQ(16u, evens.size());
	EXPECT_TRUE(cxx14::none_of(odds.begin(), odds.end(), LessThan(0)));
	EXPECT_TRUE(cxx14::all_of(odds.begin(), odds.end(), LessThan(16)));

	/* 交集为空 + 并集 32 个 + 差集 = 各自。 */
	cxx14::vector<int> intersection(32);
	cxx14::vector<int>::iterator iend =
		cxx14::set_intersection(odds.begin(), odds.end(), evens.begin(), evens.end(),
								intersection.begin());
	EXPECT_EQ(0, (int)cxx14::distance(intersection.begin(), iend));

	cxx14::vector<int> unified(32);
	cxx14::vector<int>::iterator uend =
		cxx14::set_union(odds.begin(), odds.end(), evens.begin(), evens.end(), unified.begin());
	EXPECT_EQ(32, (int)cxx14::distance(unified.begin(), uend));
	EXPECT_TRUE(cxx14::is_sorted(unified.begin(), uend));
	EXPECT_EQ(2u, cxx14::count_if(unified.begin(), uend, IsMultipleOf(31))); /* 0 与 31 */
}
