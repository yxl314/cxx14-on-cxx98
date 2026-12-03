// 双标准 oracle 用例（ALG = cxx14 / std 由包含方定义；纯 C++98 语法）。
#include <cstddef>
#include <iterator>
#include <list>
#include <sstream>
#include <string>
#include <vector>

#include "iterator_diff_cases.hpp"

/* ---- distance / advance / next / prev ---- */
static long itd_distance_ptr(long *aux)
{
	int a[6] = {0, 1, 2, 3, 4, 5};
	*aux = 0;
	return (long)ALG::distance(a, a + 6);
}

static long itd_distance_vector(long *aux)
{
	std::vector<int> v;
	for (int i = 0; i < 9; ++i)
		v.push_back(i);
	*aux = 0;
	return (long)ALG::distance(v.begin(), v.end());
}

static long itd_distance_list(long *aux)
{
	std::list<int> l;
	for (int i = 0; i < 7; ++i)
		l.push_back(i);
	*aux = 0;
	return (long)ALG::distance(l.begin(), l.end());
}

static long itd_advance_vector(long *aux)
{
	std::vector<int> v;
	for (int i = 0; i < 8; ++i)
		v.push_back(i);
	std::vector<int>::iterator it = v.begin();
	ALG::advance(it, 5);
	*aux = (long)(it - v.begin());
	return (long)*it;
}

static long itd_advance_list_negative(long *aux)
{
	std::list<int> l;
	for (int i = 0; i < 8; ++i)
		l.push_back(i);
	std::list<int>::iterator it = l.end();
	ALG::advance(it, -3);
	*aux = 0;
	return (long)*it;
}

static long itd_host_input_advance(long *aux)
{
	/* 宿主 std::istream_iterator（input tag）——BUG-ITERATOR-001 修复面 */
	std::istringstream iss("3 5 7 9 11");
	std::istream_iterator<int> it(iss);
	ALG::advance(it, 2);
	*aux = 0;
	return (long)*it;
}

static long itd_next_prev(long *aux)
{
	int a[5] = {10, 20, 30, 40, 50};
	*aux = (long)*ALG::prev(a + 4);
	return (long)*ALG::next(a, 3);
}

/* ---- reverse_iterator ---- */
static long itd_reverse_values(long *aux)
{
	int a[5] = {1, 2, 3, 4, 5};
	ALG::reverse_iterator<int *> r(a + 5);
	long sum = 0;
	for (int i = 0; i < 5; ++i)
		sum += (long)r[i];
	*aux = 0;
	return sum;
}

static long itd_reverse_base_and_diff(long *aux)
{
	int a[6] = {0};
	ALG::reverse_iterator<int *> first(a + 6);
	ALG::reverse_iterator<int *> second(a + 1);
	*aux = (long)(first - second);
	return (long)((first.base()) - (second.base()));
}

static long itd_make_reverse_iterator(long *aux)
{
	int a[4] = {7, 8, 9, 10};
	ALG::reverse_iterator<int *> r = ALG::make_reverse_iterator(a + 4);
	*aux = (long)(r.base() - a);
	return (long)*r;
}

/* ---- range access ---- */
static long itd_range_begin_end(long *aux)
{
	std::vector<int> v;
	for (int i = 0; i < 5; ++i)
		v.push_back(i);
	int a[7] = {0};
	*aux = (long)(ALG::end(v) - ALG::begin(v)) + (long)(ALG::end(a) - ALG::begin(a));
	// SD-04a：不得解引用 end 迭代器（原写法 `*ALG::end(v)` 是 UB，正常模式静默、
	// _GLIBCXX_DEBUG 下 `std::debug::vector` 直接中止）。用末元素替代，覆盖意图不变。
	return (long)*ALG::begin(v) + (long)*(ALG::end(v) - 1);
}

static long itd_range_const(long *aux)
{
	const std::vector<int> v(3, 42);
	*aux = (long)(ALG::cend(v) - ALG::cbegin(v));
	return (long)*ALG::cbegin(v);
}

static long itd_range_reverse(long *aux)
{
	std::vector<int> v;
	for (int i = 0; i < 4; ++i)
		v.push_back(i * 2);
	int a[3] = {1, 2, 3};
	*aux = (long)(ALG::rend(v) - ALG::rbegin(v)) + (long)(ALG::crbegin(a) == ALG::crbegin(a));
	return (long)*ALG::rbegin(v) + (long)*ALG::crbegin(a);
}

/* ---- insert iterators ---- */
static long itd_back_inserter(long *aux)
{
	std::vector<int> v;
	ALG::back_insert_iterator<std::vector<int> > out(ALG::back_inserter(v));
	int a[4] = {1, 2, 3, 4};
	for (int i = 0; i < 4; ++i)
		{
			*out = a[i] * 10;
			++out;
		}
	*aux = (long)v.size();
	return (long)v[0] + (long)v[3];
}

static long itd_front_inserter(long *aux)
{
	std::list<int> l;
	ALG::front_insert_iterator<std::list<int> > out(ALG::front_inserter(l));
	for (int i = 1; i <= 3; ++i)
		*out = i;
	*aux = (long)l.size();
	return (long)l.front() * 100 + (long)l.back();
}

static long itd_inserter(long *aux)
{
	std::vector<int> v(2, 0);
	v[0] = 1;
	v[1] = 9;
	std::vector<int>::iterator pos = v.begin() + 1;
	ALG::insert_iterator<std::vector<int> > out(ALG::inserter(v, pos));
	*out = 2;
	*out = 3;
	*aux = (long)v.size();
	return (long)v[3];
}

/* ---- stream iterators ---- */
static long itd_istream_iterator(long *aux)
{
	std::istringstream iss("4 5 6 7");
	ALG::istream_iterator<int> it(iss), end;
	long sum = 0;
	long n = 0;
	while (it != end)
		{
			sum += (long)*it;
			++it;
			++n;
		}
	*aux = n;
	return sum;
}

static long itd_ostream_iterator(long *aux)
{
	std::ostringstream oss;
	ALG::ostream_iterator<int> out(oss, ";");
	for (int i = 1; i <= 3; ++i)
		*out++ = i;
	std::string s = oss.str();
	*aux = (long)s.size();
	return (long)s[0] * 1000 + (long)s.size();
}

static long itd_streambuf_iterator(long *aux)
{
	std::istringstream iss("ab cd");
	ALG::istreambuf_iterator<char> it(iss), end;
	long sum = 0;
	long n = 0;
	while (it != end)
		{
			sum += (long)(unsigned char)*it;
			++it;
			++n;
		}
	*aux = n;
	return sum;
}

static long itd_ostreambuf_iterator(long *aux)
{
	std::ostringstream oss;
	ALG::ostreambuf_iterator<char> out(oss);
	*out = 'o';
	*out = 'k';
	std::string s = oss.str();
	*aux = (long)s.size();
	return (long)s[0] * 100 + (long)s[1];
}

/* 用例清单（X(函数名, check)；check=1 语义值确定性） */
#define IT_DIFF_LIST(X)                                                        \
	X(itd_distance_ptr, 1)                                                 \
	X(itd_distance_vector, 1)                                              \
	X(itd_distance_list, 1)                                                \
	X(itd_advance_vector, 1)                                               \
	X(itd_advance_list_negative, 1)                                        \
	X(itd_host_input_advance, 1)                                           \
	X(itd_next_prev, 1)                                                    \
	X(itd_reverse_values, 1)                                               \
	X(itd_reverse_base_and_diff, 1)                                        \
	X(itd_make_reverse_iterator, 1)                                        \
	X(itd_range_begin_end, 1)                                              \
	X(itd_range_const, 1)                                                  \
	X(itd_range_reverse, 1)                                                \
	X(itd_back_inserter, 1)                                                \
	X(itd_front_inserter, 1)                                               \
	X(itd_inserter, 1)                                                     \
	X(itd_istream_iterator, 1)                                             \
	X(itd_ostream_iterator, 1)                                             \
	X(itd_streambuf_iterator, 1)                                           \
	X(itd_ostreambuf_iterator, 1)
