#ifndef CXX14_TESTS_UTILITY_INDEX_SEQUENCE_CASES_HPP
#define CXX14_TESTS_UTILITY_INDEX_SEQUENCE_CASES_HPP 1

/* ===========================================================================
 * utility 模块双标准 oracle 差分「integer_sequence/index_sequence 契约」共享
 * 声明（Phase 0 机制）。
 *
 * 被测侧：index_sequence_test.cpp（C++98，include <cxx14/utility/utility.hpp>）
 * 参考侧：oracle/index_sequence_stdref.cpp（C++14，<utility> 的
 *         integer_sequence/make_integer_sequence/index_sequence 族，[intseq] 20.5）
 *
 * 契约重点：tuple_size/元素值/元素类型/value_type/size 静态成员、
 * index_sequence_for、0 长与边界；C++98 侧用“惰性区间编码 + struct 别名近似”
 * （见契约文件 B 类边界），两侧对同一组可观察量逐项比对。
 * =========================================================================== */

struct UT_SEQ_CASE
{
	const char *name;
	int value;
};

extern "C" const UT_SEQ_CASE *ut_seq_std_cases(void);
extern "C" int ut_seq_std_count(void);

#endif /* CXX14_TESTS_UTILITY_INDEX_SEQUENCE_CASES_HPP */
