/* ===========================================================================
 * move 模块双标准 oracle 差分：cxx14（-std=c++98）vs std（-std=c++14）。
 *
 * 19 个用例覆盖 [utility.arg.requirements]/[utility.swap]/[utility.exchange]
 * 的可观察等价语义：
 *   - move() 对平凡类型（算术/枚举/指针/成员指针）的“move 即拷贝、源不变”；
 *   - 类移动后的源状态（被搬空 = 负值哨兵）与移动/拷贝次数；
 *   - move_if_noexcept 的移动分支（tag 载体 vs T&&）与拷贝回退分支；
 *   - swap 的类（移动路径/纯拷贝路径）、union、标量数组；
 *   - exchange 的值语义、自交换、move-only 类型；
 *   - move(数组)/move(函数) 的 no-op 语义。
 * 两侧用例表名/顺序/check 写死，任一侧漏项或值漂移即 FAIL。
 * =========================================================================== */

#include <cxx14/move/move.hpp>

#include <gtest/gtest.h>

#include "move_diff_cases.hpp"

extern "C" int mv_diff_std_count(void);
extern "C" const char *mv_diff_std_name(int __i);
extern "C" int mv_diff_std_check(int __i);
extern "C" long mv_diff_std_run(int __i, long *__aux);

#define ALG cxx14
#include "move_diff_cases.inc"
#undef ALG

namespace
{

#define MV_ENTRY(__nm, __chk) {#__nm, mv_case_##__nm, __chk},
static const MV_DIFF_CASE mv_local_table[] = {MV_DIFF_LIST(MV_ENTRY)};
#undef MV_ENTRY

const int mv_local_count = (int)(sizeof(mv_local_table) / sizeof(mv_local_table[0]));

} // namespace

TEST(MoveDiff, Cxx14MatchesStdValues)
{
	ASSERT_EQ(mv_local_count, mv_diff_std_count());
	for (int i = 0; i < mv_local_count; ++i)
	{
		EXPECT_STREQ(mv_local_table[i].name, mv_diff_std_name(i)) << "case #" << i;
		EXPECT_EQ(mv_local_table[i].check, mv_diff_std_check(i)) << mv_local_table[i].name;

		long std_aux = 0;
		const long std_val = mv_diff_std_run(i, &std_aux);
		long local_aux = 0;
		const long local_val = mv_local_table[i].run(&local_aux);
		EXPECT_EQ(std_aux, local_aux) << mv_local_table[i].name << " aux";
		EXPECT_EQ(std_val, local_val) << mv_local_table[i].name << " value";
	}
}
