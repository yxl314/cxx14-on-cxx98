/* ===========================================================================
 * atomic_diff_test.cpp —— 双标准 oracle 差分：cxx14（-std=c++98）vs std（C++14）
 *
 * 18 条用例覆盖与 std::atomic 的可观察等价语义：store/load/exchange、赋值与
 * 转换、fetch_*、++/-- 与复合赋值的边界回绕、CAS 成功/失败 expected 回写、
 * 自由函数入口、bool/指针/atomic_flag 特化、64 位整型算术、is_lock_free
 * 两侧一致（平台相关量只对拍、不写死数值）、单线程 seq_cst 可见性。
 * =========================================================================== */
#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>

#include <climits>
#include <cstddef>

#include "atomic_diff_cases.hpp"

extern "C" int atomic_diff_std_count(void);
extern "C" const char *atomic_diff_std_name(int __i);
extern "C" long atomic_diff_std_check(int __i);
extern "C" long atomic_diff_std_aux_check(int __i);
extern "C" long atomic_diff_std_run(int __i, long *__aux);

namespace
{

#define ATOMIC_DIFF_ENTRY(__nm, __rtn, __aux) \
	{#__nm, atomic_diff_##__nm, __rtn, __aux},
static const ATOMIC_DIFF_CASE atomic_local_table[] = {
    ATOMIC_DIFF_CASE_LIST(ATOMIC_DIFF_ENTRY)};
#undef ATOMIC_DIFF_ENTRY

const int atomic_local_count
    = static_cast<int>(sizeof(atomic_local_table) / sizeof(atomic_local_table[0]));

} // namespace

TEST(AtomicDiff, Cxx14MatchesStdValues)
{
	ASSERT_EQ(atomic_local_count, atomic_diff_std_count());
	ASSERT_GE(atomic_local_count, 18); /* 表规模哨兵：防止用例被截断 */

	for (int i = 0; i < atomic_local_count; ++i)
	{
		EXPECT_STREQ(atomic_local_table[i].name, atomic_diff_std_name(i))
		    << "case #" << i;
		EXPECT_EQ(atomic_local_table[i].check, atomic_diff_std_check(i))
		    << atomic_local_table[i].name << " check";
		EXPECT_EQ(atomic_local_table[i].aux_check, atomic_diff_std_aux_check(i))
		    << atomic_local_table[i].name << " aux_check";

		long std_aux = 0;
		const long std_val = atomic_diff_std_run(i, &std_aux);
		long local_aux = 0;
		const long local_val = atomic_local_table[i].run(&local_aux);

		/* 写死期望（防双侧同时漂移）；平台相关 aux 只做双侧对拍。 */
		EXPECT_EQ(atomic_local_table[i].check, local_val)
		    << atomic_local_table[i].name << " local value";
		if (atomic_local_table[i].aux_check != ATOMIC_DIFF_AUX_DYNAMIC
		    && atomic_local_table[i].aux_check
		           != ATOMIC_DIFF_AUX_BACKEND_DEPENDENT)
			{
				EXPECT_EQ(atomic_local_table[i].aux_check, local_aux)
				    << atomic_local_table[i].name << " local aux";
			}

		EXPECT_EQ(std_val, local_val) << atomic_local_table[i].name;
		/* 后端相关量（is_lock_free 的位图）允许 std 与 cxx14 不同：
		 * 判定已由 A9 的宏/运行期一致性用例覆盖（B3/B4），此处不跨实现比较。 */
		if (atomic_local_table[i].aux_check != ATOMIC_DIFF_AUX_BACKEND_DEPENDENT)
			{
				EXPECT_EQ(std_aux, local_aux)
				    << atomic_local_table[i].name << " aux";
			}
	}
}
