/* ===========================================================================
 * utility 契约测试：integer_sequence 族（[intseq] 20.5 / [utility] 20.2）。
 *
 * C++98 近似（B 类，见契约文件）：
 *   - 标准 `integer_sequence<T, T...>`（变参）→ 本库 `integer_sequence<T, TL>`，
 *     第二形参是“序列编码”（惰性区间 detail::_Index_range 或 typelist）；
 *   - 标准 `make_integer_sequence`/`make_index_sequence`/`index_sequence`/
 *     `index_sequence_for` 是 alias template → 本库是 struct + `__type`/`type`；
 *   - 标准 `size()` 是 static constexpr 函数 → 本库 `size` 是静态数据成员；
 *   - 元素 I 的读取：本库 `seq_at<TL, I>::value`（标准为展开/结构化绑定）。
 * 可观察量（size/元素值/元素类型/value_type/size 成员）与 std 双标准差分。
 * 历史逃逸点：大 N（见 index_sequence_large_test.cpp）、越界/负长/0 长边界。
 * =========================================================================== */

#include <cxx14/utility/utility.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include "index_sequence_cases.hpp"

namespace
{

template <typename TL, std::size_t I>
struct seq_element
{
	typedef typename cxx14::tuple_element<I, TL>::type type;
};

/* 3 元素 typelist（显式编码路径） */
typedef cxx14::typelist<
    cxx14::integral_constant<std::size_t, 0>,
    cxx14::typelist<cxx14::integral_constant<std::size_t, 1>,
                    cxx14::typelist<cxx14::integral_constant<std::size_t, 2> > > >
    explicit_index_list;

} // namespace

/* cxx14 侧同一张用例名表（名字/顺序与 oracle/index_sequence_stdref.cpp 一致） */
#define UT_SEQ_CASE(name, expr) { #name, (int)(expr) },
static const UT_SEQ_CASE ut_seq_cases[] = {
	UT_SEQ_CASE(size_0,
	            (cxx14::integer_sequence<
	                std::size_t, cxx14::make_index_sequence<0>::type>::size))
	UT_SEQ_CASE(size_1,
	            (cxx14::integer_sequence<
	                std::size_t, cxx14::make_index_sequence<1>::type>::size))
	UT_SEQ_CASE(size_3,
	            (cxx14::integer_sequence<
	                std::size_t, cxx14::make_index_sequence<3>::type>::size))
	UT_SEQ_CASE(size_64,
	            (cxx14::integer_sequence<
	                std::size_t, cxx14::make_index_sequence<64>::type>::size))
	UT_SEQ_CASE(size_255,
	            (cxx14::integer_sequence<
	                std::size_t, cxx14::make_index_sequence<255>::type>::size))
	UT_SEQ_CASE(seq_at_0,
	            (cxx14::seq_at<cxx14::make_index_sequence<3>::type, 0>::value))
	UT_SEQ_CASE(seq_at_1,
	            (cxx14::seq_at<cxx14::make_index_sequence<3>::type, 1>::value))
	UT_SEQ_CASE(seq_at_2,
	            (cxx14::seq_at<cxx14::make_index_sequence<3>::type, 2>::value))
	UT_SEQ_CASE(seq_at_last_64,
	            (cxx14::seq_at<cxx14::make_index_sequence<64>::type, 63>::value))
	UT_SEQ_CASE(seq_at_last_255,
	            (cxx14::seq_at<cxx14::make_index_sequence<255>::type, 254>::value))
	UT_SEQ_CASE(int_seq_size,
	            (cxx14::integer_sequence<
	                int, cxx14::make_integer_sequence<int, 5>::type>::size))
	UT_SEQ_CASE(int_seq_at_0,
	            (cxx14::seq_at<cxx14::make_integer_sequence<int, 5>::type,
	                           0>::value))
	UT_SEQ_CASE(int_seq_at_last,
	            (cxx14::seq_at<cxx14::make_integer_sequence<int, 5>::type,
	                           4>::value))
	UT_SEQ_CASE(value_type_size_index,
	            (sizeof(cxx14::integer_sequence<
	                    std::size_t,
	                    cxx14::make_index_sequence<3>::type>::value_type)))
	UT_SEQ_CASE(value_type_size_int,
	            (sizeof(cxx14::integer_sequence<
	                    int, cxx14::make_integer_sequence<int, 5>::type>::value_type)))
	UT_SEQ_CASE(value_type_is_size_t,
	            (cxx14::is_same<cxx14::integer_sequence<
	                                std::size_t,
	                                cxx14::make_index_sequence<3>::type>::value_type,
	                            std::size_t>::value))
	UT_SEQ_CASE(index_seq_size_member,
	            (cxx14::integer_sequence<
	                std::size_t, cxx14::make_index_sequence<3>::type>::size))
	UT_SEQ_CASE(
	    index_seq_for_3,
	    (cxx14::tuple_size<cxx14::index_sequence_for<cxx14::typelist<
	         int, cxx14::typelist<long, cxx14::typelist<char> > > >::type>::value))
	UT_SEQ_CASE(index_seq_for_0,
	            (cxx14::tuple_size<cxx14::index_sequence_for<
	                 cxx14::null_type>::type>::value))
	UT_SEQ_CASE(signed_short_at_2,
	            (cxx14::seq_at<cxx14::make_integer_sequence<short, 3>::type,
	                           2>::value))
};
#undef UT_SEQ_CASE

/* ------------------------------------------------------------------------- */
/* 1. oracle 差分：与 std C++14 的 integer_sequence 族逐项一致               */
/* ------------------------------------------------------------------------- */
TEST(UtilityIndexSequence, OracleMatchesStd)
{
	const UT_SEQ_CASE *std_cases = ut_seq_std_cases();
	const int std_count = ut_seq_std_count();
	const int local_count =
	    (int)(sizeof(ut_seq_cases) / sizeof(ut_seq_cases[0]));
	ASSERT_EQ(std_count, local_count) << "两侧用例数不一致";
	for (int i = 0; i < std_count; ++i)
	{
		EXPECT_STREQ(ut_seq_cases[i].name, std_cases[i].name) << "case #" << i;
		EXPECT_EQ(std_cases[i].value, ut_seq_cases[i].value)
		    << "case " << ut_seq_cases[i].name;
	}
}

/* ------------------------------------------------------------------------- */
/* 2. 类型契约：value_type / size / 元素类型 / 两种序列编码                 */
/* ------------------------------------------------------------------------- */
TEST(UtilityIndexSequence, TypeContracts)
{
	typedef cxx14::make_index_sequence<3>::type lazy3;
	typedef cxx14::integer_sequence<std::size_t, lazy3> seq3;

	/* 序列元素的类型必须是 integral_constant<value_type, 值> */
	EXPECT_TRUE((cxx14::is_same<seq_element<lazy3, 0>::type,
	                            cxx14::integral_constant<std::size_t, 0> >::value));
	EXPECT_TRUE((cxx14::is_same<seq_element<lazy3, 2>::type,
	                            cxx14::integral_constant<std::size_t, 2> >::value));

	/* value_type / size 是公开成员（mutation 存活点：value_type/size） */
	EXPECT_TRUE((cxx14::is_same<seq3::value_type, std::size_t>::value));
	EXPECT_EQ((std::size_t)3, seq3::size);
	EXPECT_EQ((std::size_t)3, cxx14::tuple_size<lazy3>::value);

	/* 负数类型序列：make_integer_sequence<int, N> 的元素为 int 值 0..N-1 */
	typedef cxx14::make_integer_sequence<int, 4>::type int4;
	typedef cxx14::integer_sequence<int, int4> intseq4;
	EXPECT_TRUE((cxx14::is_same<intseq4::value_type, int>::value));
	EXPECT_EQ((std::size_t)4, intseq4::size);
	EXPECT_EQ(0, ((int)seq_element<int4, 0>::type::value));
	EXPECT_EQ(3, ((int)seq_element<int4, 3>::type::value));

	/* 显式 typelist 编码同样可读（文档化的第二形参放宽） */
	typedef cxx14::integer_sequence<std::size_t, explicit_index_list> explicit_seq;
	EXPECT_EQ((std::size_t)3, explicit_seq::size);
	EXPECT_EQ(1, ((int)cxx14::seq_at<explicit_index_list, 1>::value));
	EXPECT_EQ(2, ((int)cxx14::seq_at<explicit_index_list, 2>::value));
	EXPECT_TRUE(
	    (cxx14::is_same<cxx14::seq_at<explicit_index_list, 0>::value_type,
	                    std::size_t>::value));
}

/* ------------------------------------------------------------------------- */
/* 3. seq_at 的值语义：首/中/末元素，0 长与 1 长边界                        */
/* ------------------------------------------------------------------------- */
TEST(UtilityIndexSequence, SeqAtValues)
{
	typedef cxx14::make_index_sequence<7>::type s7;
	EXPECT_EQ(0, ((int)cxx14::seq_at<s7, 0>::value));
	EXPECT_EQ(1, ((int)cxx14::seq_at<s7, 1>::value));
	EXPECT_EQ(6, ((int)cxx14::seq_at<s7, 6>::value));
	EXPECT_EQ((std::size_t)7, cxx14::tuple_size<s7>::value);

	typedef cxx14::make_index_sequence<1>::type s1;
	EXPECT_EQ(0, ((int)cxx14::seq_at<s1, 0>::value));
	EXPECT_EQ((std::size_t)1, cxx14::tuple_size<s1>::value);

	typedef cxx14::make_index_sequence<0>::type s0;
	EXPECT_EQ((std::size_t)0, cxx14::tuple_size<s0>::value);

	/* index_sequence 派生自 integer_sequence<size_t, TL>，读数一致 */
	typedef cxx14::index_sequence<s7> idx7;
	EXPECT_EQ((std::size_t)7, idx7::size);
	EXPECT_TRUE((cxx14::is_same<idx7::value_type, std::size_t>::value));
}

/* ------------------------------------------------------------------------- */
/* 4. index_sequence_for：按类型表元素个数生成序列（0/1/3 边界）             */
/* ------------------------------------------------------------------------- */
TEST(UtilityIndexSequence, IndexSequenceFor)
{
	typedef cxx14::index_sequence_for<cxx14::null_type>::type for0;
	EXPECT_EQ((std::size_t)0, cxx14::tuple_size<for0>::value);

	typedef cxx14::index_sequence_for<cxx14::typelist<int> >::type for1;
	EXPECT_EQ((std::size_t)1, cxx14::tuple_size<for1>::value);
	EXPECT_EQ(0, ((int)cxx14::seq_at<for1, 0>::value));

	typedef cxx14::index_sequence_for<cxx14::typelist<
	    int, cxx14::typelist<long, cxx14::typelist<char> > > >::type for3;
	EXPECT_EQ((std::size_t)3, cxx14::tuple_size<for3>::value);
	EXPECT_EQ(2, ((int)cxx14::seq_at<for3, 2>::value));
}

/* ------------------------------------------------------------------------- */
/* 5. 两个公开别名名：`type` 与 `__type`（C++98 alias→struct 适配的命名面）   */
/*    mutation 存活点回归：只测 type 不测 __type 时，把 __type 改坏测不出。    */
/* ------------------------------------------------------------------------- */
TEST(UtilityIndexSequence, BothAliasNames)
{
	/* make_index_sequence<N>::__type 与 ::type 等价 */
	typedef cxx14::make_index_sequence<3>::__type lazy3b;
	EXPECT_EQ((std::size_t)3, cxx14::tuple_size<lazy3b>::value);
	EXPECT_EQ(2, ((int)cxx14::seq_at<lazy3b, 2>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::make_index_sequence<3>::type, lazy3b>::value));

	/* make_integer_sequence<T,N>::__type */
	typedef cxx14::make_integer_sequence<int, 4>::__type int4b;
	EXPECT_EQ((std::size_t)4, cxx14::tuple_size<int4b>::value);
	EXPECT_EQ(3, ((int)cxx14::seq_at<int4b, 3>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::make_integer_sequence<int, 4>::type,
	                            int4b>::value));

	/* index_sequence_for<TL>::__type */
	typedef cxx14::index_sequence_for<
	    cxx14::typelist<int, cxx14::typelist<long> > >::__type for2b;
	EXPECT_EQ((std::size_t)2, cxx14::tuple_size<for2b>::value);
	EXPECT_EQ(1, ((int)cxx14::seq_at<for2b, 1>::value));
	EXPECT_TRUE((cxx14::is_same<
	             cxx14::index_sequence_for<
	                 cxx14::typelist<int, cxx14::typelist<long> > >::type,
	             for2b>::value));
}

/* ------------------------------------------------------------------------- */
/* 6. 元素类型与值的一致性：make_integer_sequence 用非 size_t 元素类型       */
/* ------------------------------------------------------------------------- */
TEST(UtilityIndexSequence, NonSizeTElementType)
{
	typedef cxx14::make_integer_sequence<unsigned char, 4>::type uc4;
	EXPECT_EQ((std::size_t)4, cxx14::tuple_size<uc4>::value);
	EXPECT_EQ(0, ((int)cxx14::seq_at<uc4, 0>::value));
	EXPECT_EQ(3, ((int)cxx14::seq_at<uc4, 3>::value));
	typedef cxx14::integer_sequence<unsigned char, uc4> ucseq;
	EXPECT_TRUE((cxx14::is_same<ucseq::value_type, unsigned char>::value));

	typedef cxx14::make_integer_sequence<long, 3>::type l3;
	EXPECT_EQ(2L, ((long)cxx14::seq_at<l3, 2>::value));
}

// ---------------------------------------------------------------------------
// 补强 hunt2 变异真空洞：index_sequence 空序列/边界长度（index_sequence.hpp:91/105）
// - make_index_sequence<0>：空序列（负长度判定边界，_Num == 0 不得走负分支）
// - make_index_sequence<N> 的 size 与逐元素值
// 静态断言用模板真/假特化，断言失败即编译期硬错（测试编译杀死变异）。
// ---------------------------------------------------------------------------
namespace
{

template <bool _B>
struct SeqStaticAssert;
template <>
struct SeqStaticAssert<true>
{
  typedef int type;
};

} // namespace

typedef SeqStaticAssert<
    (cxx14::tuple_size<cxx14::make_index_sequence<0>::type>::value == 0)>::type seq_check_zero_size;
typedef SeqStaticAssert<
    (cxx14::tuple_size<cxx14::make_index_sequence<1>::type>::value == 1)>::type seq_check_one_size;
typedef SeqStaticAssert<
    (cxx14::tuple_size<cxx14::make_index_sequence<5>::type>::value == 5)>::type seq_check_five_size;
typedef SeqStaticAssert<
    (cxx14::tuple_size<cxx14::make_index_sequence<0>::type>::value == 0)>::type
    seq_check_zero_tuple_size;
typedef SeqStaticAssert<
    (cxx14::tuple_size<cxx14::make_index_sequence<8>::type>::value == 8)>::type
    seq_check_eight_tuple_size;

TEST(IndexSequence, MutationGapEmptyAndBoundaryLengths)
{
  EXPECT_EQ(0u, cxx14::tuple_size<cxx14::make_index_sequence<0>::type>::value);
  EXPECT_EQ(1u, cxx14::tuple_size<cxx14::make_index_sequence<1>::type>::value);
  EXPECT_EQ(5u, cxx14::tuple_size<cxx14::make_index_sequence<5>::type>::value);
  EXPECT_EQ(0u, cxx14::tuple_size<cxx14::make_index_sequence<0>::type>::value);

  // 逐元素值：第 I 个元素 == I
  typedef cxx14::make_index_sequence<5>::type seq5;
  EXPECT_EQ(0, (cxx14::seq_at<seq5, 0>::value));
  EXPECT_EQ(1, (cxx14::seq_at<seq5, 1>::value));
  EXPECT_EQ(4, (cxx14::seq_at<seq5, 4>::value));
}
