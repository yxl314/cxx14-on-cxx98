#ifndef CXX14_TESTS_ALGORITHM_UTIL_HPP
#define CXX14_TESTS_ALGORITHM_UTIL_HPP 1

/* ===========================================================================
 * algorithm 模块黑盒测试共享夹具（oracle/ 路径白名单资产）。
 *
 * 约定：
 *   - 纯 C++98 语法（本头被 -std=c++98 的测试 TU include）；
 *   - 只依赖标准库 <cstddef> 与本模式自身的类型，不 include 任何 cxx14 头；
 *   - 不含断言宏（断言写在 *_test.cpp，保证 GLOB/纯度门禁口径）。
 * =========================================================================== */

#include <cstddef>

#include <cxx14/iterator/iterator.hpp> /* 公开聚合头：自研迭代器需用 cxx14 迭代器 tag */

namespace algtest
{

/* ---------------- 谓词 / 比较器 / 生成器 ---------------- */

struct IsEven
{
	bool operator()(int __v) const { return __v % 2 == 0; }
};

struct IsOdd
{
	bool operator()(int __v) const { return __v % 2 != 0; }
};

struct Greater
{
	bool operator()(int __a, int __b) const { return __a > __b; }
};

struct Less
{
	bool operator()(int __a, int __b) const { return __a < __b; }
};

/* 按 |值| 比较（用于验证谓词重载真的被使用，而不是 operator<） */
struct AbsLess
{
	bool operator()(int __a, int __b) const
	{
		int __x = __a < 0 ? -__a : __a;
		int __y = __b < 0 ? -__b : __b;
		return __x < __y;
	}
};

/* 带计数器的谓词（指针共享 -> 算法按值拷贝谓词也不影响计数） */
/* 等价谓词：|a| == |b|（用于谓词重载版本） */
struct SameAbs
{
	bool operator()(int __a, int __b) const
	{
		int __x = __a < 0 ? -__a : __a;
		int __y = __b < 0 ? -__b : __b;
		return __x == __y;
	}
};

struct CountingPred
{
	int *calls;
	bool (*fn)(int);
	CountingPred(int *__calls, bool (*__fn)(int)) : calls(__calls), fn(__fn) {}
	bool operator()(int __v) const
	{
		++(*calls);
		return fn(__v);
	}
};

/* 带计数器的二元比较器（降序，同时记比较次数） */
struct CountingGreater
{
	int *calls;
	explicit CountingGreater(int *__calls) : calls(__calls) {}
	bool operator()(int __a, int __b) const
	{
		++(*calls);
		return __a > __b;
	}
};

/* 带计数器的二元谓词（f(a,b) = a+b 的奇偶性等） */
struct CountingBinaryPred
{
	int *calls;
	bool operator()(int __a, int __b) const
	{
		++(*calls);
		return __a == __b;
	}
};

/* 确定性生成器：0,1,2,...（每次调用 +1） */
struct SequenceGen
{
	int *state;
	explicit SequenceGen(int *__state) : state(__state) {}
	int operator()() { return ++(*state); }
};

struct ConstGen
{
	int value;
	explicit ConstGen(int __v) : value(__v) {}
	int operator()() const { return value; }
};

/* ---------------- 区间比较工具 ----------------+-------------------------- */

template <typename _Iter, typename _Tp>
bool range_equals(_Iter __first, _Iter __last, const _Tp *__expected,
                  std::size_t __n)
{
	std::size_t __i = 0;
	for (; __first != __last && __i < __n; ++__first, ++__i)
		if (!(*__first == __expected[__i]))
			return false;
	return __first == __last && __i == __n;
}

/* 区间 [first, last) 与 expected 的前缀是否一致，返回实测长度 */
template <typename _Iter, typename _Tp>
bool range_begins_with(_Iter __first, _Iter __last, const _Tp *__expected,
                       std::size_t __n)
{
	std::size_t __i = 0;
	for (; __first != __last && __i < __n; ++__first, ++__i)
		if (!(*__first == __expected[__i]))
			return false;
	return __i == __n;
}

template <typename _Iter>
std::size_t distance_of(_Iter __first, _Iter __last)
{
	std::size_t __n = 0;
	while (__first != __last)
	{
		++__first;
		++__n;
	}
	return __n;
}

template <typename _Iter>
bool all_true(_Iter __first, _Iter __last, bool *__flags, std::size_t __n)
{
	std::size_t __i = 0;
	for (; __first != __last && __i < __n; ++__first, ++__i)
		if (*__first != __flags[__i])
			return false;
	return __first == __last && __i == __n;
}

/* ---------------- 可控迭代器（按 tag 驱动分派路径） ----------------
 *
 * cxx14 算法内部的 tag 分派（__find_if/__reverse/__rotate/__find_end 等）按
 * iterator_traits<It>::iterator_category 的类型选择实现；用同一个底层 int*
 * 换四种 tag 即可覆盖 input/forward/bidirectional/random_access 四条路径。
 * 迭代器只在被调用的类别上使用对应操作（算法保证），因此一套运算集即可。 */
template <typename _Tag>
class tagged_iterator
{
public:
	typedef _Tag iterator_category;
	typedef int value_type;
	typedef std::ptrdiff_t difference_type;
	typedef int *pointer;
	typedef int &reference;

	int *ptr;

	tagged_iterator() : ptr(0) {}
	explicit tagged_iterator(int *__p) : ptr(__p) {}

	reference operator*() const { return *ptr; }
	pointer operator->() const { return ptr; }

	tagged_iterator &operator++()
	{
		++ptr;
		return *this;
	}
	tagged_iterator operator++(int)
	{
		tagged_iterator __tmp(*this);
		++ptr;
		return __tmp;
	}
	tagged_iterator &operator--()
	{
		--ptr;
		return *this;
	}
	tagged_iterator operator--(int)
	{
		tagged_iterator __tmp(*this);
		--ptr;
		return __tmp;
	}
	tagged_iterator &operator+=(difference_type __n)
	{
		ptr += __n;
		return *this;
	}
	tagged_iterator &operator-=(difference_type __n)
	{
		ptr -= __n;
		return *this;
	}
	tagged_iterator operator+(difference_type __n) const
	{
		return tagged_iterator(ptr + __n);
	}
	tagged_iterator operator-(difference_type __n) const
	{
		return tagged_iterator(ptr - __n);
	}
	difference_type operator-(const tagged_iterator &__o) const
	{
		return ptr - __o.ptr;
	}
	reference operator[](difference_type __n) const { return ptr[__n]; }
};

typedef tagged_iterator<cxx14::input_iterator_tag> input_iterator;
typedef tagged_iterator<cxx14::forward_iterator_tag> forward_iterator;
typedef tagged_iterator<cxx14::bidirectional_iterator_tag> bidirectional_iterator;
typedef tagged_iterator<cxx14::random_access_iterator_tag> random_access_iterator;

template <typename _Tag>
inline bool operator==(const tagged_iterator<_Tag> &__a,
                       const tagged_iterator<_Tag> &__b)
{
	return __a.ptr == __b.ptr;
}

template <typename _Tag>
inline bool operator!=(const tagged_iterator<_Tag> &__a,
                       const tagged_iterator<_Tag> &__b)
{
	return __a.ptr != __b.ptr;
}

template <typename _Tag>
inline bool operator<(const tagged_iterator<_Tag> &__a,
                      const tagged_iterator<_Tag> &__b)
{
	return __a.ptr < __b.ptr;
}

template <typename _Tag>
inline tagged_iterator<_Tag> operator+(
    std::ptrdiff_t __n, const tagged_iterator<_Tag> &__it)
{
	return tagged_iterator<_Tag>(__it.ptr + __n);
}

/* 有符号无溢出校验和（避免 UBSan 对 int 溢出报错） */
template <typename _Iter>
unsigned long checksum(_Iter __first, _Iter __last)
{
	unsigned long __s = 0;
	for (; __first != __last; ++__first)
		__s = __s * 131u + (unsigned long)(*__first) + 1u;
	return __s;
}

} // namespace algtest

#endif /* CXX14_TESTS_ALGORITHM_UTIL_HPP */
