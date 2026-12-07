/* ===========================================================================
 * chrono 契约测试：duration（[time.duration] 20.11.5）。
 *
 * 黑盒：只 include 模块聚合头 <cxx14/chrono/chrono.hpp>。
 * 覆盖契约（docs/test-contract/chrono.md §1.2 #10~#18、#20~#25）：
 *   rep/period 类型、构造/转换约束、count、算术与复合赋值、窄 rep 公共类型
 *   （BUG-CHRONO-001 回归面）、duration_values、特殊值、标准单位别名、比较。
 * 类型契约说明：C++98 无 decltype，用「common_type 类型断言 + sizeof 结果 +
 * 可观察值（unsigned char 回绕 44）」三件套锁定算术结果类型按标准推导。
 * =========================================================================== */

#include <cxx14/chrono/chrono.hpp>

#include <gtest/gtest.h>

namespace
{

typedef cxx14::chrono::nanoseconds nanoseconds;
typedef cxx14::chrono::microseconds microseconds;
typedef cxx14::chrono::milliseconds milliseconds;
typedef cxx14::chrono::seconds seconds;
typedef cxx14::chrono::minutes minutes;
typedef cxx14::chrono::hours hours;

cxx14::intmax_t
imax()
{
	return cxx14::intmax_t(cxx14::uint64_t(-1) >> 1);
}

/* 编译期类型身份断言辅助（C++98 友好：只做模板实例化）。 */
template<bool>
struct bool_constant_like;

template<>
struct bool_constant_like<true>
{
	typedef int type;
};

} // namespace

/* ------------------------------------------------------------------------- */
/* 1. rep/period 类型面（契约 #10）                                           */
/* ------------------------------------------------------------------------- */
TEST(ChronoDuration, RepPeriodTypes)
{
	EXPECT_TRUE((sizeof(seconds::rep) == 8));
	EXPECT_TRUE((sizeof(nanoseconds::rep) == 8));
	EXPECT_TRUE((sizeof(minutes::rep) == 8));
	EXPECT_TRUE(!!(cxx14::is_same<seconds::period, cxx14::ratio<1> >::value));
	EXPECT_TRUE(!!(cxx14::is_same<milliseconds::period,
			      cxx14::ratio<1, 1000> >::value));
	EXPECT_TRUE(!!(cxx14::is_same<milliseconds::period,
			      cxx14::milli>::value));
	EXPECT_TRUE(!!(cxx14::is_same<microseconds::period,
			      cxx14::micro>::value));
	EXPECT_TRUE(!!(cxx14::is_same<nanoseconds::period,
			      cxx14::nano>::value));
	EXPECT_TRUE(!!(cxx14::is_same<minutes::period, cxx14::ratio<60> >::value));
	EXPECT_TRUE(!!(cxx14::is_same<hours::period, cxx14::ratio<3600> >::value));
	EXPECT_TRUE(!!(cxx14::is_same<nanoseconds::rep, cxx14::int64_t>::value));
	/* 自定义 rep/period */
	typedef cxx14::chrono::duration<int, cxx14::ratio<1, 100> > centiseconds;
	EXPECT_TRUE(!!(cxx14::is_same<centiseconds::rep, int>::value));
	EXPECT_TRUE((centiseconds(37).count() == 37));
}

/* ------------------------------------------------------------------------- */
/* 2. 构造与观察（契约 #11~#14）：默认构造/rep/转换/count                     */
/* ------------------------------------------------------------------------- */
TEST(ChronoDuration, ConstructAndObserve)
{
	/* 默认构造：本库零初始化（文档化近似 B 类，见契约 #11） */
	EXPECT_TRUE((seconds().count() == 0));
	EXPECT_TRUE((milliseconds().count() == 0));
	EXPECT_TRUE((cxx14::chrono::duration<double>().count() == 0.0));
	/* rep 构造 */
	EXPECT_TRUE((seconds(3).count() == 3));
	EXPECT_TRUE((seconds(-3).count() == -3));
	EXPECT_TRUE((milliseconds(1500).count() == 1500));
	EXPECT_TRUE((cxx14::chrono::duration<double, cxx14::milli>(1.5).count()
		     == 1.5));
	/* 无精度损失的隐式转换：秒→毫秒（dst period 是 src period 的整除倍） */
	milliseconds ms = seconds(2);
	EXPECT_TRUE((ms.count() == 2000));
	/* 整型→浮点 rep 的隐式转换（浮点 rep 不丢精度） */
	cxx14::chrono::duration<double> ds = milliseconds(500);
	EXPECT_TRUE((ds.count() == 0.5));
	/* 显式 duration_cast 才能做有损转换 */
	seconds s = cxx14::chrono::duration_cast<seconds>(milliseconds(1900));
	EXPECT_TRUE((s.count() == 1));
	/* 同单位拷贝构造/赋值 */
	seconds a(7);
	seconds b(a);
	EXPECT_TRUE((b.count() == 7));
	b = seconds(9);
	EXPECT_TRUE((b.count() == 9));
	/* count 返回 rep 类型（可绑定 const rep&，不是代理） */
	const seconds::rep &cnt = a.count();
	EXPECT_TRUE((cnt == 7));
	EXPECT_TRUE((sizeof(a.count()) == sizeof(seconds::rep)));
}

/* ------------------------------------------------------------------------- */
/* 3. 一元/二元算术、复合赋值、自增自减、取模（契约 #15）                     */
/* ------------------------------------------------------------------------- */
TEST(ChronoDuration, Arithmetic)
{
	seconds s(3);
	/* 一元 */
	EXPECT_TRUE(((+s).count() == 3));
	EXPECT_TRUE(((-s).count() == -3));
	/* 二元 + - */
	EXPECT_TRUE(((s + seconds(4)).count() == 7));
	EXPECT_TRUE(((s - seconds(5)).count() == -2));
	/* 标量乘除 */
	EXPECT_TRUE(((s * 3).count() == 9));
	EXPECT_TRUE(((3 * s).count() == 9));
	EXPECT_TRUE(((s / 2).count() == 1));
	/* duration / duration：返回公共 rep 的商 */
	EXPECT_TRUE(((s / seconds(2)) == 1));
	EXPECT_TRUE(((s / seconds(1)) == 3));
	/* duration % duration（C++14 DR 934 后为标准） */
	EXPECT_TRUE(((s % seconds(2)).count() == 1));
	EXPECT_TRUE((((seconds(-3)) % seconds(2)).count() == -1));
	/* %= duration 与 %= rep */
	seconds m(10);
	m %= seconds(3);
	EXPECT_TRUE((m.count() == 1));
	seconds m2(10);
	m2 %= 3;
	EXPECT_TRUE((m2.count() == 1));
	/* 复合赋值 */
	seconds acc(0);
	acc += seconds(2);
	acc -= seconds(1);
	acc *= 5;
	acc /= 2;
	EXPECT_TRUE((acc.count() == 2));
	/* 自增自减（前置/后置） */
	seconds inc(1);
	EXPECT_TRUE(((++inc).count() == 2));
	EXPECT_TRUE(((inc++).count() == 2));
	EXPECT_TRUE((inc.count() == 3));
	EXPECT_TRUE(((--inc).count() == 2));
	EXPECT_TRUE(((inc--).count() == 2));
	EXPECT_TRUE((inc.count() == 1));
}

/* ------------------------------------------------------------------------- */
/* 4. 窄整型 rep 类型契约（BUG-CHRONO-001 回归面，契约 #15）                  */
/*                                                                           */
/* 标准 [meta.trans.other]：common_type<T,T> = decay<T>（同类型不整型提升）。 */
/* 因此 duration<short>+duration<short> 的结果类型是 duration<short>；         */
/* duration<unsigned char>+… 是 duration<unsigned char>（值 mod 256 → 44）；  */
/* duration<bool>+… 是 duration<bool>（值 1）。                               */
/* 三条同时锁定：common_type 类型身份 + sizeof(运算结果) + 可观察值。         */
/* ------------------------------------------------------------------------- */
TEST(ChronoDuration, NarrowRepTypeContract)
{
	typedef cxx14::chrono::duration<short> dshort;
	typedef cxx14::chrono::duration<unsigned char> duc;
	typedef cxx14::chrono::duration<bool> dbool;
	typedef cxx14::chrono::duration<signed char> dsc;

	/* 同类型 rep 的公共类型 = 该 rep 本身（不提升为 int） */
	EXPECT_TRUE(!!(cxx14::is_same<
		       cxx14::common_type<dshort, dshort>::type, dshort>::value));
	EXPECT_TRUE(!!(cxx14::is_same<
		       cxx14::common_type<duc, duc>::type, duc>::value));
	EXPECT_TRUE(!!(cxx14::is_same<
		       cxx14::common_type<dbool, dbool>::type, dbool>::value));
	EXPECT_TRUE(!!(cxx14::is_same<
		       cxx14::common_type<dsc, dsc>::type, dsc>::value));
	/* bool 的 common_type 仍是 bool（不是 int） */
	EXPECT_TRUE(!!(cxx14::is_same<
		       cxx14::common_type<bool, bool>::type, bool>::value));

	/* sizeof(运算结果) == sizeof(duration<short>)，而非 duration<int> */
	dshort a(2), b(3);
	EXPECT_TRUE((sizeof(a + b) == sizeof(dshort)));
	EXPECT_TRUE((sizeof(a - b) == sizeof(dshort)));
	EXPECT_TRUE((a + b).count() == 5);

	/* unsigned char 回绕：200 + 100 = 300 → (unsigned char)300 = 44 */
	duc cu(static_cast<unsigned char>(200));
	duc cv(static_cast<unsigned char>(100));
	EXPECT_TRUE((sizeof(cu + cv) == sizeof(duc)));
	EXPECT_TRUE(((cu + cv).count() == static_cast<unsigned char>(44)));

	/* bool 相加：true+true → bool(true) = 1（不是 2） */
	dbool bt(true), bf(true);
	EXPECT_TRUE((sizeof(bt + bf) == sizeof(dbool)));
	EXPECT_TRUE(((bt + bf).count() == true));

	/* signed char 回绕：127 + 1 → -128 */
	dsc s127(static_cast<signed char>(127));
	dsc s1(static_cast<signed char>(1));
	EXPECT_TRUE((sizeof(s127 + s1) == sizeof(dsc)));
	EXPECT_TRUE(((s127 + s1).count() == static_cast<signed char>(-128)));

	/* 不同窄 rep 的公共类型按条件表达式/通常算术转换（int 参与） */
	EXPECT_TRUE((sizeof(a + cxx14::chrono::duration<int>(1))
		     == sizeof(cxx14::chrono::duration<int>)));
	EXPECT_TRUE(!!(cxx14::is_same<
		       cxx14::common_type<dshort, cxx14::chrono::duration<int> >::type,
		       cxx14::chrono::duration<int> >::value));
}

/* ------------------------------------------------------------------------- */
/* 5. 特殊值 / duration_values / treat_as_floating_point（契约 #16~#18）      */
/* ------------------------------------------------------------------------- */
TEST(ChronoDuration, SpecialValuesAndTraits)
{
	EXPECT_TRUE((seconds::zero().count() == 0));
	EXPECT_TRUE((seconds::max().count() == imax()));
	EXPECT_TRUE((seconds::min().count() == -imax() - 1));
	EXPECT_TRUE((milliseconds::max().count() == imax()));
	EXPECT_TRUE((cxx14::chrono::duration<double>::max().count() > 0.0));
	EXPECT_TRUE((cxx14::chrono::duration<double>::min().count() < 0.0));
	/* duration_values */
	EXPECT_TRUE((cxx14::chrono::duration_values<seconds::rep>::zero() == 0));
	EXPECT_TRUE((cxx14::chrono::duration_values<seconds::rep>::max()
		     == imax()));
	EXPECT_TRUE((cxx14::chrono::duration_values<seconds::rep>::min()
		     == -imax() - 1));
	EXPECT_TRUE((cxx14::chrono::duration_values<double>::min()
		     == -cxx14::numeric_limits<double>::max()));
	/* treat_as_floating_point 是 rep 级 trait */
	EXPECT_TRUE(!!(cxx14::chrono::treat_as_floating_point<double>::value));
	EXPECT_TRUE(!!(cxx14::chrono::treat_as_floating_point<float>::value));
	EXPECT_TRUE(!!(!cxx14::chrono::treat_as_floating_point<seconds::rep>::value));
	EXPECT_TRUE(!!(!cxx14::chrono::treat_as_floating_point<int>::value));
}

/* ------------------------------------------------------------------------- */
/* 6. 标准单位别名（契约 #20）                                                */
/* ------------------------------------------------------------------------- */
TEST(ChronoDuration, StandardAliases)
{
	EXPECT_TRUE((sizeof(nanoseconds::rep) == 8));
	EXPECT_TRUE((sizeof(microseconds::rep) == 8));
	EXPECT_TRUE((sizeof(milliseconds::rep) == 8));
	EXPECT_TRUE((sizeof(seconds::rep) == 8));
	EXPECT_TRUE((sizeof(minutes::rep) == 8));
	EXPECT_TRUE((sizeof(hours::rep) == 8));
	EXPECT_TRUE((nanoseconds(1).count() == 1));
	EXPECT_TRUE((hours(1).count() == 1));
	EXPECT_TRUE((seconds(1) == milliseconds(1000)));
	EXPECT_TRUE((minutes(1) == seconds(60)));
	EXPECT_TRUE((hours(1) == minutes(60)));
	EXPECT_TRUE((hours(1) == seconds(3600)));
	EXPECT_TRUE((microseconds(1) == nanoseconds(1000)));
}

/* ------------------------------------------------------------------------- */
/* 7. 混合单位公共类型与比较（契约 #21、#25）                                 */
/* ------------------------------------------------------------------------- */
TEST(ChronoDuration, MixedArithmeticAndComparisons)
{
	/* 公共类型取更细的单位：秒+毫秒 → 毫秒 */
	EXPECT_TRUE(((seconds(1) + milliseconds(500)).count() == 1500));
	EXPECT_TRUE((sizeof(seconds(1) + milliseconds(500))
		     == sizeof(milliseconds)));
	EXPECT_TRUE(((minutes(2) - seconds(30)).count() == 90));
	EXPECT_TRUE((sizeof(minutes(2) - seconds(30)) == sizeof(seconds)));
	EXPECT_TRUE(((hours(1) + minutes(30)).count() == 90));
	EXPECT_TRUE((sizeof(hours(1) + minutes(30)) == sizeof(minutes)));
	EXPECT_TRUE(((milliseconds(1) + nanoseconds(1000)).count() == 1001000));
	/* 比较：跨单位等价/大小 */
	EXPECT_TRUE((seconds(1) == milliseconds(1000)));
	EXPECT_TRUE((minutes(1) == seconds(60)));
	EXPECT_TRUE((seconds(1) > milliseconds(999)));
	EXPECT_TRUE((milliseconds(1500) != seconds(1)));
	EXPECT_TRUE((seconds(-1) < milliseconds(0)));
	EXPECT_TRUE((seconds(2) >= milliseconds(2000)));
	EXPECT_TRUE((seconds(2) <= milliseconds(2000)));
	/* 浮点 rep 与整型 rep 混合比较 */
	EXPECT_TRUE((cxx14::chrono::duration<double>(1.5)
		     == milliseconds(1500)));
	EXPECT_TRUE((cxx14::chrono::duration<double>(1.5)
		     > milliseconds(1400)));
}

// ---------------------------------------------------------------------------
// 补强 hunt2 变异真空洞：duration 混合 rep 的 common_type 必须走**条件表达式**
// 推导（chrono.hpp:209 的 false ? rep1 : rep2）：int 与 double 混合算术的
// 结果 rep 必须是 double，值不得截断。
// ---------------------------------------------------------------------------
TEST(Duration, MutationGapMixedRepCommonType)
{
  cxx14::chrono::duration<int> __i(1);
  cxx14::chrono::duration<double> __d(0.5);
  cxx14::chrono::duration<double> __sum = __i + __d;
  EXPECT_DOUBLE_EQ(1.5, __sum.count());

  cxx14::chrono::duration<double> __diff = __i - __d;
  EXPECT_DOUBLE_EQ(0.5, __diff.count());

  // unsigned char/char 的混合：条件表达式不做整型提升（BUG-CHRONO-001 回归）
  cxx14::chrono::duration<unsigned char> __uc(
      static_cast<unsigned char>(200));
  cxx14::chrono::duration<unsigned char> __uc2(
      static_cast<unsigned char>(100));
  cxx14::chrono::duration<unsigned char> __ucs = __uc + __uc2;
  EXPECT_EQ(static_cast<unsigned char>(44), __ucs.count());
}
