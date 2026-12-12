// move 模块单元测试：rvalue<T> 持有式载体（契约 #4/#7/#33/#34）。
//
// 只使用公开接口：<cxx14/move/move.hpp>、<cxx14/type_traits/type_traits.hpp>
// （对齐口径走公开 alignment_of）+ 共享辅助类型。
// 「载体就地存储 = 0 次额外堆分配」的记账口径：全局 operator new/delete 替换
// 全部在 rvalue_test_allocation.cpp（helper TU），本 TU 只经
// rvalue_test_new_calls() 读取计数；计数区间内不调用任何 gtest 宏。

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdlib>
#include <new>

#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/move/support_move_types.hpp"

// 全局堆分配替换在 helper TU（rvalue_test_allocation.cpp），本 TU 只读计数。
unsigned long rvalue_test_new_calls();

namespace
{
	// long double 成员给出本实现最严格的自然对齐，用于验证载体内部存储地址。
	struct wide_storage
	{
		long double value;
	};
}

namespace
{

using move_test_support::all_constructions_destroyed;
using move_test_support::copy_only;
using move_test_support::movable;

} // namespace

// CONTRACT: move:4 —— rvalue(T&) 构造即窃取（源进入未指定态，载体持有对象）
TEST(MoveRvalue, LvalueConstructorSteals)
{
	movable::reset();
	{
		movable source(9);
		cxx14::rvalue<movable> carrier(source);
		EXPECT_FALSE(carrier.empty());
		EXPECT_EQ(9, carrier.get().value);
		EXPECT_EQ(1, movable::count().tag_ctor);
		EXPECT_EQ(0, movable::count().copy_ctor);
		EXPECT_EQ(2, movable::count().live);
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

// CONTRACT: move:4 —— rvalue(const tag<T>&) 非 explicit：载体可 copy-init 保存移动意图
TEST(MoveRvalue, TagConstructorTransfers)
{
	movable::reset();
	{
		movable source(4);
		cxx14::rvalue<movable> carrier = cxx14::move(source);
		EXPECT_FALSE(carrier.empty());
		EXPECT_EQ(4, carrier.get().value);
		EXPECT_EQ(1, movable::count().tag_ctor);
	}
	EXPECT_EQ(0, movable::count().live);
}

// CONTRACT: move:4 —— 复制即转移：复制构造把源载体搬空，所有权唯一
TEST(MoveRvalue, CopyConstructorTransfersOwnership)
{
	movable::reset();
	{
		movable source(4);
		cxx14::rvalue<movable> first(source);
		cxx14::rvalue<movable> second(first);
		EXPECT_TRUE(first.empty());
		EXPECT_FALSE(second.empty());
		EXPECT_EQ(4, second.get().value);
		EXPECT_EQ(2, movable::count().live);   // 源 + 转移后的对象
	}
	EXPECT_EQ(0, movable::count().live);

	// 空载体（空指针构造）的复制构造也是空载体
	cxx14::rvalue<movable> empty_carrier(static_cast<movable*>(0));
	cxx14::rvalue<movable> copy_of_empty(empty_carrier);
	EXPECT_TRUE(empty_carrier.empty());
	EXPECT_TRUE(copy_of_empty.empty());
}

// CONTRACT: move:4 —— 复制赋值同样是转移；自赋值无操作；空源只清空目标
TEST(MoveRvalue, CopyAssignmentTransfersAndSelfAssignmentIsNoop)
{
	movable::reset();
	{
		movable first(1);
		movable second(2);
		cxx14::rvalue<movable> first_carrier(first);
		cxx14::rvalue<movable> second_carrier(second);

		first_carrier = second_carrier;
		EXPECT_FALSE(first_carrier.empty());
		EXPECT_TRUE(second_carrier.empty());
		EXPECT_EQ(2, first_carrier.get().value);

		cxx14::rvalue<movable> &self = first_carrier;
		first_carrier = self;             // 自赋值无操作
		EXPECT_FALSE(first_carrier.empty());
		EXPECT_EQ(2, first_carrier.get().value);

		cxx14::rvalue<movable> empty_carrier(static_cast<movable*>(0));
		first_carrier = empty_carrier;    // 空源：目标被清空
		EXPECT_TRUE(first_carrier.empty());
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

// CONTRACT: move:4
// CONTRACT: move:7
// CONTRACT: move:34 —— rvalue(T*) 接管堆对象并释放堆壳；空指针=空载体；析构回收
TEST(MoveRvalue, HeapPointerConstructorStealsAndRecyclesShell)
{
	movable::reset();
	{
		cxx14::rvalue<movable> carrier(new movable(8));
		EXPECT_FALSE(carrier.empty());
		EXPECT_EQ(8, carrier.get().value);
		EXPECT_EQ(1, movable::count().live);
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));

	cxx14::rvalue<movable> null_carrier(static_cast<movable*>(0));
	EXPECT_TRUE(null_carrier.empty());
	EXPECT_TRUE(null_carrier.release() == 0);
}

// CONTRACT: move:4
// CONTRACT: move:34 —— release() 搬回堆交所有权；载体变空
TEST(MoveRvalue, ReleaseMovesBackToHeap)
{
	movable::reset();
	{
		movable source(5);
		cxx14::rvalue<movable> carrier(source);
		movable* heap_object = carrier.release();
		EXPECT_TRUE(carrier.empty());
		EXPECT_TRUE(heap_object != 0);
		EXPECT_EQ(5, heap_object->value);
		delete heap_object;
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

// CONTRACT: move:7 —— make_rvalue / make_rvalue_copy 工厂
TEST(MoveRvalue, MakeRvalueFactories)
{
	movable::reset();
	{
		cxx14::rvalue<movable> from_heap = cxx14::make_rvalue(new movable(1));
		EXPECT_FALSE(from_heap.empty());
		EXPECT_EQ(1, from_heap.get().value);

		cxx14::rvalue<movable> from_null =
			cxx14::make_rvalue(static_cast<movable*>(0));
		EXPECT_TRUE(from_null.empty());

		movable source(2);
		cxx14::rvalue<movable> copied = cxx14::make_rvalue_copy(source);
		EXPECT_FALSE(copied.empty());
		EXPECT_EQ(2, copied.get().value);
		EXPECT_EQ(2, source.value);                    // 源不变
		EXPECT_EQ(1, movable::count().copy_ctor);
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

// CONTRACT: move:4
// CONTRACT: move:34 —— 纯拷贝类型走默认协议的分派（steal/heap 都退化为拷贝）
TEST(MoveRvalue, CopyOnlyTypeUsesCopyFallbackProtocol)
{
	copy_only::reset();
	{
		copy_only source(6);
		cxx14::rvalue<copy_only> carrier(source);
		EXPECT_FALSE(carrier.empty());
		EXPECT_EQ(6, carrier.get().value);
		EXPECT_EQ(1, copy_only::count().copy_ctor);

		copy_only* heap_object = carrier.release();
		EXPECT_TRUE(carrier.empty());
		EXPECT_TRUE(heap_object != 0);
		EXPECT_EQ(6, heap_object->value);
		delete heap_object;
	}
	EXPECT_EQ(0, copy_only::count().live);
	EXPECT_TRUE(all_constructions_destroyed(copy_only::count()));
}

// CONTRACT: move:34 —— 未消费时析构回收（RAII）：存储对象被 destroy 一次而非泄漏
TEST(MoveRvalue, UnconsumedCarrierRecyclesStoredObject)
{
	movable::reset();
	{
		movable source(1);
		{
			cxx14::rvalue<movable> carrier(source);
			EXPECT_EQ(2, movable::count().live);
		}
		EXPECT_EQ(1, movable::count().live);
		EXPECT_EQ(1, movable::count().dtor);
	}
	EXPECT_EQ(0, movable::count().live);
	EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

// CONTRACT: move:33 —— 载体就地存储：get() 地址满足对齐，且不额外堆分配
TEST(MoveRvalue, InPlaceStorageIsAlignedAndAllocatesNothing)
{
	wide_storage wide;
	wide.value = 1.5L;

	const unsigned long new_calls_before = rvalue_test_new_calls();
	std::size_t address = 0;
	long double observed = 0.0L;
	{
		cxx14::rvalue<wide_storage> carrier(wide);
		address = reinterpret_cast<std::size_t>(&carrier.get());
		observed = carrier.get().value;
	}
	const unsigned long new_calls_after = rvalue_test_new_calls();

	EXPECT_EQ(0u, address % cxx14::alignment_of<wide_storage>::value);
	EXPECT_EQ(1.5L, observed);
	EXPECT_EQ(new_calls_before, new_calls_after);   // 就地存储：0 次额外堆分配

	// 对照：release() 把对象搬回堆，返回独立于载体内部存储的堆对象。
	// 不依赖精确 new 次数：替换分配器与优化/sanitizer 交互时计数口径不稳定
	// （报告 R10/B-9），改断可观察行为（非空 + 地址独立 + 值正确），跨配置稳定。
	cxx14::rvalue<wide_storage> releaser(wide);
	const wide_storage* in_place = &releaser.get();
	wide_storage* heap_object = releaser.release();
	EXPECT_TRUE(heap_object != 0);
	EXPECT_TRUE(static_cast<const void*>(heap_object)
	            != static_cast<const void*>(in_place));
	EXPECT_EQ(1.5L, heap_object->value);
	delete heap_object;
}

// CONTRACT: move:33 —— over-aligned 类型的 release() 堆路径在 MSVC /W4 /WX 下
// 不得产生头内告警（R2 回归：C4316「堆上分配的对象可能不是对齐 N」由
// move.hpp heap_dispatch 的 `new T` 实例化点产生；C++17 前 new 不保证
// over-aligned 对齐属契约登记的环境级限制，但库头必须 0 告警 → 头内定点抑制）。
// 用公开 aligned_storage<1,64> 构造 64 对齐类型：C++98 可移植表达、跨平台同构。
namespace
{
typedef cxx14::aligned_storage<1, 64>::type over_aligned_storage;

struct over_aligned_object
{
	over_aligned_storage storage;
	int value;
	explicit over_aligned_object(int v = 0) : value(v) { }
	over_aligned_object(const over_aligned_object& o) : value(o.value) { }
};

TEST(MoveRvalue, OverAlignedReleaseCompilesWithoutHeaderWarning)
{
	over_aligned_object object(7);

	cxx14::rvalue<over_aligned_object> carrier(object);
	over_aligned_object* heap_object = carrier.release();

	EXPECT_TRUE(heap_object != 0);
	EXPECT_EQ(7, heap_object->value);
	delete heap_object;
}

} // namespace
