// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TESTS_UNIT_SMART_PTR_SUPPORT_SMART_PTR_TYPES_HPP
#define CXX14_TESTS_UNIT_SMART_PTR_SUPPORT_SMART_PTR_TYPES_HPP 1

#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/memory/memory.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/utility/utility.hpp>

#include <cstddef>
#include <new>

namespace smart_ptr_test_support
{

struct counters
{
	int ctor;
	int copy_ctor;
	int move_ctor;
	int copy_assign;
	int dtor;
	int live;
};

inline counters zero_counters()
{
	counters c = { 0, 0, 0, 0, 0, 0 };
	return c;
}

struct tracked
{
	int value;

	static counters& count()
	{
		static counters c = zero_counters();
		return c;
	}
	static void reset() { count() = zero_counters(); }

	explicit tracked(int v = 0) : value(v)
	{
		++count().ctor;
		++count().live;
	}
	tracked(const tracked& other) : value(other.value)
	{
		++count().copy_ctor;
		++count().live;
	}
	~tracked()
	{
		++count().dtor;
		--count().live;
	}

private:
	tracked& operator=(const tracked&);
};

struct array_element
{
	int value;

	static counters& count()
	{
		static counters c = zero_counters();
		return c;
	}
	static void reset() { count() = zero_counters(); }

	explicit array_element(int v = 0) : value(v)
	{
		++count().ctor;
		++count().live;
	}
	array_element(const array_element& other) : value(other.value)
	{
		++count().copy_ctor;
		++count().live;
	}
	~array_element()
	{
		++count().dtor;
		--count().live;
	}
	array_element& operator=(const array_element& other)
	{
		++count().copy_assign;
		value = other.value;
		return *this;
	}
};

struct del_stats
{
	int calls;
	int null_calls;
	int nonnull_calls;

	del_stats() : calls(0), null_calls(0), nonnull_calls(0) { }
	void reset() { calls = null_calls = nonnull_calls = 0; }
};

struct int_deleter
{
	del_stats* stats;

	explicit int_deleter(del_stats* s = 0) : stats(s) { }
	void operator()(int* p) const
	{
		if (stats)
		{
			++stats->calls;
			if (p)
				++stats->nonnull_calls;
			else
				++stats->null_calls;
		}
		delete p;
	}
};

template <typename T>
struct object_deleter
{
	del_stats* stats;

	explicit object_deleter(del_stats* s = 0) : stats(s) { }
	void operator()(T* p) const
	{
		if (stats)
		{
			++stats->calls;
			if (p)
				++stats->nonnull_calls;
			else
				++stats->null_calls;
		}
		delete p;
	}
};

template <typename T>
struct array_deleter
{
	del_stats* stats;

	explicit array_deleter(del_stats* s = 0) : stats(s) { }
	void operator()(T* p) const
	{
		if (stats)
		{
			++stats->calls;
			if (p)
				++stats->nonnull_calls;
			else
				++stats->null_calls;
		}
		delete[] p;
	}
};

struct throwing_int_deleter
{
	int* calls;

	explicit throwing_int_deleter(int* c = 0) : calls(c) { }
	void operator()(int* p) const
	{
		if (calls)
			++*calls;
		delete p;
		throw 42;
	}
};

struct throwing_copy_deleter
{
	static int& copies()
	{
		static int n = 0;
		return n;
	}
	static bool& armed()
	{
		static bool flag = false;
		return flag;
	}
	static void reset()
	{
		copies() = 0;
		armed() = false;
	}

	int* calls;

	explicit throwing_copy_deleter(int* c = 0) : calls(c) { }
	throwing_copy_deleter(const throwing_copy_deleter& other) : calls(other.calls)
	{
		++copies();
		if (armed())
			throw 7;
	}
	void operator()(int* p) const
	{
		if (calls)
			++*calls;
		delete p;
	}

private:
	throwing_copy_deleter& operator=(const throwing_copy_deleter&);
};

struct throwing_assign_deleter
{
	static int& copies()
	{
		static int n = 0;
		return n;
	}
	static bool& armed()
	{
		static bool flag = false;
		return flag;
	}
	static void reset()
	{
		copies() = 0;
		armed() = false;
	}

	int* calls;

	explicit throwing_assign_deleter(int* c = 0) : calls(c) { }
	throwing_assign_deleter(const throwing_assign_deleter& other) : calls(other.calls)
	{
		++copies();
		if (armed())
			throw 8;
	}
	throwing_assign_deleter& operator=(const throwing_assign_deleter& other)
	{
		++copies();
		calls = other.calls;
		if (armed())
			throw 9;
		return *this;
	}
	void operator()(int* p) const
	{
		if (calls)
			++*calls;
		delete p;
	}
};

inline void free_int_deleter(int* p) { delete p; }
typedef void (*int_deleter_fn)(int*);

struct alloc_stats
{
	long allocate_calls;
	long deallocate_calls;
	long construct_calls;
	long destroy_calls;

	alloc_stats() : allocate_calls(0), deallocate_calls(0),
	                construct_calls(0), destroy_calls(0) { }
	void reset()
	{
		allocate_calls = deallocate_calls = 0;
		construct_calls = destroy_calls = 0;
	}
};

template <typename T>
struct tracking_allocator
{
	typedef T value_type;
	typedef T* pointer;
	typedef const T* const_pointer;
	typedef T& reference;
	typedef const T& const_reference;
	typedef std::size_t size_type;
	typedef std::ptrdiff_t difference_type;

	template <typename U>
	struct rebind { typedef tracking_allocator<U> type; };

	alloc_stats* stats;

	explicit tracking_allocator(alloc_stats* s = 0) : stats(s) { }
	template <typename U>
	tracking_allocator(const tracking_allocator<U>& other) : stats(other.stats) { }

	T* allocate(size_type n, const void* = 0)
	{
		if (stats)
			++stats->allocate_calls;
		return static_cast<T*>(::operator new(n * sizeof(T)));
	}
	void deallocate(T* p, size_type)
	{
		if (stats)
			++stats->deallocate_calls;
		::operator delete(p);
	}
	void construct(pointer p, const T& v)
	{
		if (stats)
			++stats->construct_calls;
		new (static_cast<void*>(p)) T(v);
	}
	void destroy(pointer p)
	{
		if (stats)
			++stats->destroy_calls;
		p->~T();
	}

	template <typename U>
	bool operator==(const tracking_allocator<U>& other) const
	{ return stats == other.stats; }
	template <typename U>
	bool operator!=(const tracking_allocator<U>& other) const
	{ return stats != other.stats; }
};

template <typename T>
struct failing_allocator
{
	typedef T value_type;
	typedef T* pointer;
	typedef const T* const_pointer;
	typedef T& reference;
	typedef const T& const_reference;
	typedef std::size_t size_type;
	typedef std::ptrdiff_t difference_type;

	template <typename U>
	struct rebind { typedef failing_allocator<U> type; };

	failing_allocator() { }
	template <typename U>
	failing_allocator(const failing_allocator<U>&) { }

	T* allocate(size_type, const void* = 0) { throw 99; }
	void deallocate(T*, size_type) { }
	void construct(pointer, const T&) { }
	void destroy(pointer) { }
};

struct many_args
{
	int sum;
	int arity;

	many_args() : sum(0), arity(0) { }
	explicit many_args(int a) : sum(a), arity(1) { }
	many_args(int a, int b) : sum(a + b), arity(2) { }
	many_args(int a, int b, int c) : sum(a + b + c), arity(3) { }
	many_args(int a, int b, int c, int d) : sum(a + b + c + d), arity(4) { }
	many_args(int a, int b, int c, int d, int e)
	    : sum(a + b + c + d + e), arity(5) { }
	many_args(int a, int b, int c, int d, int e, int f)
	    : sum(a + b + c + d + e + f), arity(6) { }
	many_args(int a, int b, int c, int d, int e, int f, int g)
	    : sum(a + b + c + d + e + f + g), arity(7) { }
	many_args(int a, int b, int c, int d, int e, int f, int g, int h)
	    : sum(a + b + c + d + e + f + g + h), arity(8) { }
};

struct value_initialized
{
	int value;
};

struct one_arg
{
	int value;
	one_arg(int v) : value(v) { }
};

struct mutable_ref_ctor
{
	int* referred;
	explicit mutable_ref_ctor(int& r) : referred(&r) { }
};

struct const_ref_ctor
{
	const int* referred;
	explicit const_ref_ctor(const int& r) : referred(&r) { }
};

struct throwing_ctor
{
	static int& attempts()
	{
		static int n = 0;
		return n;
	}
	static int& allocations()
	{
		static int n = 0;
		return n;
	}
	static int& frees()
	{
		static int n = 0;
		return n;
	}
	static void reset()
	{
		attempts() = 0;
		allocations() = 0;
		frees() = 0;
	}

	static void* operator new(std::size_t n)
	{
		++allocations();
		return ::operator new(n);
	}
	static void operator delete(void* p)
	{
		++frees();
		::operator delete(p);
	}

	explicit throwing_ctor(int)
	{
		++attempts();
		throw 11;
	}
	throwing_ctor(int, int)
	{
		++attempts();
		throw 12;
	}
	throwing_ctor(int, int, int)
	{
		++attempts();
		throw 13;
	}
	throwing_ctor(int, int, int, int)
	{
		++attempts();
		throw 14;
	}
	throwing_ctor(int, int, int, int, int)
	{
		++attempts();
		throw 15;
	}
	throwing_ctor(int, int, int, int, int, int)
	{
		++attempts();
		throw 16;
	}
	throwing_ctor(int, int, int, int, int, int, int)
	{
		++attempts();
		throw 17;
	}
	throwing_ctor(int, int, int, int, int, int, int, int)
	{
		++attempts();
		throw 18;
	}
};

struct throwing_default
{
	static int& attempts()
	{
		static int n = 0;
		return n;
	}
	static void reset() { attempts() = 0; }

	throwing_default()
	{
		++attempts();
		throw 31;
	}
	explicit throwing_default(int)
	{
		++attempts();
		throw 32;
	}
	throwing_default(int, int)
	{
		++attempts();
		throw 33;
	}
	throwing_default(int, int, int)
	{
		++attempts();
		throw 34;
	}
	throwing_default(int, int, int, int)
	{
		++attempts();
		throw 35;
	}
};

struct throwing_tracked
{
	static int& attempts()
	{
		static int n = 0;
		return n;
	}
	static void reset() { attempts() = 0; }

	int value;
	explicit throwing_tracked(int)
	{
		++attempts();
		throw 21;
	}
};

struct base
{
	int base_value;
	base() : base_value(1) { }
	explicit base(int v) : base_value(v) { }
	virtual ~base() { }
	virtual int kind() const { return 1; }
};

struct derived : base
{
	int derived_value;
	derived() : derived_value(2) { }
	explicit derived(int v) : base(v), derived_value(v + 1) { }
	virtual ~derived() { }
	virtual int kind() const { return 2; }
};

struct other_base
{
	int other_value;
	other_base() : other_value(3) { }
	virtual ~other_base() { }
	virtual int kind() const { return 3; }
};

struct sibling_derived : base
{
	sibling_derived() { }
	virtual ~sibling_derived() { }
	virtual int kind() const { return 6; }
};

struct left_base
{
	int left_value;
	left_base() : left_value(4) { }
	virtual ~left_base() { }
	virtual int kind() const { return 4; }
};

struct right_base
{
	int right_value;
	right_base() : right_value(5) { }
	virtual ~right_base() { }
	virtual int kind() const { return 5; }
};

struct both_bases : left_base, right_base
{
	int both_value;
	both_bases() : both_value(6) { }
	virtual ~both_bases() { }
};

struct esft_owner : cxx14::enable_shared_from_this<esft_owner>
{
	int value;

	esft_owner() : value(0) { }
	explicit esft_owner(int v) : value(v) { }
};

inline bool tracked_balanced()
{
	return tracked::count().ctor == tracked::count().dtor
	       && tracked::count().live == 0;
}

inline bool array_balanced()
{
	return array_element::count().ctor == array_element::count().dtor
	       && array_element::count().live == 0;
}

}

#endif
