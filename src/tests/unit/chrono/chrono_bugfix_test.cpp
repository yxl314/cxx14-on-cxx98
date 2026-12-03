// src/tests/unit/chrono/chrono_bugfix_test.cpp
// chrono 模块回归用例（修复 reports/fix_chrono.md 的 BUG-CHRONO-001/002/004）：
//
//   1) BUG-CHRONO-001（窄整型 rep 的整型提升）：
//      C++14 [meta.trans.other] 的 common_type<Rep1, Rep2> 是
//      decay<decltype(false ? declval<Rep1>() : declval<Rep2>())>——**同类型时不
//      做整型提升**。修复前 __rep_common_type 用 __typeof__(a + b)，short+short
//      → int，导致 duration<short>/<unsigned char>/<bool> 的算术结果类型、
//      common_type 特化、time_point 算术全部变成 duration<int>（值也跟着变，
//      如 unsigned char(200)+unsigned char(100)：标准 44 / 修复前 300）。
//   2) BUG-CHRONO-002（static 数据成员缺类外定义）：
//      取地址（ODR 使用）必须可链接；-O0 构建下由本 TU 直接暴露（-O1+ 的
//      常量折叠会掩盖）。ratio 的成员模板用普通类外定义（vague linkage），
//      非模板的 clock::is_steady 用 weak/selectany（见头文件注释）。
//   3) BUG-CHRONO-004（3 元及以上 common_type 绕过 chrono 特化）：
//      [meta.trans.other] 的多实参 common_type 递归定义必须命中 duration/
//      time_point 的 2 元特化；修复前第三元起走条件表达式语义，rep/period 选错
//      （1e6 秒的 1/3000 计数 3000000000 会截成 -1294967296），两向可转换时
//      甚至硬错误。
//
// 编译（手动，最小闭环）：
//   g++ -std=c++98 -O2 -pthread -Wall -Wextra -pedantic -I src/include
//       -I src/third_party/googletest/include
//       src/tests/unit/chrono/chrono_bugfix_test.cpp
//       <gtest-all.o> <gtest_main.o> -o t && ./t
// 注意：本 TU 用 CXX14_TYPEOF（C++98 下 __typeof__）做类型断言，不依赖
// C++11 decltype；GCC 4.4.7 / GCC 5.4 / clang 3.8 均可编（已跨机验证）。
#include <gtest/gtest.h>
#include <cxx14/chrono/chrono.hpp>

#include <cstdio>

namespace
{

typedef cxx14::chrono::duration<short>			d_short;
typedef cxx14::chrono::duration<unsigned char>		d_uchar;
typedef cxx14::chrono::duration<signed char>		d_schar;
typedef cxx14::chrono::duration<bool>			d_bool;
typedef cxx14::chrono::duration<short, cxx14::milli>	d_short_ms;
typedef cxx14::chrono::duration<short, cxx14::ratio<1, 3> > d_short_third;
typedef cxx14::chrono::duration<int, cxx14::milli>	d_int_ms;
typedef cxx14::chrono::duration<long, cxx14::micro>	d_long_us;
typedef cxx14::chrono::duration<cxx14::int64_t, cxx14::ratio<1, 3000> >
							d_i64_3000;

struct FixClock
{
  typedef cxx14::chrono::milliseconds duration;
  static const bool is_steady = false;
};

// 3e9 用乘法构造：避免 C++98 -pedantic 在 ILP32 上对超长十进制字面量告警
// （2147483648..4294967295 的十进制字面量类型是 unsigned long，C90 规则）。
cxx14::int64_t
three_billion ()
{
  return cxx14::int64_t(3) * cxx14::int64_t(1000000000);
}

} // namespace

// ---------------------------------------------------------------------------
// 1) BUG-CHRONO-001：窄整型 rep 的公共类型（同类型不提升）
// ---------------------------------------------------------------------------
TEST(ChronoBugfix, narrow_rep_common_type)
{
  // 同类型 rep：common_type 必须保持原 rep（C++14 std: short/short/char/bool）
  EXPECT_TRUE(!!(cxx14::is_same<cxx14::common_type<d_short, d_short>::type,
				 d_short>::value));
  EXPECT_TRUE(!!(cxx14::is_same<cxx14::common_type<d_uchar, d_uchar>::type,
				 d_uchar>::value));
  EXPECT_TRUE(!!(cxx14::is_same<cxx14::common_type<d_schar, d_schar>::type,
				 d_schar>::value));
  EXPECT_TRUE(!!(cxx14::is_same<cxx14::common_type<d_bool, d_bool>::type,
				 d_bool>::value));

  // 异类型 rep：仍是条件表达式/通常算术转换的结果（short + int → int）
  EXPECT_TRUE(!!(cxx14::is_same<
		   cxx14::common_type<d_short, d_int_ms>::type,
		   cxx14::chrono::duration<int, cxx14::milli> >::value));
  EXPECT_TRUE(!!(cxx14::is_same<
		   cxx14::common_type<d_uchar, d_short>::type,
		   cxx14::chrono::duration<int> >::value));

  // duration 期限取 gcd/lcm 的语义不变（milli & ratio<1,3> → ratio<1,3000>）
  EXPECT_TRUE(!!(cxx14::is_same<
		   cxx14::common_type<d_short_ms, d_short_third>::type,
		   cxx14::chrono::duration<short, cxx14::ratio<1, 3000> >
		   >::value));
}

// ---------------------------------------------------------------------------
// 2) BUG-CHRONO-001：窄整型 rep 的算术结果类型（duration / time_point）
// ---------------------------------------------------------------------------
TEST(ChronoBugfix, narrow_rep_arithmetic_types)
{
  d_short a (2), b (3);

  // 二元算术的返回类型 = common_type<duration<Rep1,Period1>, duration<Rep2,Period2>>::type
  EXPECT_TRUE(!!(cxx14::is_same<CXX14_TYPEOF (a + b), d_short>::value));
  EXPECT_TRUE(!!(cxx14::is_same<CXX14_TYPEOF (a - b), d_short>::value));
  EXPECT_TRUE(!!(cxx14::is_same<CXX14_TYPEOF (a % b), d_short>::value));
  EXPECT_TRUE(!!(cxx14::is_same<CXX14_TYPEOF (a * short (2)), d_short>::value));
  EXPECT_TRUE(!!(cxx14::is_same<CXX14_TYPEOF (a / short (2)), d_short>::value));
  EXPECT_TRUE(!!(cxx14::is_same<CXX14_TYPEOF (+a), d_short>::value));
  EXPECT_TRUE(!!(cxx14::is_same<CXX14_TYPEOF (-a), d_short>::value));
  // 复合赋值返回 duration&：CXX14_TYPEOF 在 GCC 下是 __typeof__（对左值表达式
  // 给出去掉引用的类型），MSVC 下是 decltype（左值给 T&），故统一 remove_reference
  // 后再断言，跨编译器一致。
  EXPECT_TRUE(!!(cxx14::is_same<
		   cxx14::remove_reference<CXX14_TYPEOF (a += b)>::type,
		   d_short>::value));
  EXPECT_TRUE(!!(cxx14::is_same<
		   cxx14::remove_reference<CXX14_TYPEOF ((a += b) = b)>::type,
		   d_short>::value));

  // duration / duration 返回公共 rep（short，不是 int）
  EXPECT_TRUE(!!(cxx14::is_same<CXX14_TYPEOF (a / b), short>::value));

  // 窄 rep 的 sizeof 必须与 rep 一致（修复前是 sizeof(int)==4）
  EXPECT_EQ(sizeof (d_short), sizeof (short));
  EXPECT_EQ(sizeof (d_uchar), sizeof (unsigned char));
  EXPECT_EQ(sizeof (CXX14_TYPEOF (a + b)), sizeof (short));

  // time_point 算术的 duration 由 duration 公共类型决定
  typedef cxx14::chrono::time_point<FixClock, d_short> tp_short;
  tp_short t (d_short (1));
  EXPECT_TRUE(!!(cxx14::is_same<CXX14_TYPEOF (t + d_short (2)),
			       tp_short>::value));
  EXPECT_TRUE(!!(cxx14::is_same<CXX14_TYPEOF (t - d_short (2)),
			       tp_short>::value));
  EXPECT_TRUE(!!(cxx14::is_same<CXX14_TYPEOF (d_short (2) + t),
			       tp_short>::value));
  // time_point - time_point 返回 duration 公共类型
  EXPECT_TRUE(!!(cxx14::is_same<CXX14_TYPEOF (t - t), d_short>::value));
  EXPECT_EQ(sizeof (CXX14_TYPEOF (t + d_short (2))), sizeof (short));
}

// ---------------------------------------------------------------------------
// 3) BUG-CHRONO-001：窄整型 rep 的**值**（标准语义下的回绕/转换）
// ---------------------------------------------------------------------------
TEST(ChronoBugfix, narrow_rep_values)
{
  // unsigned char：200 + 100 = 300 → 转回 unsigned char 是 300 mod 256 = 44
  // （修复前 rep 提升成 int，得到 300）。无符号回绕是良定义行为。
  d_uchar ua (200), ub (100);
  EXPECT_EQ(static_cast<int> ((ua + ub).count ()), 44);
  EXPECT_EQ(static_cast<int> ((ub - ua).count ()),
	    static_cast<int> (static_cast<unsigned char> (100 - 200)));

  // short：小值不溢出时值不变
  d_short sa (2), sb (3);
  EXPECT_EQ(static_cast<int> ((sa + sb).count ()), 5);
  EXPECT_EQ(static_cast<int> ((sa * short (3)).count ()), 6);

  // bool：true + true = 2 → 转回 bool 是 true（值 1）
  d_bool ba (true), bb (true);
  EXPECT_TRUE((ba + bb).count ());
  EXPECT_EQ(sizeof (CXX14_TYPEOF (ba + bb)), sizeof (bool));

  // time_point 值
  typedef cxx14::chrono::time_point<FixClock, d_uchar> tp_uchar;
  tp_uchar t (d_uchar (200));
  EXPECT_EQ(static_cast<int> ((t + d_uchar (100)).time_since_epoch ().count ()),
	    44);
}

// ---------------------------------------------------------------------------
// 4) BUG-CHRONO-002：static 数据成员的 ODR 使用（取地址）必须可链接
//    -O0 构建下本 TU 直接暴露（-O1+ 常量折叠会掩盖；CI 门禁用 -O0 探针
//    probe/chrono/fix_odr.cpp 复核）。
// ---------------------------------------------------------------------------
TEST(ChronoBugfix, static_member_odr_use)
{
  // ratio 的成员模板：普通类外定义（vague linkage，多 TU 安全）
  const cxx14::intmax_t* volatile pn = &cxx14::ratio<1, 2>::num;
  const cxx14::intmax_t* volatile pd = &cxx14::ratio<1, 2>::den;
  EXPECT_EQ(static_cast<long> (*pn), 1L);
  EXPECT_EQ(static_cast<long> (*pd), 2L);

  typedef cxx14::ratio_add<cxx14::ratio<1, 3>, cxx14::ratio<1, 6> > ra;
  typedef cxx14::ratio_multiply<cxx14::ratio<2, 3>, cxx14::ratio<3, 4> > rm;
  typedef cxx14::ratio_divide<cxx14::ratio<2, 3>, cxx14::ratio<4, 5> > rd;
  const cxx14::intmax_t* volatile pan = &ra::num;
  const cxx14::intmax_t* volatile rmd = &rm::den;
  const cxx14::intmax_t* volatile rdn = &rd::num;
  EXPECT_EQ(static_cast<long> (*pan), 1L);	// 1/3 + 1/6 = 1/2
  EXPECT_EQ(static_cast<long> (*rmd), 2L);	// 2/3 * 3/4 = 1/2
  EXPECT_EQ(static_cast<long> (*rdn), 5L);	// 2/3 ÷ 4/5 = 5/6

  // 非模板 clock 静态成员：weak/selectany 定义（MSVC 由链接器直接满足）
  const bool* volatile pss = &cxx14::chrono::system_clock::is_steady;
  EXPECT_FALSE(*pss);
#if CXX14_CHRONO_HAS_STEADY_CLOCK
  const bool* volatile pst = &cxx14::chrono::steady_clock::is_steady;
  EXPECT_TRUE(*pst);
#endif
}

// ---------------------------------------------------------------------------
// 5) BUG-CHRONO-004：3~8 元 common_type<duration…>/<time_point…>
// ---------------------------------------------------------------------------
TEST(ChronoBugfix, common_type_multi_arity)
{
  typedef cxx14::chrono::duration<int, cxx14::milli>	dmi;
  typedef cxx14::chrono::duration<short, cxx14::ratio<1, 3> > dthird;
  typedef cxx14::chrono::seconds			dsec;

  // 3 元：period 取 lcm(gcd(num))、rep 取公共类型（int64_t）
  typedef cxx14::common_type<dmi, dthird, dsec>::type c3;
  EXPECT_TRUE(!!(cxx14::is_same<c3, d_i64_3000>::value));
  EXPECT_EQ(static_cast<long> (c3::period::num), 1L);
  EXPECT_EQ(static_cast<long> (c3::period::den), 3000L);
  EXPECT_EQ(sizeof (c3::rep), sizeof (cxx14::int64_t));

  // 值：1e6 秒 = 3e9 个 1/3000 秒；rep 是 int64_t 时不截断
  // （修复前 rep=int，static_cast<int>(3e9) 实现定义回绕成 -1294967296）
  c3 v (dsec (1000000));
  EXPECT_EQ(v.count (), three_billion ());

  // 4 元（minutes 参与，period 仍是 1/3000）
  typedef cxx14::common_type<dmi, dthird, dsec, cxx14::chrono::minutes>::type c4;
  EXPECT_TRUE(!!(cxx14::is_same<c4, d_i64_3000>::value));
  c4 v4 (dsec (1000000));
  EXPECT_EQ(v4.count (), three_billion ());

  // 5~8 元：同 rep 时公共类型不变
  typedef cxx14::common_type<dmi, dmi, dmi, dmi, dmi>::type c5;
  typedef cxx14::common_type<dmi, dmi, dmi, dmi, dmi, dmi>::type c6;
  typedef cxx14::common_type<dmi, dmi, dmi, dmi, dmi, dmi, dmi>::type c7;
  typedef cxx14::common_type<dmi, dmi, dmi, dmi, dmi, dmi, dmi, dmi>::type c8;
  EXPECT_TRUE(!!(cxx14::is_same<c5, dmi>::value));
  EXPECT_TRUE(!!(cxx14::is_same<c6, dmi>::value));
  EXPECT_TRUE(!!(cxx14::is_same<c7, dmi>::value));
  EXPECT_TRUE(!!(cxx14::is_same<c8, dmi>::value));

  // 不同 rep 的 3 元（修复前条件表达式两向可转换 → 歧义硬错误）
  typedef cxx14::chrono::duration<int>			di;
  typedef cxx14::chrono::duration<long>			dl;
  typedef cxx14::common_type<di, dl, dl>::type c_mixed;
  EXPECT_TRUE(!!(cxx14::is_same<c_mixed, dl>::value));

  // time_point 的 3~8 元
  typedef cxx14::chrono::time_point<FixClock, dmi>	tp_milli;
  typedef cxx14::chrono::time_point<FixClock, dthird>	tp_third;
  typedef cxx14::chrono::time_point<FixClock, dsec>	tp_sec;
  typedef cxx14::common_type<tp_milli, tp_third, tp_sec>::type ctp3;
  EXPECT_TRUE(!!(cxx14::is_same<ctp3::duration, d_i64_3000>::value));
  EXPECT_TRUE(!!(cxx14::is_same<ctp3::clock, FixClock>::value));
  typedef cxx14::common_type<tp_milli, tp_third, tp_sec, tp_milli,
			     tp_third, tp_sec, tp_milli, tp_third>::type ctp8;
  EXPECT_TRUE(!!(cxx14::is_same<ctp8::duration, d_i64_3000>::value));
}
