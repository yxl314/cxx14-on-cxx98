/* ===========================================================================
 * utility 契约测试：pair 的 tag 转发构造与 std::pair 互操作构造。
 *
 * 背景：C++14 的关联容器 emplace/insert/operator[] 在节点内就地构造
 * pair<const K,V>（[associative.reqmts]），依赖 pair 的转发构造
 * `pair(U1&&, U2&&)`。C++98 无右值引用/变参，本库用 tag<T> 载体表达同一语义：
 *   pair(const tag<U1>&, const tag<U2>&)   —— (tag,tag)
 *   pair(const tag<U1>&, param(T2))         —— (tag,value)
 *   pair(param(T1), const tag<U2>&)         —— (value,tag)
 * 另有 `pair(const std::pair<U1,U2>&)` 互操作构造：C++98 的 std::make_pair 返回
 * std::pair，而 C++14 习惯写法 `m.insert(std::make_pair(move(k), v))` 要求两个
 * pair 类型互通。
 *
 * 历史逃逸点：关联容器 map/unordered_map 的 move-only 键曾因 pair 缺这些入口而
 * 整类用法不可用（BUG-COMPOSITE-003 / fix_pair_tag）。本 TU 用“可观察的
 * move-only 元素 + map 消费方见证”把该契约钉住。
 * =========================================================================== */

#include <cxx14/container/container.hpp>
#include <cxx14/utility/utility.hpp>

#include <gtest/gtest.h>

#include <utility> /* 宿主 C++98 std::pair / std::make_pair：互操作构造契约用 */

namespace
{

/* 可观察的 move-only 元素：拷贝构造/拷贝赋值私有（C++98 的“deleted”表达），
   只提供 tag 移动构造/赋值。moved_from 记录源是否被搬走。 */
struct MoveOnly
{
	int value;
	bool moved_from;

	MoveOnly() : value(0), moved_from(false) {}
	explicit MoveOnly(int v) : value(v), moved_from(false) {}

	explicit MoveOnly(const cxx14::tag<MoveOnly> &t)
	    : value(t.get().value), moved_from(false)
	{
		t.get().moved_from = true;
	}

	MoveOnly &operator=(const cxx14::tag<MoveOnly> &t)
	{
		value = t.get().value;
		moved_from = false;
		t.get().moved_from = true;
		return *this;
	}

	bool operator<(const MoveOnly &rhs) const { return value < rhs.value; }

	bool operator==(const MoveOnly &rhs) const { return value == rhs.value; }

  private:
	MoveOnly(const MoveOnly &);
	MoveOnly &operator=(const MoveOnly &);
};

} // namespace

/* ------------------------------------------------------------------------- */
/* 1. (tag, tag)：两个元素都就地移动构造                                     */
/* ------------------------------------------------------------------------- */
TEST(UtilityPairTag, TagTagCtor)
{
	MoveOnly k;
	k.value = 7;
	MoveOnly v;
	v.value = 9;

	cxx14::pair<MoveOnly, MoveOnly> p(cxx14::move(k), cxx14::move(v));
	EXPECT_EQ(7, p.first.value);
	EXPECT_EQ(9, p.second.value);
	/* 源被搬运：moved_from 置位（tag 构造语义） */
	EXPECT_TRUE(k.moved_from);
	EXPECT_TRUE(v.moved_from);
}

/* ------------------------------------------------------------------------- */
/* 2. (tag, value) / (value, tag)：单侧转发                                 */
/* ------------------------------------------------------------------------- */
TEST(UtilityPairTag, TagValueCtor)
{
	MoveOnly k;
	k.value = 3;
	cxx14::pair<MoveOnly, int> p(cxx14::move(k), 42);
	EXPECT_EQ(3, p.first.value);
	EXPECT_EQ(42, p.second);
	EXPECT_TRUE(k.moved_from);

	int x = 1;
	MoveOnly v;
	v.value = 5;
	cxx14::pair<int, MoveOnly> q(x, cxx14::move(v));
	EXPECT_EQ(1, q.first);
	EXPECT_EQ(5, q.second.value);
	EXPECT_TRUE(v.moved_from);
}

/* ------------------------------------------------------------------------- */
/* 3. const 元素（map 的 value_type 形态 pair<const K,V>）：tag 初始化 const 成员 */
/* ------------------------------------------------------------------------- */
TEST(UtilityPairTag, ConstKeyCtor)
{
	MoveOnly k;
	k.value = 11;
	cxx14::pair<const MoveOnly, int> p(cxx14::move(k), 22);
	EXPECT_EQ(11, p.first.value);
	EXPECT_EQ(22, p.second);
	EXPECT_TRUE(k.moved_from);

	/* 元素类型是 const MoveOnly：first 的静态类型必须是 const（不可赋值） */
	EXPECT_TRUE((cxx14::is_const<cxx14::pair<const MoveOnly, int>::first_type>::value));
}

/* ------------------------------------------------------------------------- */
/* 4. std::pair 互操作构造（含 std::make_pair 与 tag 载体）                  */
/* ------------------------------------------------------------------------- */
TEST(UtilityPairTag, StdPairInteropCtor)
{
	std::pair<int, int> sp(1, 2);
	cxx14::pair<long, long> ip(sp);
	EXPECT_EQ(1L, ip.first);
	EXPECT_EQ(2L, ip.second);

	cxx14::pair<const int, int> mp = std::make_pair(3, 4);
	EXPECT_EQ(3, mp.first);
	EXPECT_EQ(4, mp.second);

	/* 移动惯用法：std::make_pair(move(k), v) → std::pair<tag<MoveOnly>, int>
	   → 经互操作构造就地转移进 pair<const MoveOnly, int>。 */
	MoveOnly k;
	k.value = 8;
	std::pair<cxx14::tag<MoveOnly>, int> moved = std::make_pair(cxx14::move(k), 5);
	cxx14::pair<const MoveOnly, int> val(moved);
	EXPECT_EQ(8, val.first.value);
	EXPECT_EQ(5, val.second);
	EXPECT_TRUE(k.moved_from);
}

/* ------------------------------------------------------------------------- */
/* 5. 消费方见证：map 的 move-only 键（emplace / insert(make_pair) / operator[]） */
/* ------------------------------------------------------------------------- */
TEST(UtilityPairTag, MapMoveOnlyKeyWitness)
{
	typedef cxx14::map<MoveOnly, int> Map;

	/* emplace(move(k), v)：树内就地构造 pair<const MoveOnly,int>(tag, value) */
	{
		Map m;
		MoveOnly k;
		k.value = 1;
		m.emplace(cxx14::move(k), 10);
		EXPECT_EQ((std::size_t)1, m.size());
		EXPECT_TRUE(k.moved_from);
		Map::iterator it = m.begin();
		EXPECT_EQ(10, it->second);
		EXPECT_EQ(1, it->first.value);
	}

	/* insert(std::make_pair(move(k), v))：C++14 惯用法，走 pair 互操作构造 */
	{
		Map m;
		MoveOnly k;
		k.value = 2;
		m.insert(std::make_pair(cxx14::move(k), 20));
		EXPECT_EQ((std::size_t)1, m.size());
		EXPECT_EQ(20, m.begin()->second);
	}

	/* operator[](tag)：移动构造键后插入 */
	{
		Map m;
		MoveOnly k;
		k.value = 3;
		m[cxx14::move(k)] = 30;
		EXPECT_EQ((std::size_t)1, m.size());
		EXPECT_EQ(30, m.begin()->second);
	}
}

/* ------------------------------------------------------------------------- */
/* 6. tag 移动赋值入口（tag 构造的对称面；pair 元素赋值时容器内部使用）      */
/* ------------------------------------------------------------------------- */
TEST(UtilityPairTag, ElementTagAssignment)
{
	MoveOnly a;
	a.value = 1;
	MoveOnly b;
	b.value = 2;
	a = cxx14::move(b);
	EXPECT_EQ(2, a.value);
	EXPECT_TRUE(b.moved_from);

	/* pair 元素经 tag 赋值形态：先 tag 移动构造，再对元素 tag 赋值 */
	cxx14::pair<MoveOnly, int> p(cxx14::move(a), 1);
	MoveOnly c;
	c.value = 9;
	p.first = cxx14::move(c);
	EXPECT_EQ(9, p.first.value);
	EXPECT_TRUE(c.moved_from);
}

/* ------------------------------------------------------------------------- */
/* pair 的 tag 移动构造/赋值（C++14 pair 移动构造/移动赋值的 C++98 载体）    */
/* 狩猎 FIND-UTILITY-002 修复回归：pair 原先无 tag 构造/赋值入口，exchange  */
/* 与 rvalue<pair> 载体链路对 move-only 元素 pair 不可用。                    */
/* ------------------------------------------------------------------------- */
TEST(UtilityPairTag, TagMoveCtorAndAssign)
{
	/* tag 移动构造 + 逐元素 tag 赋值（move-only 元素） */
	MoveOnly a;
	a.value = 1;
	MoveOnly b;
	b.value = 2;
	cxx14::pair<MoveOnly, int> p(cxx14::move(a), 10);
	cxx14::pair<MoveOnly, int> q(cxx14::move(p));
	EXPECT_EQ(1, q.first.value);
	EXPECT_EQ(10, q.second);
	EXPECT_TRUE(p.first.moved_from);

	MoveOnly c;
	c.value = 7;
	q.first = cxx14::move(c);
	EXPECT_EQ(7, q.first.value);
	EXPECT_TRUE(c.moved_from);

	/* 引用元素：tag 构造绑定同一 referent（C++14 引用成员移动构造语义） */
	int x = 3;
	int y = 4;
	cxx14::pair<int &, int &> r(x, y);
	cxx14::pair<int &, int &> s(cxx14::move(r));
	s.first = 30;
	s.second = 40;
	EXPECT_EQ(30, x);
	EXPECT_EQ(40, y);

	/* 引用元素 tag 赋值写穿 referent */
	int u = 5;
	int v = 6;
	int u2 = 50;
	int v2 = 60;
	cxx14::pair<int &, int &> t1(u, v);
	cxx14::pair<int &, int &> t2(u2, v2);
	t1 = cxx14::move(t2);
	EXPECT_EQ(50, u);
	EXPECT_EQ(60, v);

	/* move-only 元素 pair 的 tag 移动构造（第二轮：源已是 moved-from） */
	cxx14::pair<MoveOnly, int> z(cxx14::move(q));
	EXPECT_EQ(7, z.first.value);
	EXPECT_TRUE(q.first.moved_from);
}
