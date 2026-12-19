// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// smart_ptr 模块单元测试的共享辅助类型与计账装置（不是 *_test.cpp，不单独注册 CTest）。
//
// 只依赖公开聚合头 <cxx14/smart_ptr/smart_ptr.hpp> 与其转发的公开模块聚合头
// （move/type_traits/memory/utility）。所有计数器用内联函数里的函数局部静态对象，
// 每个测试程序唯一实例；用例先 reset 再断言「构造==析构、live==0」，不双删。
//
// 契约口径（docs/test-contract/smart_ptr.md）：断言对象只取公开可观察量——
// 计数（构造/析构/删除器调用/分配器钩子）、use_count、get 返回指针、异常类型。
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

// ---------------------------------------------------------------------------
// 生命周期计数：ctor/copy-ctor/dtor/live
// ---------------------------------------------------------------------------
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

// 资源对象：记录构造/拷贝/析构次数，析构时递减 live。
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

// 数组元素：记录 live / 构造 / 析构，用于验证 delete[] 逐元素析构。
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

// ---------------------------------------------------------------------------
// 删除器：记录调用次数与是否收到空指针；泛型版本适配 shared_ptr<void>/数组。
// ---------------------------------------------------------------------------
struct del_stats
{
	int calls;
	int null_calls;
	int nonnull_calls;

	del_stats() : calls(0), null_calls(0), nonnull_calls(0) { }
	void reset() { calls = null_calls = nonnull_calls = 0; }
};

// 单对象删除器：delete。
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

// 单对象删除器：delete（任意 T，用于 shared_ptr<tracked> 等）。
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

// 数组删除器：delete[]（记录元素析构由 array_element 自己计）。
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

// 抛异常的删除器：先释放资源再抛出（用于 reset/析构路径的异常传播断言）。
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

// 拷贝即抛的删除器：移动构造/赋值时复制删除器会抛（用于「源不被改动」）。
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

// 拷贝/赋值即抛的删除器：移动赋值时复制删除器（operator=）会抛
//（用于「移动赋值无条件 throw()」死亡测试；ctor-initializer 的 throw() 在 MSVC
// 上不强制，故移动路径以赋值覆盖）。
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

// 函数指针删除器（U18 的「函数指针删除器」形态）。
inline void free_int_deleter(int* p) { delete p; }
typedef void (*int_deleter_fn)(int*);

// ---------------------------------------------------------------------------
// 分配器：跨 rebind 共享统计（allocate/deallocate/construct/destroy 各计次）。
// ---------------------------------------------------------------------------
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

// 分配必抛的分配器（验证 make_shared/allocate_shared 分配失败回滚）。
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

// ---------------------------------------------------------------------------
// 构造实参类型：0~8 元工厂、ref/cref 解包、构造抛出。
// ---------------------------------------------------------------------------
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

// 无用户提供构造函数：0 元工厂必须值初始化（成员清零）。
struct value_initialized
{
	int value;
};

// 单实参隐式转换构造类型：让 allocator_traits 的 construct 钩子被调用。
struct one_arg
{
	int value;
	one_arg(int v) : value(v) { }
};

// 必须绑定非 const 左值引用 / const 左值引用的构造函数（ref/cref 解包）。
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

// 构造必抛类型（验证工厂的分配/构造回滚）。
// 类专属 operator new/delete 记录裸分配与回滚释放次数：构造函数抛出时 new 表达式
// 必须自动调用 operator delete（分配回滚的可观察证据）。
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

// 构造必抛的 0~4 元类型：驱动工厂（make_shared/allocate_shared 及其内部形态）的
// 异常展开穿过各元数档，验证分配回滚/清理边可达。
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

// 构造抛出的 tracked 变体：构造中抛，live 不增加。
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

// ---------------------------------------------------------------------------
// 多态 / 多继承类型（转换移动、cast、MI 比较与严格弱序）。
// ---------------------------------------------------------------------------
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

// base 的另一个派生类型：用于 dynamic_pointer_cast 失败路径。
struct sibling_derived : base
{
	sibling_derived() { }
	virtual ~sibling_derived() { }
	virtual int kind() const { return 6; }
};

// 多继承：both 同时是 left_base 与 right_base 子对象。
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

// 派生自 enable_shared_from_this 的类型（S19）。
struct esft_owner : cxx14::enable_shared_from_this<esft_owner>
{
	int value;

	esft_owner() : value(0) { }
	explicit esft_owner(int v) : value(v) { }
};

// 非多态类型上做 dynamic_pointer_cast 无意义：only 多态类型参与 RTTI cast。

// ---------------------------------------------------------------------------
// 断言辅助：读计数、比较计数
// ---------------------------------------------------------------------------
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

} // namespace smart_ptr_test_support

#endif // CXX14_TESTS_UNIT_SMART_PTR_SUPPORT_SMART_PTR_TYPES_HPP
