// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// move 模块单元测试：异常安全与异常默认协议
// （契约 #5/#6/#35，BUG-MOVE-003 回归：窃取/析构违约/分配失败）。
//
// 只使用公开接口：<cxx14/move/move.hpp> + 共享辅助类型。
// 违约场景经公开定制点 move_traits<T> 注入（契约规定的复现方式），断言的是
// 「异常传播/回收/不泄漏/不二次析构」这些可观察承诺。

#include <gtest/gtest.h>

#include <cstddef>
#include <new>

#include <cxx14/move/move.hpp>

namespace
{

// steal 违约：steal_from 抛异常（源不被搬空）。
struct steal_violator
{
	int value;

	static int& live()
	{
		static int n = 0;
		return n;
	}
	static int& heap_deletes()
	{
		static int n = 0;
		return n;
	}
	static bool& fail_steal()
	{
		static bool b = false;
		return b;
	}
	static void reset()
	{
		live() = 0;
		heap_deletes() = 0;
		fail_steal() = false;
	}

	explicit steal_violator(int v = 0) : value(v) { ++live(); }
	steal_violator(const steal_violator& other) : value(other.value) { ++live(); }
	~steal_violator() { --live(); }

	/* 类级 operator delete 必须与类级 operator new 配对：只给 delete 会让
	   GCC 14+ 的 -Wmismatched-new-delete 把 new 表达式判为「分配函数不匹配」。 */
	static void* operator new(std::size_t size)
	{
		return ::operator new(size);
	}
	static void operator delete(void* raw)
	{
		++heap_deletes();
		::operator delete(raw);
	}
};

// destroy 违约：第 (throw_after+1) 次 destroy 在销毁对象后抛异常。
struct destroy_violator
{
	int value;

	static int& live()
	{
		static int n = 0;
		return n;
	}
	static int& destroys()
	{
		static int n = 0;
		return n;
	}
	static int& heap_deletes()
	{
		static int n = 0;
		return n;
	}
	static int& throw_after()
	{
		static int n = 0;
		return n;
	}
	static void reset()
	{
		live() = 0;
		destroys() = 0;
		heap_deletes() = 0;
		throw_after() = 0;
	}

	explicit destroy_violator(int v = 0) : value(v) { ++live(); }
	destroy_violator(const cxx14::tag<destroy_violator>& other)
		: value(other.get().value)
	{
		other.get().value = 0;
		++live();
	}
	destroy_violator& operator=(const cxx14::tag<destroy_violator>& other)
	{
		value = other.get().value;
		other.get().value = 0;
		return *this;
	}
	~destroy_violator() { --live(); }

	/* 同 steal_violator：类级 new/delete 成对声明（-Wmismatched-new-delete）。 */
	static void* operator new(std::size_t size)
	{
		return ::operator new(size);
	}
	static void operator delete(void* raw)
	{
		++heap_deletes();
		::operator delete(raw);
	}
};

// 默认协议的窃取构造抛异常（无 tag 入口 -> 拷贝构造抛）。
struct ctor_violator
{
	int value;

	static int& live()
	{
		static int n = 0;
		return n;
	}
	static void reset() { live() = 0; }

	explicit ctor_violator(int v = 0) : value(v) { ++live(); }
	ctor_violator(const ctor_violator&) { throw 11; }
	~ctor_violator() { --live(); }
};

// 默认协议的 move_to_heap 分配失败（类级 operator new 注入）。
struct alloc_violator
{
	int value;

	static int& live()
	{
		static int n = 0;
		return n;
	}
	static bool& fail_alloc()
	{
		static bool b = false;
		return b;
	}
	static void reset()
	{
		live() = 0;
		fail_alloc() = false;
	}

	explicit alloc_violator(int v = 0) : value(v) { ++live(); }
	alloc_violator(const cxx14::tag<alloc_violator>& other)
		: value(other.get().value)
	{
		other.get().value = 0;
		++live();
	}
	alloc_violator(const alloc_violator& other) : value(other.value) { ++live(); }
	alloc_violator& operator=(const cxx14::tag<alloc_violator>& other)
	{
		value = other.get().value;
		other.get().value = 0;
		return *this;
	}
	~alloc_violator() { --live(); }

	static void* operator new(std::size_t size)
	{
		if (fail_alloc())
		{
			throw std::bad_alloc();
		}
		return ::operator new(size);
	}
	static void operator delete(void* raw) { ::operator delete(raw); }
};

} // namespace

namespace cxx14
{

template<>
struct move_traits<steal_violator> : move_traits_base<steal_violator>
{
	static void steal_from(steal_violator* destination, steal_violator& source)
	{
		if (steal_violator::fail_steal())
		{
			throw 21;
		}
		::new (static_cast<void*>(destination)) steal_violator(source);
	}
};

template<>
struct move_traits<destroy_violator> : move_traits_base<destroy_violator>
{
	static void destroy(destroy_violator* object)
	{
		++destroy_violator::destroys();
		object->~destroy_violator();
		if (destroy_violator::destroys() > destroy_violator::throw_after())
		{
			throw 31;
		}
	}
};

} // namespace cxx14

// CONTRACT: move:5 —— rvalue(T*) 窃取抛异常：先回收堆壳再重抛
TEST(MoveExceptionSafety, StealThrowFromPointerConstructorRecyclesHeapShell)
{
	steal_violator::reset();
	steal_violator::fail_steal() = true;
	try
	{
		cxx14::rvalue<steal_violator> carrier(new steal_violator(1));
		(void)carrier;
		ADD_FAILURE() << "rvalue(T*) 应传播 steal 异常";
	}
	catch (int error)
	{
		EXPECT_EQ(21, error);
	}
	EXPECT_EQ(1, steal_violator::heap_deletes());
	EXPECT_EQ(0, steal_violator::live());
}

// CONTRACT: move:5 —— rvalue(T&) / rvalue(const tag<T>&) 窃取抛异常：异常传播、源不被搬空
TEST(MoveExceptionSafety, StealThrowFromLvalueAndTagConstructors)
{
	steal_violator::reset();
	steal_violator source(2);
	steal_violator::fail_steal() = true;

	try
	{
		cxx14::rvalue<steal_violator> carrier(source);
		(void)carrier;
		ADD_FAILURE() << "rvalue(T&) 应传播 steal 异常";
	}
	catch (int error)
	{
		EXPECT_EQ(21, error);
	}
	EXPECT_EQ(1, steal_violator::live());       // 源对象仍在
	EXPECT_EQ(0, steal_violator::heap_deletes());

	try
	{
		cxx14::rvalue<steal_violator> carrier(cxx14::move(source));
		(void)carrier;
		ADD_FAILURE() << "rvalue(const tag<T>&) 应传播 steal 异常";
	}
	catch (int error)
	{
		EXPECT_EQ(21, error);
	}
	EXPECT_EQ(1, steal_violator::live());
}

// CONTRACT: move:5 —— 复制转移时 steal 抛异常：源载体保持 live（不进 inconsistent 态）
TEST(MoveExceptionSafety, StealThrowDuringTransferKeepsSourceLive)
{
	steal_violator::reset();
	{
		steal_violator source(4);
		cxx14::rvalue<steal_violator> origin(source);
		EXPECT_FALSE(origin.empty());

		steal_violator::fail_steal() = true;
		try
		{
			cxx14::rvalue<steal_violator> transferred(origin);
			(void)transferred;
			ADD_FAILURE() << "复制转移应传播 steal 异常";
		}
		catch (int error)
		{
			EXPECT_EQ(21, error);
		}
		EXPECT_FALSE(origin.empty());
		EXPECT_EQ(4, origin.get().value);
		steal_violator::fail_steal() = false;
	}
	EXPECT_EQ(0, steal_violator::live());
}

// CONTRACT: move:5 —— 赋值转移时 steal 抛异常：目标已先清空，异常传播
TEST(MoveExceptionSafety, StealThrowDuringAssignmentLeavesTargetEmpty)
{
	steal_violator::reset();
	{
		steal_violator first(5);
		steal_violator second(6);
		cxx14::rvalue<steal_violator> target(first);
		cxx14::rvalue<steal_violator> source(second);

		steal_violator::fail_steal() = true;
		try
		{
			target = source;
			ADD_FAILURE() << "赋值转移应传播 steal 异常";
		}
		catch (int error)
		{
			EXPECT_EQ(21, error);
		}
		EXPECT_TRUE(target.empty());
		EXPECT_FALSE(source.empty());
		steal_violator::fail_steal() = false;
	}
	EXPECT_EQ(0, steal_violator::live());
}

// CONTRACT: move:6 —— ~rvalue 吞下 destroy 违约且只 destroy 一次（绝不二次销毁）
TEST(MoveExceptionSafety, DestructorSwallowsDestroyViolationAndNeverDoubleDestroys)
{
	destroy_violator::reset();
	destroy_violator::throw_after() = 0;
	{
		destroy_violator source(1);
		{
			cxx14::rvalue<destroy_violator> carrier(source);
			EXPECT_EQ(2, destroy_violator::live());
		}
		EXPECT_EQ(1, destroy_violator::destroys());
		EXPECT_EQ(1, destroy_violator::live());
	}
	EXPECT_EQ(0, destroy_violator::live());
}

// CONTRACT: move:6 —— 复制构造转移吞下源 destroy 违约：目标完成构造、不泄漏已窃取对象
TEST(MoveExceptionSafety, TransferSwallowsSourceDestroyViolationWithoutLeak)
{
	destroy_violator::reset();
	destroy_violator::throw_after() = 0;
	{
		destroy_violator source(2);
		cxx14::rvalue<destroy_violator> origin(source);
		{
			cxx14::rvalue<destroy_violator> transferred(origin);
			EXPECT_EQ(2, transferred.get().value);
			EXPECT_TRUE(origin.empty());
			EXPECT_EQ(1, destroy_violator::destroys());
		}
		EXPECT_EQ(1, destroy_violator::live());
	}
	EXPECT_EQ(0, destroy_violator::live());
}

// CONTRACT: move:6 —— 赋值转移吞下源 destroy 违约：目标正常完成赋值
TEST(MoveExceptionSafety, TransferAssignmentSwallowsSourceDestroyViolation)
{
	destroy_violator::reset();
	destroy_violator::throw_after() = 1;   // 目标 reset 正常，源 reset 违约
	{
		destroy_violator first(3);
		destroy_violator second(4);
		cxx14::rvalue<destroy_violator> target(first);
		cxx14::rvalue<destroy_violator> source(second);

		target = source;
		EXPECT_EQ(4, target.get().value);
		EXPECT_TRUE(source.empty());
		EXPECT_EQ(2, destroy_violator::destroys());
	}
	EXPECT_EQ(0, destroy_violator::live());
}

// CONTRACT: move:6 —— release 回收搬回堆的副本后重抛 destroy 违约
TEST(MoveExceptionSafety, ReleaseRethrowsDestroyViolationAfterRecyclingHeapCopy)
{
	destroy_violator::reset();
	destroy_violator::throw_after() = 0;
	{
		destroy_violator source(5);
		cxx14::rvalue<destroy_violator> carrier(source);

		try
		{
			destroy_violator* heap_object = carrier.release();
			(void)heap_object;
			ADD_FAILURE() << "release 应重抛 destroy 违约";
		}
		catch (int error)
		{
			EXPECT_EQ(31, error);
		}
		EXPECT_TRUE(carrier.empty());
		EXPECT_EQ(1, destroy_violator::heap_deletes());
		EXPECT_EQ(1, destroy_violator::live());
	}
	EXPECT_EQ(0, destroy_violator::live());
}

// CONTRACT: move:35 —— 默认 steal_from 的构造抛异常原样传播
TEST(MoveExceptionSafety, StealConstructionThrowPropagates)
{
	ctor_violator::reset();
	ctor_violator source(1);
	// 默认 steal 的拷贝构造总是抛 int（C4702 边界）：MSVC x86 /W4 会把
	// 「必然抛异常的构造之后」的语句判为不可达代码（/WX 下构建失败）。
	// 改用「catch 命中置位 + try/catch 之后统一断言」形态，断言强度不变。
	bool threw = false;
	try
	{
		cxx14::rvalue<ctor_violator> carrier(source);
		(void)carrier;
	}
	catch (int error)
	{
		threw = true;
		EXPECT_EQ(11, error);
	}
	EXPECT_TRUE(threw) << "默认 steal 的拷贝构造异常应传播";
	EXPECT_EQ(1, ctor_violator::live());
}

// CONTRACT: move:35 —— 默认 move_to_heap 的分配抛异常原样传播
TEST(MoveExceptionSafety, HeapDispatchAllocationThrowPropagates)
{
	alloc_violator::reset();
	alloc_violator source(1);
	alloc_violator::fail_alloc() = true;
	try
	{
		alloc_violator* heap_object =
			cxx14::move_traits<alloc_violator>::move_to_heap(source);
		(void)heap_object;
		ADD_FAILURE() << "move_to_heap 的分配异常应传播";
	}
	catch (std::bad_alloc&)
	{
		EXPECT_EQ(1, alloc_violator::live());
	}
	EXPECT_EQ(1, source.value);
	alloc_violator::fail_alloc() = false;
}

// CONTRACT: move:35 —— release 在分配失败时不动载体、可重试
TEST(MoveExceptionSafety, ReleaseAllocationThrowKeepsCarrierIntact)
{
	alloc_violator::reset();
	{
		alloc_violator source(2);
		cxx14::rvalue<alloc_violator> carrier(source);

		alloc_violator::fail_alloc() = true;
		try
		{
			alloc_violator* heap_object = carrier.release();
			(void)heap_object;
			ADD_FAILURE() << "release 的分配异常应传播";
		}
		catch (std::bad_alloc&)
		{
			EXPECT_FALSE(carrier.empty());
			EXPECT_EQ(2, carrier.get().value);
		}

		alloc_violator::fail_alloc() = false;
		alloc_violator* heap_object = carrier.release();
		EXPECT_TRUE(carrier.empty());
		EXPECT_TRUE(heap_object != 0);
		EXPECT_EQ(2, heap_object->value);
		delete heap_object;
	}
	EXPECT_EQ(0, alloc_violator::live());
}

// CONTRACT: move:35 —— make_rvalue_copy 的分配失败 / 拷贝构造抛异常均传播且不泄漏
TEST(MoveExceptionSafety, MakeRvalueCopyAllocationOrCopyThrow)
{
	alloc_violator::reset();
	alloc_violator allocation_source(3);
	alloc_violator::fail_alloc() = true;
	try
	{
		cxx14::rvalue<alloc_violator> carrier =
			cxx14::make_rvalue_copy(allocation_source);
		(void)carrier;
		ADD_FAILURE() << "make_rvalue_copy 的分配异常应传播";
	}
	catch (std::bad_alloc&)
	{
		EXPECT_EQ(1, alloc_violator::live());
	}
	alloc_violator::fail_alloc() = false;

	ctor_violator::reset();
	ctor_violator copy_source(4);
	try
	{
		cxx14::rvalue<ctor_violator> carrier =
			cxx14::make_rvalue_copy(copy_source);
		(void)carrier;
		ADD_FAILURE() << "make_rvalue_copy 的拷贝构造异常应传播";
	}
	catch (int error)
	{
		EXPECT_EQ(11, error);
	}
	EXPECT_EQ(1, ctor_violator::live());
}
