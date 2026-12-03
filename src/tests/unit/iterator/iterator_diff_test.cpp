/* ===========================================================================
 * 迭代器设施双标准差分（oracle）：cxx14（-std=c++98）vs std（-std=c++14）。
 *
 * 20 个用例覆盖 [iterator] 24 的核心可观察语义：
 *   distance/advance/next/prev（指针/std 容器/宿主输入流迭代器）、
 *   reverse_iterator（值/base/差/make_reverse_iterator）、
 *   range access（begin/end/cbegin/cend/rbegin/rend/crbegin）、
 *   插入迭代器（back/front/inserter）、
 *   流迭代器（istream/ostream/istreambuf/ostreambuf）。
 * 两侧表名/顺序/check 写死，任一侧漏项或值漂移即 FAIL。
 * =========================================================================== */

#include <cxx14/iterator/iterator.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <iterator>

#include "iterator_diff_cases.hpp"

extern "C" int it_diff_std_count(void);
extern "C" const char *it_diff_std_name(int __i);
extern "C" int it_diff_std_check(int __i);
extern "C" long it_diff_std_run(int __i, long *__aux);

#define ALG cxx14
#include "iterator_diff_cases.inc"
#undef ALG

namespace
{

#define ITD_ENTRY(__nm, __chk) {#__nm, __nm, __chk},
static const IT_DIFF_CASE itd_local_table[] = {IT_DIFF_LIST(ITD_ENTRY)};
#undef ITD_ENTRY

const int itd_local_count = (int)(sizeof(itd_local_table) / sizeof(itd_local_table[0]));

} // namespace

TEST(IteratorDiff, Cxx14MatchesStdValues)
{
	ASSERT_EQ(itd_local_count, it_diff_std_count());
	for (int i = 0; i < itd_local_count; ++i)
	{
		EXPECT_STREQ(itd_local_table[i].name, it_diff_std_name(i)) << "case #" << i;
		EXPECT_EQ(itd_local_table[i].check, it_diff_std_check(i)) << itd_local_table[i].name;

		long std_aux = 0;
		const long std_val = it_diff_std_run(i, &std_aux);
		long local_aux = 0;
		const long local_val = itd_local_table[i].run(&local_aux);
		EXPECT_EQ(local_aux, std_aux) << itd_local_table[i].name << " aux";
		EXPECT_EQ(local_val, std_val) << itd_local_table[i].name << " value";
	}
}
