/* ===========================================================================
 * move 模块契约测试：tag<T> 调用点标记（task-56）
 *
 * 契约来源：本库扩展（C++98 移动语义模拟），语义以 <cxx14/move/move.hpp>
 * 公开文档与 docs/cxx14兼容说明.md §3 为准；标准侧只借用
 * [utility.arg.requirements] 的 MoveConstructible/MoveAssignable 概念。
 *
 * 覆盖契约：
 *   - tag<T> 只能显式构造（explicit），不隐式转换普通左值（负向锁定见
 *     tests/negative/move/neg_tag_implicit.cpp）；
 *   - get() 返回 T&（即使 const tag<T>& 也返回可写引用：被标记对象必须允许
 *     被搬空）；
 *   - tag<T&> 引用标签可用（BUG-MOVE-005 回归：引用归一化，无“引用的引用”）；
 *   - 取地址绕过用户重载的一元 operator&（BUG-MOVE-001 回归：代理/空指针/
 *     const-only 三形态），tag/swap/exchange 均不得被骗；
 *   - is_tag / is_rvalue 判定（顶层 cv 忽略、引用不计）。
 * =========================================================================== */

#include <cxx14/move/move.hpp>

#include <gtest/gtest.h>

namespace
{

/* 计数型 tag 可移动值类型（模块内的“标准移动类型”）。 */
struct TagPlain
{
	int v;
	int *heap;

	explicit TagPlain(int x) : v(x), heap(new int(x)) {}
	TagPlain(const TagPlain &o) : v(o.v), heap(new int(*o.heap)) {}
	TagPlain(const cxx14::tag<TagPlain> &o) : v(o.get().v), heap(o.get().heap)
	{
		o.get().v = -1;
		o.get().heap = 0;
	}
	TagPlain &operator=(const TagPlain &o)
	{
		v = o.v;
		delete heap;
		heap = o.heap ? new int(*o.heap) : 0;
		return *this;
	}
	TagPlain &operator=(const cxx14::tag<TagPlain> &o)
	{
		v = o.get().v;
		delete heap;
		heap = o.get().heap;
		o.get().v = -1;
		o.get().heap = 0;
		return *this;
	}
	~TagPlain() { delete heap; }
};

/* operator& 返回空指针（修复前 tag 消费直接段错误）。 */
struct EvilNull
{
	int v;

	explicit EvilNull(int x) : v(x) {}
	EvilNull(const EvilNull &o) : v(o.v) {}
	EvilNull(const cxx14::tag<EvilNull> &o) : v(o.get().v) { o.get().v = -1; }

	EvilNull *operator&() { return 0; }
	const EvilNull *operator&() const { return 0; }
};

/* operator& 返回“代理对象”地址（COM/CComPtr 风格句柄）。 */
struct EvilProxy
{
	int v;
	char proxy[sizeof(int) * 4];

	explicit EvilProxy(int x) : v(x)
	{
		for (int i = 0; i < (int)sizeof(proxy); ++i)
		{
			proxy[i] = 0;
		}
	}
	EvilProxy(const EvilProxy &o) : v(o.v)
	{
		for (int i = 0; i < (int)sizeof(proxy); ++i)
		{
			proxy[i] = 0;
		}
	}
	EvilProxy(const cxx14::tag<EvilProxy> &o) : v(o.get().v) { o.get().v = -1; }

	EvilProxy *operator&() { return reinterpret_cast<EvilProxy *>(proxy); }
	const EvilProxy *operator&() const { return reinterpret_cast<const EvilProxy *>(proxy); }
};

/* 只有 const 版 operator&（const 正确风格；修复前 move 编译失败）。 */
struct EvilConstOnly
{
	int v;

	explicit EvilConstOnly(int x) : v(x) {}
	EvilConstOnly(const EvilConstOnly &o) : v(o.v) {}
	EvilConstOnly(const cxx14::tag<EvilConstOnly> &o) : v(o.get().v) { o.get().v = -1; }

	const EvilConstOnly *operator&() const { return 0; }
};

} // namespace

TEST(MoveTag, ConstructGetAndWriteThrough)
{
	TagPlain p(7);
	cxx14::tag<TagPlain> t(p);
	EXPECT_EQ(7, t.get().v);

	/* get() 返回可写引用：被标记对象必须允许被搬空。 */
	t.get().v = 9;
	EXPECT_EQ(9, p.v);
	EXPECT_EQ(7, *(p.heap)); /* v 与 *heap 是两份独立存储 */

	/* const tag<T>& 的 get() 仍返回 T&（契约：const 可写语义）。 */
	const cxx14::tag<TagPlain> &ct = t;
	ct.get().v = 11;
	EXPECT_EQ(11, p.v);
}

TEST(MoveTag, ReferenceTagNormalization)
{
	/* BUG-MOVE-005 回归：tag<T&> 必须可实例化（引用归一化，get 返回被引用对象）。 */
	int x = 5;
	cxx14::tag<int &> ti(x);
	EXPECT_EQ(5, ti.get());
	ti.get() = 6;
	EXPECT_EQ(6, x);

	const int cx = 7;
	cxx14::tag<const int &> tci(cx);
	EXPECT_EQ(7, tci.get());

	TagPlain p(3);
	cxx14::tag<TagPlain &> tp(p);
	tp.get().v = 4;
	EXPECT_EQ(4, p.v);

	EXPECT_TRUE(!!cxx14::is_tag<cxx14::tag<int &> >::value);
}

TEST(MoveTag, IsTagAndIsRvalueTraits)
{
	typedef cxx14::tag<TagPlain> tag_t;
	typedef cxx14::rvalue<TagPlain> rv_t;

	EXPECT_TRUE(!!cxx14::is_tag<tag_t>::value);
	EXPECT_TRUE(!!cxx14::is_tag<const tag_t>::value);
	EXPECT_TRUE(!!cxx14::is_tag<volatile tag_t>::value);
	EXPECT_TRUE(!!cxx14::is_tag<rv_t>::value);
	EXPECT_TRUE(!!cxx14::is_tag<const rv_t>::value);
	EXPECT_FALSE(!!cxx14::is_tag<TagPlain>::value);
	EXPECT_FALSE(!!cxx14::is_tag<tag_t &>::value);

	EXPECT_TRUE(!!cxx14::is_rvalue<rv_t>::value);
	EXPECT_TRUE(!!cxx14::is_rvalue<const rv_t>::value);
	EXPECT_FALSE(!!cxx14::is_rvalue<tag_t>::value);
	EXPECT_FALSE(!!cxx14::is_rvalue<TagPlain>::value);
	EXPECT_FALSE(!!cxx14::is_rvalue<rv_t &>::value);
}

TEST(MoveTag, AddressOfBypassesOverloadedOperatorAddress)
{
	/* BUG-MOVE-001 回归（P1）：三种重载 operator& 的合法形态下 tag 仍取真实地址。
	 * 判据：通过 tag 写值必须落到原对象；消费后原对象被搬空。 */

	/* (a) operator& 返回空指针：修复前消费即段错误。 */
	{
		EvilNull e(42);
		cxx14::tag<EvilNull> t = cxx14::move(e);
		EXPECT_EQ(42, t.get().v);
		t.get().v = 43;
		EXPECT_EQ(43, e.v);

		EvilNull moved(cxx14::move(e));
		EXPECT_EQ(43, moved.v);
		EXPECT_EQ(-1, e.v);
	}

	/* (b) operator& 返回代理对象地址：修复前 tag 指向代理缓冲区。 */
	{
		EvilProxy e(100);
		cxx14::tag<EvilProxy> t = cxx14::move(e);
		EXPECT_EQ(100, t.get().v);
		t.get().v = 101;
		EXPECT_EQ(101, e.v);
		bool proxy_untouched = true;
		for (int i = 0; i < (int)sizeof(e.proxy); ++i)
		{
			if (e.proxy[i] != 0)
			{
				proxy_untouched = false;
			}
		}
		EXPECT_TRUE(proxy_untouched);

		EvilProxy moved(cxx14::move(e));
		EXPECT_EQ(101, moved.v);
		EXPECT_EQ(-1, e.v);
	}

	/* (c) 只有 const 版 operator&：修复前 tag 构造编译失败。 */
	{
		EvilConstOnly e(7);
		cxx14::tag<EvilConstOnly> t = cxx14::move(e);
		EXPECT_EQ(7, t.get().v);
		t.get().v = 8;
		EXPECT_EQ(8, e.v);
	}
}

/* move 模块私有的最小元编程别名（P21 起统一来自 detail/traits_minimal.hpp）：
 * false_type/true_type 必须分别解析到标准假/真类型；数组形态判定三件套
 * （is_array 主模板/T[]/T[N]）在 move 的平凡移动与函数类型判据里使用。
 * 覆盖变异 move-r004/r005（using 别名指向错误 minimal 类型）与
 * move-r012（is_array<T[]> 特化基类 true_type → false_type）。 */
TEST(MoveTag, DetailMinimalAliasesAndArrayTrait)
{
	EXPECT_FALSE(!!cxx14::move_detail::false_type::value);
	EXPECT_TRUE(!!cxx14::move_detail::true_type::value);
	EXPECT_FALSE(!!cxx14::move_detail::is_array<int>::value);
	EXPECT_TRUE(!!cxx14::move_detail::is_array<int[]>::value);
	EXPECT_TRUE(!!cxx14::move_detail::is_array<int[3]>::value);
}
