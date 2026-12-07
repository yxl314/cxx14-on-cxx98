// ===========================================================================
// sequence_oracle_test.cpp —— 序列容器 oracle 双标准差分（被测侧）。
//
// 被测侧用 -std=c++98 编译 cxx14:: 容器；参考侧
// oracle/sequence_oracle_stdref.cpp 用 -std=c++14 编译 std:: 容器；两侧求值
// 同一张用例表（oracle/sequence_oracle_cases.hpp 的 SEQ_ORACLE_CASE_LIST），
// 运行期逐项比较 {name, value}，任何不一致即 FAIL（禁止静默白名单）。
//
// 覆盖：vector / vector<bool> / deque / list / forward_list / array 的
// 构造/容量/元素访问/修改器（含区间插入删除）/splice/merge/sort/unique/
// remove/reverse/比较运算/迭代器算术等关键公开契约。
// 契约文件：docs/test-contract/container-sequences.md
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <cstddef>

#include "sequence_oracle_cases.hpp"

namespace
{

#define SEQ_ORACLE_CASE(name, expr) { #name, (int)(expr) },
static const SEQ_ORACLE_CASE seq_oracle_cases_local[] = {
	SEQ_ORACLE_CASE_LIST(cxx14)
};
#undef SEQ_ORACLE_CASE

const int seq_oracle_local_count =
	(int)(sizeof(seq_oracle_cases_local) / sizeof(seq_oracle_cases_local[0]));

} // namespace

// 双标准差分：cxx14（C++98 编译）与 std（C++14 编译参考库）逐项一致。
TEST(SequenceOracle, DualStandardCasesMatchStd)
{
	const SEQ_ORACLE_CASE* std_cases = seq_oracle_std_cases();
	const int std_count = seq_oracle_std_count();
	ASSERT_EQ(seq_oracle_local_count, std_count);
	ASSERT_GT(std_count, 30); // 用例表必须足够大（非空/非凑数）
	for (int i = 0; i < std_count; ++i)
		{
			EXPECT_STREQ(seq_oracle_cases_local[i].name, std_cases[i].name) << "case #" << i;
			EXPECT_EQ(seq_oracle_cases_local[i].value, std_cases[i].value)
				<< "case " << seq_oracle_cases_local[i].name;
		}
}

// 框架自检：oracle 参考侧确实链接进来（不是空桩）。
TEST(SequenceOracle, ReferenceSideLinked)
{
	EXPECT_TRUE(seq_oracle_std_cases() != 0);
	EXPECT_TRUE(seq_oracle_std_count() > 0);
	const SEQ_ORACLE_CASE* cases = seq_oracle_std_cases();
	EXPECT_STREQ("vec_pushback_sum", cases[0].name);
}
