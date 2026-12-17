// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// move 模块单元测试的共享辅助类型与计账装置（不是 *_test.cpp，不单独注册 CTest）。
//
// 只依赖公开聚合头 <cxx14/move/move.hpp>；计数器用内联函数的局部静态对象
// （每个测试程序唯一实例，跨作用于同一 TU 的多个 TEST）。
//
// 契约口径：移动后源对象「有效但内容未指定」——用例只对**可观察承诺**断言
// （可赋值/可析构/资源计数/不双删），不断言 moved-from 的具体值；唯一例外是
// 契约明确登记的 B 边界（如 exchange tag 入口的拷贝赋值回退路径源保持原值）。
#ifndef CXX14_TESTS_UNIT_MOVE_SUPPORT_MOVE_TYPES_HPP
#define CXX14_TESTS_UNIT_MOVE_SUPPORT_MOVE_TYPES_HPP 1

#include <cxx14/move/move.hpp>

namespace move_test_support
{

// 单个类型的计账：每类构造/赋值/析构各计一次，live=存活对象数。
// 用例先 reset() 再跑，结束时断言 live 归零、构造总数 == 析构总数（不双删）。
struct counters
{
	int default_ctor;
	int copy_ctor;
	int tag_ctor;
	int copy_assign;
	int tag_assign;
	int dtor;
	int live;
};

inline counters zero_counters()
{
	counters c = { 0, 0, 0, 0, 0, 0, 0 };
	return c;
}

// ---------------------------------------------------------------------------
// 完整可移动资源：tag 移动构造 + tag 移动赋值 + 拷贝三件套。
// 契约 #4/#20/#22/#23 的「有 tag 移动入口」正例。
// ---------------------------------------------------------------------------
struct movable
{
	int value;

	static counters& count()
	{
		static counters c = zero_counters();
		return c;
	}
	static void reset() { count() = zero_counters(); }

	explicit movable(int v = 0) : value(v)
	{
		++count().default_ctor;
		++count().live;
	}
	movable(const movable& other) : value(other.value)
	{
		++count().copy_ctor;
		++count().live;
	}
	movable(const cxx14::tag<movable>& other) : value(other.get().value)
	{
		++count().tag_ctor;
		other.get().value = 0;   // 搬空源（具体值不是库承诺，测试不读它）
		++count().live;
	}
	movable& operator=(const movable& other)
	{
		++count().copy_assign;
		value = other.value;
		return *this;
	}
	movable& operator=(const cxx14::tag<movable>& other)
	{
		++count().tag_assign;
		value = other.get().value;
		other.get().value = 0;
		return *this;
	}
	~movable()
	{
		--count().live;
		++count().dtor;
	}
};

// ---------------------------------------------------------------------------
// 纯拷贝类型：无 tag 入口。用于「拷贝回退」类契约（#18/#20/#22）与
// steal_dispatch<false> / heap_dispatch<false> 的默认协议。
// ---------------------------------------------------------------------------
struct copy_only
{
	int value;

	static counters& count()
	{
		static counters c = zero_counters();
		return c;
	}
	static void reset() { count() = zero_counters(); }

	explicit copy_only(int v = 0) : value(v)
	{
		++count().default_ctor;
		++count().live;
	}
	copy_only(const copy_only& other) : value(other.value)
	{
		++count().copy_ctor;
		++count().live;
	}
	copy_only& operator=(const copy_only& other)
	{
		++count().copy_assign;
		value = other.value;
		return *this;
	}
	~copy_only()
	{
		--count().live;
		++count().dtor;
	}
};

// ---------------------------------------------------------------------------
// 只有 tag 构造、没有 tag 赋值的合法类型（explicit tag ctor + 拷贝赋值）：
// 覆盖 swap 三档分派的第 ② 档（拷贝赋值回退，FIND-MOVE-001）与 exchange tag
// 入口的新值拷贝赋值回退（FIND-MOVE-002 B 边界）。
// ---------------------------------------------------------------------------
struct tag_ctor_copy_assign
{
	int value;

	static counters& count()
	{
		static counters c = zero_counters();
		return c;
	}
	static void reset() { count() = zero_counters(); }

	explicit tag_ctor_copy_assign(int v = 0) : value(v)
	{
		++count().default_ctor;
		++count().live;
	}
	// explicit：普通左值/临时量不会被隐式转成该类型（契约 #28 的「移动必须显式」
	// 前提，也是 has_tag_assign 为假的判据来源）。
	explicit tag_ctor_copy_assign(const cxx14::tag<tag_ctor_copy_assign>& other)
		: value(other.get().value)
	{
		++count().tag_ctor;
		other.get().value = 0;
		++count().live;
	}
	tag_ctor_copy_assign& operator=(const tag_ctor_copy_assign& other)
	{
		++count().copy_assign;
		value = other.value;
		return *this;
	}
	~tag_ctor_copy_assign()
	{
		--count().live;
		++count().dtor;
	}
};

// ---------------------------------------------------------------------------
// 地址劫持类型：重载一元 operator& 恒返回空指针（BUG-MOVE-001 回归面）。
// 库内必须经 cxx14::addressof 取真实地址，否则 swap 自交换保护会误判。
// ---------------------------------------------------------------------------
struct hijack_address
{
	int value;

	explicit hijack_address(int v = 0) : value(v) { }
	hijack_address(const cxx14::tag<hijack_address>& other)
		: value(other.get().value)
	{
		other.get().value = 0;
	}
	hijack_address& operator=(const cxx14::tag<hijack_address>& other)
	{
		value = other.get().value;
		other.get().value = 0;
		return *this;
	}
	hijack_address* operator&() { return 0; }
	const hijack_address* operator&() const { return 0; }
};

// ---------------------------------------------------------------------------
// 一对「构造总数 == 析构总数」判据：不双删/不泄漏的通用断言。
// ---------------------------------------------------------------------------
inline bool all_constructions_destroyed(const counters& c)
{
	return c.default_ctor + c.copy_ctor + c.tag_ctor == c.dtor;
}

} // namespace move_test_support

#endif
