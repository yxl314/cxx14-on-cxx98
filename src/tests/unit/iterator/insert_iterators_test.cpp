/* ===========================================================================
 * 插入迭代器（[insert.iterators] 24.5.2 / 24.5.3 / 24.5.4）契约：
 *   - back_insert_iterator / front_insert_iterator / insert_iterator 五件套
 *     （value_type/difference_type/pointer/reference 均为 void、category=output）；
 *   - operator= 写入容器（const& 形态）+ tag 载体移动赋值（B 类：C++14 的 T&& 载体）；
 *   - operator* / ++ 返回自身引用，且不推进（除 insert_iterator 内部位置推进）；
 *   - back_inserter/front_inserter/inserter 工厂函数；
 *   - 容器地址绕过用户重载 operator&（BUG 同族回归）。
 * =========================================================================== */

#include <cxx14/iterator/iterator.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <list>
#include <vector>

#include "iterator_util.hpp"

using itest::same_type;

/* 容器值类型为 Counted 的自足容器：验证 tag 移动赋值载体（不依赖 container 模块） */
struct TagBag
{
	typedef itest::Counted value_type;
	typedef itest::Counted *iterator;
	typedef itest::Counted *const_iterator;

	itest::Counted *data;
	int size;
	itest::Counted *operator&()
	{
		return reinterpret_cast<itest::Counted *>(0); /* 恶意 operator& */
	}

	TagBag() : data(0), size(0) { data = new itest::Counted[8]; }
	~TagBag() { delete[] data; }
	iterator begin() { return data; }
	iterator end() { return data + size; }
	iterator insert(iterator pos, const value_type &v)
	{
		int off = (int)(pos - data);
		for (int i = size; i > off; --i)
			data[i] = data[i - 1];
		data[off] = itest::Counted(v);
		++size;
		return data + off;
	}
	/* tag 移动插入：C++14 的 insert(pos, T&&) 载体 */
	iterator insert(iterator pos, const cxx14::tag<itest::Counted> &t)
	{
		int off = (int)(pos - data);
		for (int i = size; i > off; --i)
			data[i] = itest::Counted(data[i - 1].v);
		data[off] = itest::Counted(t); /* tag 移动构造 */
		++size;
		return data + off;
	}
	void push_back(const value_type &v) { insert(data + size, v); }
	void push_back(const cxx14::tag<value_type> &t) { insert(data + size, t); }
	void push_front(const value_type &v) { insert(data, v); }
};

TEST(IteratorInsert, TypedefsAndFactories)
{
	EXPECT_TRUE((same_type<cxx14::back_insert_iterator<std::vector<int> >::value_type, void>::value));
	EXPECT_TRUE((same_type<cxx14::back_insert_iterator<std::vector<int> >::difference_type, void>::value));
	EXPECT_TRUE((same_type<cxx14::back_insert_iterator<std::vector<int> >::pointer, void>::value));
	EXPECT_TRUE((same_type<cxx14::back_insert_iterator<std::vector<int> >::reference, void>::value));
	EXPECT_TRUE((same_type<cxx14::back_insert_iterator<std::vector<int> >::iterator_category,
	                       cxx14::output_iterator_tag>::value));

	EXPECT_TRUE((same_type<cxx14::front_insert_iterator<std::list<int> >::iterator_category,
	                       cxx14::output_iterator_tag>::value));
	EXPECT_TRUE((same_type<cxx14::insert_iterator<std::vector<int> >::iterator_category,
	                       cxx14::output_iterator_tag>::value));

	/* 工厂函数返回类型（编译期拷贝初始化即类型校验） */
	std::vector<int> v;
	std::list<int> l;
	std::vector<int>::iterator vi = v.begin();
	cxx14::back_insert_iterator<std::vector<int> > bi = cxx14::back_inserter(v);
	cxx14::front_insert_iterator<std::list<int> > fi = cxx14::front_inserter(l);
	cxx14::insert_iterator<std::vector<int> > ii = cxx14::inserter(v, vi);
	EXPECT_EQ((std::size_t)(&bi != 0) + (std::size_t)(&fi != 0) + (std::size_t)(&ii != 0), 3u);
	(void)vi;
}

TEST(IteratorInsert, BackInserterWrites)
{
	std::vector<int> v;
	cxx14::back_insert_iterator<std::vector<int> > out(cxx14::back_inserter(v));
	*out = 1;
	++out;
	*out = 2;
	out++;
	*out = 3;
	/* operator* 返回自身引用，可连续赋值 */
	*(*out = 4) = 5;
	ASSERT_EQ(v.size(), 5u);
	EXPECT_EQ(v[0], 1);
	EXPECT_EQ(v[1], 2);
	EXPECT_EQ(v[2], 3);
	EXPECT_EQ(v[3], 4);
	EXPECT_EQ(v[4], 5);

	/* 手工循环等价 std::copy 形态 */
	std::vector<int> w;
	cxx14::back_insert_iterator<std::vector<int> > o2(w);
	for (int i = 0; i < 4; ++i)
		*o2++ = i * 7;
	ASSERT_EQ(w.size(), 4u);
	EXPECT_EQ(w[3], 21);
}

TEST(IteratorInsert, FrontInserterWrites)
{
	std::list<int> l;
	cxx14::front_insert_iterator<std::list<int> > out(cxx14::front_inserter(l));
	*out = 1;
	*out = 2;
	*out = 3;
	ASSERT_EQ(l.size(), 3u);
	EXPECT_EQ(l.front(), 3);
	EXPECT_EQ(l.back(), 1);
}

TEST(IteratorInsert, InsertInserterWrites)
{
	std::vector<int> v;
	v.push_back(1);
	v.push_back(9);
	cxx14::insert_iterator<std::vector<int> > out(cxx14::inserter(v, v.begin() + 1));
	*out = 2;
	*out = 3;
	*out = 4;
	ASSERT_EQ(v.size(), 5u);
	EXPECT_EQ(v[0], 1);
	EXPECT_EQ(v[1], 2);
	EXPECT_EQ(v[2], 3);
	EXPECT_EQ(v[3], 4);
	EXPECT_EQ(v[4], 9);
}

TEST(IteratorInsert, TagMoveAssignment)
{
	itest::Counted::reset();
	TagBag bag;
	itest::Counted a(7);
	itest::Counted b(8);
	cxx14::back_insert_iterator<TagBag> out(cxx14::back_inserter(bag));
	*out = cxx14::move(a); /* tag 载体移动赋值 */
	*out = cxx14::move(b);
	EXPECT_EQ(bag.size, 2);
	EXPECT_EQ(bag.data[0].v, 7);
	EXPECT_EQ(bag.data[1].v, 8);
	EXPECT_EQ(itest::Counted::moves(), 2);
	/* 源对象被搬空 */
	EXPECT_EQ(a.v, -1);
	EXPECT_EQ(b.v, -1);
}
