/* ===========================================================================
 * utility 契约测试：[utility] 20.2 的 exchange / forward / move / declval /
 * swap —— 由本模块聚合头转出（实现位于 move/type_traits 模块，本库契约面在
 * utility 模块验收；本 TU 只 include <cxx14/utility/utility.hpp> 验证可达性）。
 *
 * 历史逃逸点：exchange 自交换保护、declval 的引用折叠/void 形态、
 * tag 载体交换（move-only）。
 * 双标准差分：oracle/exchange_stdref.cpp（C++14 std::exchange）。
 * =========================================================================== */

#include <cxx14/utility/utility.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include "exchange_cases.hpp"

namespace
{

/* 普通类类型：验证通用 swap（[utility.swap]；标量 swap 由宿主 std::swap 提供，
   本库刻意不重载标量以避免与 std::swap 二义，见契约文件 C/B 类边界）。 */
struct Swappable
{
	int value;
	Swappable() : value(0) {}
	explicit Swappable(int v) : value(v) {}
};

/* move-only 元素（tag 构造/赋值），用于 exchange(T&, tag<T>) 路径。 */
struct Mo
{
	int value;
	bool moved_from;

	Mo() : value(0), moved_from(false) {}
	explicit Mo(int v) : value(v), moved_from(false) {}

	explicit Mo(const cxx14::tag<Mo> &t)
	    : value(t.get().value), moved_from(false)
	{
		t.get().moved_from = true;
	}

	Mo &operator=(const cxx14::tag<Mo> &t)
	{
		value = t.get().value;
		moved_from = false;
		t.get().moved_from = true;
		return *this;
	}

  private:
	Mo(const Mo &);
	Mo &operator=(const Mo &);
};

/* 仅拷贝赋值 + explicit tag 移动构造的元素（狩猎 FIND-UTILITY-002 的
   “explicit tag 构造 + 常见拷贝赋值”原型；std 等价类型可移动赋值）。 */
struct EtCopyAssign
{
	int value;

	explicit EtCopyAssign(int v) : value(v) {}
	EtCopyAssign(const EtCopyAssign &o) : value(o.value) {}
	EtCopyAssign &operator=(const EtCopyAssign &o)
	{
		value = o.value;
		return *this;
	}
	explicit EtCopyAssign(const cxx14::tag<EtCopyAssign> &t)
	    : value(t.get().value)
	{
		t.get().value = -1;
	}
};

/* ---- oracle 求值函数（与 oracle/exchange_stdref.cpp 同名同义） ------------- */

int case_old_value()
{
	int v = 1;
	return cxx14::exchange(v, 5);
}

int case_new_value()
{
	int v = 1;
	cxx14::exchange(v, 5);
	return v;
}

int case_self_exchange_old()
{
	int v = 7;
	return cxx14::exchange(v, v);
}

int case_self_exchange_state()
{
	int v = 7;
	cxx14::exchange(v, v);
	return v;
}

int case_long_value()
{
	long v = 10;
	long old = cxx14::exchange(v, 20L);
	return (int)(old + v);
}

} // namespace

#define UT_EXCHANGE_CASE(name, expr) { #name, (int)(expr) },
static const UT_EXCHANGE_CASE ut_exchange_cases[] = {
	UT_EXCHANGE_CASE(exchange_old_value, (case_old_value()))
	UT_EXCHANGE_CASE(exchange_new_value, (case_new_value()))
	UT_EXCHANGE_CASE(exchange_self_old, (case_self_exchange_old()))
	UT_EXCHANGE_CASE(exchange_self_state, (case_self_exchange_state()))
	UT_EXCHANGE_CASE(exchange_long_sum, (case_long_value()))
};
#undef UT_EXCHANGE_CASE

/* ------------------------------------------------------------------------- */
/* 1. oracle 差分：exchange 基础语义与 std::exchange 一致                    */
/* ------------------------------------------------------------------------- */
TEST(UtilityExchange, OracleMatchesStd)
{
	const UT_EXCHANGE_CASE *std_cases = ut_exchange_std_cases();
	const int std_count = ut_exchange_std_count();
	const int local_count =
	    (int)(sizeof(ut_exchange_cases) / sizeof(ut_exchange_cases[0]));
	ASSERT_EQ(std_count, local_count) << "两侧用例数不一致";
	for (int i = 0; i < std_count; ++i)
	{
		EXPECT_STREQ(ut_exchange_cases[i].name, std_cases[i].name) << "case #" << i;
		EXPECT_EQ(std_cases[i].value, ut_exchange_cases[i].value)
		    << "case " << ut_exchange_cases[i].name;
	}
}

/* ------------------------------------------------------------------------- */
/* 2. exchange 值语义：返回旧值、写入新值（含非 int 类型）                   */
/* ------------------------------------------------------------------------- */
TEST(UtilityExchange, ValueSemantics)
{
	int v = 1;
	int old = cxx14::exchange(v, 5);
	EXPECT_EQ(1, old);
	EXPECT_EQ(5, v);

	long lv = 10;
	long lold = cxx14::exchange(lv, 20L);
	EXPECT_EQ(10L, lold);
	EXPECT_EQ(20L, lv);

	/* 自交换：返回旧值、对象保持原值（[utility.exchange] 自交换语义） */
	int s = 7;
	int sold = cxx14::exchange(s, s);
	EXPECT_EQ(7, sold);
	EXPECT_EQ(7, s);
}

/* ------------------------------------------------------------------------- */
/* 3. exchange(T&, tag<T>)：move-only 就地交换，旧值经 rvalue<T> 载体交付   */
/* ------------------------------------------------------------------------- */
TEST(UtilityExchange, TagCarrierMoveOnly)
{
	/* 非自交换：把 a 的旧值搬进载体，b 的值移动进 a */
	Mo a(1);
	Mo b(2);
	cxx14::rvalue<Mo> old = cxx14::exchange(a, cxx14::move(b));
	EXPECT_FALSE(old.empty());
	EXPECT_EQ(1, old.get().value);
	EXPECT_EQ(2, a.value);
	EXPECT_TRUE(b.moved_from);

	/* 自交换：只把旧值搬进载体、不再对对象赋值（保护移动后对象） */
	Mo c(9);
	cxx14::rvalue<Mo> cold = cxx14::exchange(c, cxx14::move(c));
	EXPECT_FALSE(cold.empty());
	EXPECT_EQ(9, cold.get().value);
	EXPECT_EQ(9, c.value);
}

/* ------------------------------------------------------------------------- */
/* 4. declval：引用折叠/void 形态（C++98 近似：T&，仅未求值上下文）          */
/* ------------------------------------------------------------------------- */
TEST(UtilityDeclval, ReferenceCollapsing)
{
	/* declval 只声明不定义：只能进 sizeof/模板实参等未求值上下文。 */
	EXPECT_EQ(sizeof(int), sizeof(cxx14::declval<int>()));
	EXPECT_EQ(sizeof(int), sizeof(cxx14::declval<int &>()));
	EXPECT_EQ(sizeof(int), sizeof(cxx14::declval<const int &>()));
	EXPECT_EQ(sizeof(int), sizeof(cxx14::declval<volatile int &>()));

	/* 引用折叠：declval<const T&>() 返回 const T&（不再叠加引用）；
	   条件表达式按公共类型归一（int& 与 long& → long）。 */
	EXPECT_EQ(sizeof(long),
	          sizeof(true ? cxx14::declval<int>() : cxx14::declval<long>()));

	/* declval<void>/cv void 形态 → void（common_type<void,void> 为 void） */
	EXPECT_TRUE((cxx14::is_void<cxx14::common_type<void, void>::type>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::common_type<const int &, int &>::type,
	                            int>::value));
}

/* ------------------------------------------------------------------------- */
/* 5. forward/move 可达性与 tag 形态（[utility.forward]/[utility.move]）     */
/* ------------------------------------------------------------------------- */
TEST(UtilityMoveForward, ReachabilityAndForms)
{
	/* 平凡类型 move 返回值副本（不搬空） */
	int i = 5;
	int mi = cxx14::move(i);
	EXPECT_EQ(5, mi);
	EXPECT_EQ(5, i);

	/* 非平凡类型 move 返回 tag<T> 标记（引用原对象） */
	Mo m(3);
	cxx14::tag<Mo> t = cxx14::move(m);
	EXPECT_TRUE(&t.get() == &m);

	/* forward：tag/rvalue 透传为 tag，const 左值透传为 const& */
	cxx14::tag<Mo> ft = cxx14::forward(t);
	EXPECT_TRUE(&ft.get() == &m);
	int const ci = 7;
	int const &fci = cxx14::forward(ci);
	EXPECT_TRUE(&fci == &ci);
}

/* ------------------------------------------------------------------------- */
/* 6. swap 可达性：通用 swap / 数组 swap（[utility.swap]）                    */
/* ------------------------------------------------------------------------- */
TEST(UtilitySwap, Reachability)
{
	/* 类类型：通用 swap（三交换；类元素不走标量特化） */
	Swappable a(1), b(2);
	cxx14::swap(a, b);
	EXPECT_EQ(2, a.value);
	EXPECT_EQ(1, b.value);

	/* 数组元素与数组整体（[swappable.requirements]；数组逐元素交换） */
	Swappable left[3] = {Swappable(1), Swappable(2), Swappable(3)};
	Swappable right[3] = {Swappable(4), Swappable(5), Swappable(6)};
	cxx14::swap(left, right);
	EXPECT_EQ(4, left[0].value);
	EXPECT_EQ(5, left[1].value);
	EXPECT_EQ(6, left[2].value);
	EXPECT_EQ(1, right[0].value);
	EXPECT_EQ(2, right[1].value);
	EXPECT_EQ(3, right[2].value);

	/* 数组 swap 的标量元素路径也可用（swap_element 内部分派） */
	int ia[2] = {1, 2};
	int ib[2] = {3, 4};
	cxx14::swap(ia, ib);
	EXPECT_EQ(3, ia[0]);
	EXPECT_EQ(1, ib[0]);
}

/* ------------------------------------------------------------------------- */
/* 6. pair 的 tag 载体 exchange（狩猎 FIND-UTILITY-002 回归）                 */
/* ------------------------------------------------------------------------- */
TEST(UtilityExchange, PairTagCarrier)
{
	/* 6.1 平凡元素 pair：旧值经 rvalue<pair> 载体交付、新值 tag 移动赋值 */
	cxx14::pair<int, double> a(1, 2.0);
	cxx14::pair<int, double> b(3, 4.0);
	cxx14::rvalue<cxx14::pair<int, double> > aold
	    = cxx14::exchange(a, cxx14::move(b));
	EXPECT_FALSE(aold.empty());
	EXPECT_EQ(1, aold.get().first);
	EXPECT_EQ(2.0, aold.get().second);
	EXPECT_EQ(3, a.first);
	EXPECT_EQ(4.0, a.second);

	/* 6.2 explicit tag 构造 + 仅拷贝赋值元素：pair 经 tag 赋值/构造的
	   拷贝回退路径可用（本用例在修复前编译失败） */
	cxx14::pair<EtCopyAssign, int> e1(EtCopyAssign(5), 6);
	cxx14::pair<EtCopyAssign, int> e2(EtCopyAssign(7), 8);
	cxx14::rvalue<cxx14::pair<EtCopyAssign, int> > eold
	    = cxx14::exchange(e1, cxx14::move(e2));
	EXPECT_FALSE(eold.empty());
	EXPECT_EQ(5, eold.get().first.value);
	EXPECT_EQ(6, eold.get().second);
	EXPECT_EQ(7, e1.first.value);
	EXPECT_EQ(8, e1.second);

	/* 6.3 move-only 元素 pair：tag 构造 + tag 赋值 + rvalue 载体全链路
	   （修复前 exchange 两条入口都不可用） */
	Mo m1(9);
	Mo m2(11);
	cxx14::pair<Mo, int> p1(cxx14::move(m1), 10);
	cxx14::pair<Mo, int> p2(cxx14::move(m2), 12);
	cxx14::rvalue<cxx14::pair<Mo, int> > mold
	    = cxx14::exchange(p1, cxx14::move(p2));
	EXPECT_FALSE(mold.empty());
	EXPECT_EQ(9, mold.get().first.value);
	EXPECT_EQ(10, mold.get().second);
	EXPECT_EQ(11, p1.first.value);
	EXPECT_EQ(12, p1.second);
	EXPECT_TRUE(m2.moved_from);

	/* 6.4 引用元素 pair：tag 构造/赋值按 C++14 语义绑定同一 referent
	   （exchange 的旧值载体别名 referent，赋值写穿） */
	int x = 1;
	int y = 2;
	cxx14::pair<int &, int &> r1(x, y);
	cxx14::pair<int &, int &> r2(y, x);
	cxx14::rvalue<cxx14::pair<int &, int &> > rold
	    = cxx14::exchange(r1, cxx14::move(r2));
	EXPECT_FALSE(rold.empty());
	EXPECT_EQ(2, x);
	EXPECT_EQ(2, y);
	EXPECT_EQ(x, rold.get().first);
	EXPECT_EQ(y, rold.get().second);
}
