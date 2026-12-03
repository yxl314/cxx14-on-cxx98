/* ===========================================================================
 * algorithm 复杂度契约实测 —— **被测 cxx14 侧**（-std=c++98）。
 *
 * 背景（历史逃逸缺陷）：本模块曾出现 3 条复杂度退化（sort O(n²)、
 * stable_sort O(n²)、nth_element 用全排序），修复后比较次数与 std 逐字节相同
 * 但普通黑盒测试无法发现「下次又退化」——本 TU 把复杂度契约变成可执行断言：
 *
 *   对 42 组场景（排序族/堆族/nth_element/二分/归并/集合/极值/查找/划分/
 *   复制/数值/排列）分别统计 cxx14 与 std 的
 *      primary = 比较 / 谓词调用 / 二元运算次数；
 *      aux     = 写入 / 拷贝 / swap 次数；
 *   断言：
 *     ① 两侧计数**同阶**（cxx14 ≤ 10×std + 松弛 且 std ≤ 10×cxx14 + 松弛）——
 *        O(n²) 冒充 O(n log n) 会以数十倍差距被当场抓住；
 *     ② 语义确定的结果 checksum 与 std 逐位相同（顺带覆盖大规模正确性）；
 *     ③ 打印实测表（reports/test-rewrite-algorithm.md 的复杂度表数据源）。
 *
 * 36 组以上场景用 Tracked 计次元素 + 指针计数器谓词，测量不依赖墙钟时间，
 * 因此在六机（含慢速 centos6）上稳定可复现。
 * =========================================================================== */

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/algorithm/algorithm.hpp>

#include <gtest/gtest.h>

#include <cstdio>

#include "complexity_cases.hpp"

#define ALG cxx14
#include "complexity_scenarios.inc"
#undef ALG

namespace
{

struct TT_CPLX_CASE
{
	const char *name;
	void (*run)(long *, long *, unsigned long *);
	int check;
};

#define TTC_CASE(__nm, __fn, __check) {#__nm, __fn, __check},
static const TT_CPLX_CASE tt_local_table[] = {
    TT_COMPLEXITY_SCENARIOS(TTC_CASE)};
#undef TTC_CASE

const int tt_local_count_total =
	(int)(sizeof(tt_local_table) / sizeof(tt_local_table[0]));

/* 允许的常数因子 + 常数松弛（保证小规模/线性族不因 +1 抖动误报） */
const double TT_RATIO_LIMIT = 10.0;
const long TT_SLACK = 1000;
/* 辅助操作（写入/拷贝/swap）与主操作的上界比：不同 stdlib 的 sort 是否做
 * run 检测、是否分配临时缓冲属实现定义（libstdc++ introsort vs libc++ 的
 * 预排序快路径实测可差 3 个数量级）；复杂度契约只要求辅助操作不超过主操作
 * 的同阶上界，不要求与宿主实现逐字节同阶。 */
const double TT_AUX_RATIO_LIMIT = 8.0;

/* 辅助操作是否在「主操作的常数倍」上界内（O(n log n) 等级的上界证据：
 * 二次方退化会以 n 倍超出）。
 * 比较次数为 0 的纯写场景（reverse/rotate/copy/fill 等）没有主操作可与
 * 辅助操作比较，退化为「与对侧辅助操作同阶」（两侧实现都是线性写）。 */
bool aux_within_primary_bound(long __aux, long __primary, long __other_aux)
{
	if (__aux <= 0)
		return true;
	if (__primary > 0)
		return (double)__aux <= TT_AUX_RATIO_LIMIT * (double)__primary + TT_SLACK;
	if (__other_aux <= 0)
		return __aux <= TT_SLACK;
	return (double)__aux <= TT_RATIO_LIMIT * (double)__other_aux + TT_SLACK;
}

bool count_same_order(long __cxx, long __std)
{
	if (__std <= 0 && __cxx <= 0)
		return true;
	const double __c = (double)(__cxx < 0 ? 0 : __cxx);
	const double __s = (double)(__std < 0 ? 0 : __std);
	if (__c <= TT_RATIO_LIMIT * __s + TT_SLACK &&
	    __s <= TT_RATIO_LIMIT * __c + TT_SLACK)
		return true;
	return false;
}

double ratio_of(long __cxx, long __std)
{
	if (__std <= 0)
		return __cxx <= 0 ? 1.0 : 999.0;
	return (double)__cxx / (double)__std;
}

} // namespace

TEST(AlgorithmComplexity, CountsAreSameOrderAsStd)
{
	const int std_count = tt_complexity_std_count();
	ASSERT_EQ(tt_local_count_total, std_count);

	std::printf("\n%-26s %10s %10s %7s %10s %10s\n", "scenario", "std_cmp",
	            "cxx_cmp", "ratio", "std_write", "cxx_write");
	for (int i = 0; i < std_count; ++i)
	{
		const char *std_name = tt_complexity_std_name(i);
		const int std_check = tt_complexity_std_check(i);

		EXPECT_STREQ(tt_local_table[i].name, std_name) << "case #" << i;
		EXPECT_EQ(tt_local_table[i].check, std_check) << std_name;

		long std_primary = 0;
		long std_aux = 0;
		unsigned long std_ck = 0;
		tt_complexity_std_run(i, &std_primary, &std_aux, &std_ck);

		long cxx_primary = 0;
		long cxx_aux = 0;
		unsigned long cxx_ck = 0;
		tt_local_table[i].run(&cxx_primary, &cxx_aux, &cxx_ck);

		/* 复杂度：主操作次数同阶（历史上 sort/stable_sort/nth_element 退化在此被抓） */
		EXPECT_TRUE(count_same_order(cxx_primary, std_primary))
		    << std_name << " primary: std=" << std_primary
		    << " cxx=" << cxx_primary;
		/* 辅助操作：只要求两侧各自不超主操作的线性倍数（实现定义差异，
		 * 见 TT_AUX_RATIO_LIMIT 注释）。 */
		EXPECT_TRUE(aux_within_primary_bound(std_aux, std_primary, cxx_aux))
		    << std_name << " std aux vs primary: aux=" << std_aux
		    << " primary=" << std_primary;
		EXPECT_TRUE(aux_within_primary_bound(cxx_aux, cxx_primary, std_aux))
		    << std_name << " cxx aux vs primary: aux=" << cxx_aux
		    << " primary=" << cxx_primary;

		/* 至少一个维度必须真实发生操作（防止场景空转假绿） */
		EXPECT_TRUE(std_primary > 0 || std_aux > 0) << std_name << " std 侧无操作";
		EXPECT_TRUE(cxx_primary > 0 || cxx_aux > 0) << std_name << " cxx 侧无操作";

		/* 语义确定处：结果与 std 逐位相同（大规模正确性） */
		if (std_check != 0)
			EXPECT_EQ(cxx_ck, std_ck) << std_name << " checksum";

		std::printf("%-26s %10ld %10ld %7.2f %10ld %10ld\n", std_name,
		            std_primary, cxx_primary, ratio_of(cxx_primary, std_primary),
		            std_aux, cxx_aux);
	}
}

/* 自检：场景数量覆盖排序族/堆族/nth_element（历史 3 条复杂度缺陷的位置） */
TEST(AlgorithmComplexity, ScenarioCoverageIsSubstantial)
{
	EXPECT_TRUE(tt_local_count_total >= 36);
	bool has_sort = false;
	bool has_stable = false;
	bool has_nth = false;
	bool has_heap = false;
	for (int i = 0; i < tt_local_count_total; ++i)
	{
		const char *__n = tt_local_table[i].name;
		const char *__it = __n;
		bool __is_sort = true;
		const char *__want = "sort_random";
		while (*__want && *__it == *__want)
		{
			++__it;
			++__want;
		}
		has_sort = has_sort || (*__want == 0 && *__it == 0);
		__it = __n;
		__want = "stable_sort_random";
		__is_sort = true;
		while (*__want && *__it == *__want)
		{
			++__it;
			++__want;
		}
		has_stable = has_stable || (*__want == 0 && *__it == 0);
		__it = __n;
		__want = "nth_element";
		while (*__want && *__it == *__want)
		{
			++__it;
			++__want;
		}
		has_nth = has_nth || (*__want == 0 && *__it == 0);
		__it = __n;
		__want = "sort_heap";
		while (*__want && *__it == *__want)
		{
			++__it;
			++__want;
		}
		has_heap = has_heap || (*__want == 0 && *__it == 0);
	}
	EXPECT_TRUE(has_sort);
	EXPECT_TRUE(has_stable);
	EXPECT_TRUE(has_nth);
	EXPECT_TRUE(has_heap);
}
