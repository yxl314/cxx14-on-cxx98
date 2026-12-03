/* ===========================================================================
 * 宿主 std 迭代器互操作（本模块 P1 逃逸点 BUG-ITERATOR-001 的契约面）：
 *
 * 正向（host std → cxx14 设施，承诺且已修复）：
 *   cxx14::distance/advance/next/prev 接受宿主 std 容器迭代器与流迭代器
 *   （std::input/forward/bidirectional/random_access tag 归一）；
 *   cxx14::iterator_traits<host> 转发宿主五件套；
 *   cxx14 适配器（reverse_iterator/move_iterator/插入迭代器）可包裹宿主迭代器。
 *
 * 反向（cxx14 迭代器 → 宿主 std 设施）：
 *   属文档化 B 类边界：cxx14 迭代器的 iterator_category 是 cxx14 tag，宿主
 *   std 算法（std::distance/std::advance/std::copy 内部）按自己的 tag 重载分派
 *   会拒绝；C++98 无法让同一 typedef 同时是两套 tag。契约只承诺
 *   五件套类型层面互操作（B 类边界：宿主 std::iterator_traits 对 cxx14 适配器
 *   的反向转发不可移植——libstdc++ 宽松暴露、libc++ 不暴露，规范见
 *   docs/test-contract/iterator.md §6；互操作以 cxx14::iterator_traits 断言）。
 * =========================================================================== */

#include <cxx14/iterator/iterator.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <deque>
#include <iterator>
#include <list>
#include <sstream>
#include <string>
#include <vector>

#include "iterator_util.hpp"

using itest::same_type;

TEST(IteratorInterop, HostContainersIntoCxx14Facilities)
{
	std::vector<int> v;
	for (int i = 0; i < 8; ++i)
		v.push_back(i);
	EXPECT_EQ(cxx14::distance(v.begin(), v.end()), 8);
	std::vector<int>::iterator vi = v.begin();
	cxx14::advance(vi, 3);
	EXPECT_EQ(*vi, 3);
	EXPECT_EQ(*cxx14::next(vi, 2), 5);
	EXPECT_EQ(*cxx14::prev(vi), 2);

	std::list<int> l;
	for (int i = 0; i < 5; ++i)
		l.push_back(i * 10);
	EXPECT_EQ(cxx14::distance(l.begin(), l.end()), 5);
	std::list<int>::iterator li = l.begin();
	cxx14::advance(li, 4);
	EXPECT_EQ(*li, 40);
	cxx14::advance(li, -2);
	EXPECT_EQ(*li, 20);

	std::deque<int> d;
	for (int i = 0; i < 6; ++i)
		d.push_back(i);
	EXPECT_EQ(cxx14::distance(d.begin(), d.end()), 6);
	EXPECT_EQ(*cxx14::next(d.begin(), 5), 5);
}

TEST(IteratorInterop, HostStreamIteratorsIntoCxx14Advance)
{
	/* BUG-ITERATOR-001 精确复现形态：std::istream_iterator 上 cxx14::advance/next */
	std::istringstream iss("1 2 3 4 5");
	std::istream_iterator<int> it(iss), end;
	cxx14::advance(it, 2);
	EXPECT_EQ(*it, 3);
	std::istringstream iss2("5 6 7");
	std::istream_iterator<int> it2(iss2);
	EXPECT_EQ(*cxx14::next(it2), 6);

	std::istringstream iss3("ab");
	std::istreambuf_iterator<char> sb(iss3), sbe;
	cxx14::advance(sb, 1);
	EXPECT_EQ(*sb, 'b');
	(void)sbe;
}

TEST(IteratorInterop, CustomHostTagIteratorNormalization)
{
	/* 自定义 std::forward_iterator_tag 迭代器（等价 std::forward_list::iterator 形态）：
	 * std::forward_iterator_tag 派生自 std::input_iterator_tag，经 derived-to-base
	 * 归一到修复的 ::std::input_iterator_tag 互操作重载。 */
	int a[6] = {0, 1, 2, 3, 4, 5};
	itest::HostStdForwardIter first(a), last(a + 6);
	EXPECT_EQ(cxx14::distance(first, last), 6);
	cxx14::advance(first, 4);
	EXPECT_EQ(*first, 4);
	EXPECT_EQ(*cxx14::next(itest::HostStdForwardIter(a), 3), 3);
}

TEST(IteratorInterop, AdaptersOverHostIterators)
{
	std::vector<int> v;
	for (int i = 0; i < 5; ++i)
		v.push_back(i * 10);

	cxx14::reverse_iterator<std::vector<int>::iterator> first(v.end());
	cxx14::reverse_iterator<std::vector<int>::iterator> last(v.begin());
	EXPECT_EQ(*first, 40);
	EXPECT_EQ(cxx14::distance(first, last), 5);
	EXPECT_EQ(*cxx14::next(first, 4), 0);

	cxx14::move_iterator<std::vector<int>::iterator> m(v.begin());
	EXPECT_EQ(*m, 0); /* 非类 int：值 */
	EXPECT_EQ(*cxx14::next(m, 2), 20);

	/* cxx14 插入迭代器包裹宿主容器 */
	std::vector<int> out;
	cxx14::back_insert_iterator<std::vector<int> > bi(out);
	for (int i = 0; i < 3; ++i)
		*bi++ = i;
	ASSERT_EQ(out.size(), 3u);
	EXPECT_EQ(out[2], 2);
}

/* B 类边界：宿主 std::iterator_traits 对 cxx14 适配器的反向转发不可移植
 * （libstdc++ 宽松暴露 / libc++ C++14 不暴露），按 docs/test-contract/iterator.md
 * §6 不作为契约；这里用 cxx14::iterator_traits（被测侧自有设施）锁定同一组
 * 适配器的五件套，保证互操作在可移植契约内可断言。 */
TEST(IteratorInterop, Cxx14TraitsCanReadCxx14Adapters)
{
	int a[3] = {1, 2, 3};
	typedef cxx14::iterator_traits<cxx14::reverse_iterator<int *> > RT;
	EXPECT_TRUE((same_type<RT::value_type, int>::value));
	EXPECT_TRUE((same_type<RT::difference_type, std::ptrdiff_t>::value));
	typedef cxx14::iterator_traits<cxx14::move_iterator<int *> > MT;
	EXPECT_TRUE((same_type<MT::value_type, int>::value));
	typedef cxx14::iterator_traits<cxx14::istream_iterator<int> > ST;
	EXPECT_TRUE((same_type<ST::value_type, int>::value));
	(void)a;
}
