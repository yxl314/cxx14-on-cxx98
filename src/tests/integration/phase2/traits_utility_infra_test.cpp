/* ===========================================================================
 * Phase 2 集成测试 · 日常调用线 8：type_traits / utility / variadic 基础设施
 *
 * 真实场景：泛型工具层——enable_if 重载选择、declval 表达式探测、pair/tuple
 * 转发、typelist 编译期序列、reference_wrapper 调参。调用链跨 5 个模块：
 *   type_traits（enable_if/is_integral/is_same/remove_reference/declval） +
 *   utility（pair/make_pair/rel_ops 比较） + tuple（tuple/get/tuple_element） +
 *   variadic（typelist/push_back/index_of） + functional（reference_wrapper 传参）
 * 黑盒：只 include 伞头。
 * =========================================================================== */

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

#include <string>

namespace
{

/* enable_if 重载选择：整型/浮点分别走不同实现（type_traits 日常用法）。 */
template <typename T>
typename cxx14::enable_if<cxx14::is_integral<T>::value, int>::type
classify(T)
{
	return 1;
}

template <typename T>
typename cxx14::enable_if<cxx14::is_floating_point<T>::value, int>::type
classify(T)
{
	return 2;
}

struct HasMember
{
	int value;
};

/* declval：C++98 近似为左值引用；用于 sizeof 表达式探测（不真实求值）。 */
template <typename T>
struct member_size
{
	enum
	{
		value = sizeof(cxx14::declval<T &>().value)
	};
};

struct ScaleBy
{
	typedef double result_type; /* bind/function 的 TR1 弱结果类型探测需要 */

	double factor;
	explicit ScaleBy(double f) : factor(f) {}
	double operator()(double v) const { return v * factor; }
};

} // namespace

TEST(IntegrationTraitsUtilityInfra, EnableIfOverloadDispatch)
{
	EXPECT_EQ(1, classify(42));
	EXPECT_EQ(1, classify(static_cast<long>(7)));
	EXPECT_EQ(2, classify(2.5));
	EXPECT_EQ(2, classify(0.5f));

	/* 类型谓词组合：is_same / remove_reference / is_const。 */
	EXPECT_TRUE((!!cxx14::is_same<cxx14::remove_reference<int &>::type, int>::value));
	EXPECT_TRUE((!!cxx14::is_same<cxx14::remove_reference<const int &>::type, const int>::value));
	EXPECT_TRUE(!!cxx14::is_const<const int>::value);
	EXPECT_FALSE(!!cxx14::is_const<int>::value);
	EXPECT_TRUE(!!cxx14::is_integral<int>::value);
	EXPECT_FALSE(!!cxx14::is_integral<double>::value);

	/* declval 结果用于成员表达式探测。 */
	EXPECT_EQ(sizeof(int), (size_t)member_size<HasMember>::value);
}

TEST(IntegrationTraitsUtilityInfra, PairAndTupleForwarding)
{
	/* pair 构造/比较/字段访问 + tuple 转发。 */
	cxx14::pair<int, std::string> p(1, std::string("one"));
	cxx14::pair<int, std::string> q = cxx14::make_pair(2, std::string("two"));
	EXPECT_TRUE(p < q); /* 字典序比较（utility::rel_ops 语义） */
	EXPECT_EQ(1, p.first);
	EXPECT_EQ("two", q.second);

	/* pair -> tuple 构造 + tuple_element / tuple_size。 */
	cxx14::tuple<int, std::string> t(p);
	EXPECT_EQ(1, cxx14::get<0>(t));
	EXPECT_EQ("one", cxx14::get<1>(t));
	EXPECT_TRUE(!!(cxx14::tuple_size<cxx14::tuple<int, std::string> >::value == 2u));
	EXPECT_TRUE(!!(cxx14::is_same<cxx14::tuple_element<1, cxx14::tuple<int, std::string> >::type,
								   std::string>::value));

	/* make_tuple + tie 解构。 */
	int id = 0;
	std::string name;
	cxx14::tie(id, name) = cxx14::make_tuple(9, std::string("nine"));
	EXPECT_EQ(9, id);
	EXPECT_EQ("nine", name);
}

TEST(IntegrationTraitsUtilityInfra, VariadicTypelist)
{
	typedef cxx14::typelist<int, cxx14::typelist<double, cxx14::typelist<std::string, cxx14::null_type> > > List;
	typedef cxx14::push_back<List, char>::type WithChar;
	typedef cxx14::push_front<List, bool>::type WithBool;

	EXPECT_TRUE((cxx14::tuple_size<List>::value == 3u));
	EXPECT_TRUE((cxx14::tuple_size<WithChar>::value == 4u));
	EXPECT_TRUE((cxx14::tuple_size<WithBool>::value == 4u));

	EXPECT_TRUE((cxx14::index_of<List, double>::value == 1u));
	EXPECT_TRUE((cxx14::index_of<WithBool, bool>::value == 0u));
	EXPECT_TRUE((!!cxx14::is_same<cxx14::tuple_element<2, List>::type, std::string>::value));
	EXPECT_TRUE((!!cxx14::is_same<cxx14::tuple_element<3, WithChar>::type, char>::value));
}

TEST(IntegrationTraitsUtilityInfra, ReferenceWrapperParameterBinding)
{
	/* reference_wrapper 携带“按引用调参”的函子，结合 function 使用。 */
	double target = 4.0;
	cxx14::reference_wrapper<double> ref_target = cxx14::ref(target);

	ScaleBy scale(2.5);
	EXPECT_EQ(10.0, scale(ref_target.get()));

	cxx14::function<double(double)> doubler = cxx14::bind(ScaleBy(2.0), cxx14::placeholders::_1);
	EXPECT_EQ(8.0, doubler(ref_target.get()));

	/* 引用语义：经 wrapper 写入影响原对象。 */
	ref_target.get() = 6.0;
	EXPECT_EQ(6.0, target);
}
