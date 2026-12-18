// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// container 单元测试：特殊成员 / =default / trivial / 访问控制 / move-only
// （1.1.3 特殊成员-delete-default-访问控制轮次）。
//
// 覆盖维度（对齐 docs/验证/1.1.3/container.md）：
//   1. `vector<bool>::reference`（_Bit_reference）：拷贝构造**平凡**（与 C++14
//      std::_Bit_reference 一致；1.1.3 修复：C++11+ `= default`、C++98 隐式），
//      拷贝赋值用户提供 → 非平凡可赋值、非 trivially copyable、析构平凡；
//      拷贝代理仍指向同一位（运行期写穿验证）；
//   2. 容器 `allocator_type`（cxx14::container::allocator / new_allocator 链）：
//      拷贝赋值**平凡**（与 GCC 6.4 std::allocator 一致；1.1.3 修复），
//      拷贝构造/析构用户提供（非平凡，与 std 一致），空类型、可默认构造；
//   3. `array`：保持聚合（无用户构造，`{{...}}` 聚合初始化可用）→ 元素平凡时
//      trivially copyable / trivial / standard-layout；拷贝/赋值可用；
//      `array<int,0>` 同样平凡；
//   4. 17 个容器/适配器的特殊成员可用性：拷贝构造/拷贝赋值/移动入口（C++98 档
//      「移动即拷贝」约定）/析构；容器整体非平凡（用户提供析构/拷贝）→
//      trivially copyable / trivially destructible 为假（与 std 一致）；
//   5. 公开嵌套类型与访问控制：`value_type/iterator/const_iterator/reference/
//      size_type/allocator_type` 等公开类型可命名；实现细节（`_M_impl`、
//      适配器 `c`）不可从外部访问——由负向用例
//      `neg_container_protected_impl_access.cpp`、`neg_container_adapter_protected_c.cpp`
//      锁定；
//   6. move-only 元素：`vector<PrivCopy>` 拷贝失败、`array<PrivCopy,2>` 拷贝失败
//      （负向用例锁定；`array` 的移动载体边界见 1.1.2 报告 B 登记）。
//
// 契约行：container-sequences #1/#2（array 聚合/tuple 协议）、#20/#23（移动载体）、
// container-associative #1/#2；证据矩阵见 docs/验证/1.1.3/container.md。
// 只使用公开聚合头 <cxx14/container/container.hpp> 与
// <cxx14/type_traits/type_traits.hpp>；纯 C++98，无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cstddef>

#include <cxx14/container/container.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

typedef cxx14::vector<int> IntVector;
typedef cxx14::vector<bool> BoolVector;
typedef cxx14::deque<int> IntDeque;
typedef cxx14::list<int> IntList;
typedef cxx14::forward_list<int> IntForwardList;
typedef cxx14::array<int, 3> IntArray;
typedef cxx14::array<int, 0> EmptyArray;
typedef cxx14::map<int, int> IntMap;
typedef cxx14::multimap<int, int> IntMultiMap;
typedef cxx14::set<int> IntSet;
typedef cxx14::multiset<int> IntMultiSet;
typedef cxx14::unordered_map<int, int> IntUnorderedMap;
typedef cxx14::unordered_multimap<int, int> IntUnorderedMultiMap;
typedef cxx14::unordered_set<int> IntUnorderedSet;
typedef cxx14::unordered_multiset<int> IntUnorderedMultiSet;
typedef cxx14::stack<int> IntStack;
typedef cxx14::queue<int> IntQueue;
typedef cxx14::priority_queue<int> IntPriorityQueue;

// 只有私有拷贝构造/拷贝赋值的元素（move-only 的 C++98 形态）。
class PrivCopy
{
public:
	PrivCopy() { }
	int value;
private:
	PrivCopy(const PrivCopy &);
	PrivCopy &operator=(const PrivCopy &);
};

// 拷贝构造可用、拷贝赋值被禁止的元素（array<const T,N> 之外的显式用例）。
class PrivAssign
{
public:
	PrivAssign() { }
	PrivAssign(const PrivAssign &) { }
private:
	PrivAssign &operator=(const PrivAssign &);
};

} // namespace

// ---------------------------------------------------------------------------
// vector<bool>::reference：平凡拷贝构造（1.1.3 修复）
// ---------------------------------------------------------------------------
TEST(ContainerSpecialMembers, VectorBoolReferenceTrivialCopy)
{
	typedef BoolVector::reference Ref;

	// 拷贝构造平凡：与 GCC 6.4 C++14 std::_Bit_reference（隐式拷贝构造）一致；
	// 修复前为显式用户定义拷贝构造（非平凡，1.1.1 登记 P1）。
	EXPECT_TRUE((cxx14::is_trivially_copy_constructible<Ref>::value));
	EXPECT_TRUE((cxx14::is_trivially_move_constructible<Ref>::value));
	EXPECT_TRUE((cxx14::is_copy_constructible<Ref>::value));
	EXPECT_TRUE((cxx14::is_trivially_destructible<Ref>::value));

	// 与 std::_Bit_reference 一致：拷贝赋值用户提供 → 非平凡可赋值、非
	// trivially copyable（仍可正常赋值）。
	EXPECT_FALSE((cxx14::is_trivially_copy_assignable<Ref>::value));
	EXPECT_FALSE((cxx14::is_trivially_copyable<Ref>::value));
	EXPECT_TRUE((cxx14::is_copy_assignable<Ref>::value));

	// 运行期：拷贝代理仍指向同一位（按位代理拷贝位指针 + 掩码，不复制位值）。
	BoolVector v(3, false);
	Ref r = v[0];
	Ref s(r);
	s = true;                 // 经拷贝代理写 -> 同一位被置 1
	EXPECT_TRUE(v[0]);
	EXPECT_TRUE(static_cast<bool>(r));
	r = false;                // 经原代理写 -> 同一位被清 0
	EXPECT_FALSE(v[0]);
	EXPECT_FALSE(static_cast<bool>(s));
}

// ---------------------------------------------------------------------------
// allocator_type：平凡拷贝赋值（1.1.3 修复）
// ---------------------------------------------------------------------------
namespace
{

template <typename _Container>
void check_allocator_type()
{
	typedef typename _Container::allocator_type _Alloc;
	EXPECT_TRUE((cxx14::is_copy_constructible<_Alloc>::value));
	EXPECT_TRUE((cxx14::is_copy_assignable<_Alloc>::value));
	EXPECT_TRUE((cxx14::is_trivially_copy_assignable<_Alloc>::value));
	EXPECT_TRUE((cxx14::is_trivially_move_assignable<_Alloc>::value));
	EXPECT_FALSE((cxx14::is_trivially_copy_constructible<_Alloc>::value));
	EXPECT_TRUE((cxx14::is_empty<_Alloc>::value));

	// 运行期：空分配器可默认构造、拷贝、赋值（无状态，语义恒等）。
	_Alloc a;
	_Alloc b(a);
	_Alloc c;
	c = b;
	EXPECT_TRUE(a == b);
	EXPECT_TRUE(b == c);
}

} // namespace

TEST(ContainerSpecialMembers, AllocatorTypeTrivialCopyAssignment)
{
	// 容器默认分配器（cxx14::container::allocator<T>，memory 模块经 using 转发
	// 为 cxx14::allocator）：拷贝赋值平凡，与 GCC 6.4 std::allocator 一致；
	// 修复前用户定义 operator= 使其非平凡（1.1.3 修复）。
	check_allocator_type<IntVector>();
	check_allocator_type<BoolVector>();
	check_allocator_type<IntDeque>();
	check_allocator_type<IntList>();
	check_allocator_type<IntForwardList>();
	check_allocator_type<IntMap>();
	check_allocator_type<IntMultiMap>();
	check_allocator_type<IntSet>();
	check_allocator_type<IntMultiSet>();
	check_allocator_type<IntUnorderedMap>();
	check_allocator_type<IntUnorderedMultiMap>();
	check_allocator_type<IntUnorderedSet>();
	check_allocator_type<IntUnorderedMultiSet>();
}

// ---------------------------------------------------------------------------
// array：聚合性 / 平凡性
// ---------------------------------------------------------------------------
TEST(ContainerSpecialMembers, ArrayAggregateAndTriviality)
{
	// 元素平凡时 array 平凡、标准布局、可平凡拷贝（与 C++14 一致）。
	EXPECT_TRUE((cxx14::is_trivial<IntArray>::value));
	EXPECT_TRUE((cxx14::is_trivially_copyable<IntArray>::value));
	EXPECT_TRUE((cxx14::is_trivially_copy_constructible<IntArray>::value));
	EXPECT_TRUE((cxx14::is_trivially_copy_assignable<IntArray>::value));
	EXPECT_TRUE((cxx14::is_trivially_destructible<IntArray>::value));
	EXPECT_TRUE((cxx14::is_standard_layout<IntArray>::value));
	EXPECT_TRUE((cxx14::is_trivial<EmptyArray>::value));
	EXPECT_TRUE((cxx14::is_trivially_copyable<EmptyArray>::value));

	// 聚合初始化（保持聚合语义：无用户构造函数）。
	IntArray a = {{1, 2, 3}};
	EXPECT_EQ(1, a[0]);
	EXPECT_EQ(2, a[1]);
	EXPECT_EQ(3, a[2]);

	// 拷贝构造 / 拷贝赋值 / 析构可用。
	IntArray b(a);
	EXPECT_EQ(3, b[2]);
	IntArray c = {{4, 5, 6}};
	b = c;
	EXPECT_EQ(4, b[0]);
	EXPECT_EQ(6, b[2]);

	// 空数组与默认初始化。
	EmptyArray e;
	EmptyArray e2(e);
	EXPECT_EQ(0u, e2.size());
	EXPECT_TRUE(e2.empty());
}

// ---------------------------------------------------------------------------
// 容器/适配器特殊成员可用性（拷贝构造/拷贝赋值/移动入口/析构）
// ---------------------------------------------------------------------------
namespace
{

template <typename _Container>
void check_container_special_members(const _Container &seed)
{
	// 拷贝构造 / 拷贝赋值 / 移动入口（C++98 档「移动即拷贝」约定）可用。
	EXPECT_TRUE((cxx14::is_copy_constructible<_Container>::value));
	EXPECT_TRUE((cxx14::is_copy_assignable<_Container>::value));
	EXPECT_TRUE((cxx14::is_move_constructible<_Container>::value));
	EXPECT_TRUE((cxx14::is_move_assignable<_Container>::value));

	// 容器整体非平凡：用户提供析构/拷贝（与 C++14 std 容器一致）。
	EXPECT_FALSE((cxx14::is_trivially_copyable<_Container>::value));
	EXPECT_FALSE((cxx14::is_trivially_destructible<_Container>::value));
	EXPECT_FALSE((cxx14::is_trivial<_Container>::value));

	// 运行期：拷贝构造 / 拷贝赋值 / 析构。
	_Container copy(seed);
	_Container assigned(seed);
	assigned = copy;
	(void)assigned;
}

} // namespace

TEST(ContainerSpecialMembers, ContainerSpecialMembersAvailable)
{
	IntVector v(2, 7);
	check_container_special_members(v);
	IntDeque d(2, 7);
	check_container_special_members(d);
	IntList l(2, 7);
	check_container_special_members(l);
	IntForwardList f(2, 7);
	check_container_special_members(f);
	IntMap m;
	m[1] = 2;
	check_container_special_members(m);
	IntMultiMap mm;
	mm.insert(cxx14::make_pair(1, 2));
	check_container_special_members(mm);
	IntSet s;
	s.insert(1);
	check_container_special_members(s);
	IntMultiSet ms;
	ms.insert(1);
	check_container_special_members(ms);
	IntUnorderedMap um;
	um[1] = 2;
	check_container_special_members(um);
	IntUnorderedMultiMap umm;
	umm.insert(cxx14::make_pair(1, 2));
	check_container_special_members(umm);
	IntUnorderedSet us;
	us.insert(1);
	check_container_special_members(us);
	IntUnorderedMultiSet ums;
	ums.insert(1);
	check_container_special_members(ums);
	BoolVector bv(3, true);
	check_container_special_members(bv);
	IntStack st;
	st.push(1);
	check_container_special_members(st);
	IntQueue q;
	q.push(1);
	check_container_special_members(q);
	IntPriorityQueue pq;
	pq.push(1);
	check_container_special_members(pq);
}

// ---------------------------------------------------------------------------
// 公开嵌套类型 / 访问控制（正向面；负向由 negative 用例锁定）
// ---------------------------------------------------------------------------
TEST(ContainerSpecialMembers, PublicNestedTypesAndAccess)
{
	// 公开类型可命名（C++98 无 static_assert，用 sizeof 与赋值表达可用性）。
	EXPECT_TRUE(sizeof(IntVector::value_type) == sizeof(int));
	EXPECT_TRUE(sizeof(IntVector::size_type) == sizeof(std::size_t));
	EXPECT_TRUE(sizeof(IntVector::difference_type) == sizeof(std::ptrdiff_t));
	EXPECT_TRUE(sizeof(IntVector::allocator_type) >= 1u);
	EXPECT_TRUE(sizeof(IntVector::reference) == sizeof(int &));
	EXPECT_TRUE(sizeof(IntMap::key_type) == sizeof(int));
	EXPECT_TRUE(sizeof(IntMap::mapped_type) == sizeof(int));
	EXPECT_TRUE(sizeof(IntMap::value_type) == sizeof(cxx14::pair<const int, int>));
	EXPECT_TRUE(sizeof(IntSet::key_type) == sizeof(int));
	EXPECT_TRUE(sizeof(IntUnorderedMap::hasher) >= 1u);
	EXPECT_TRUE(sizeof(IntStack::container_type) >= 1u);

	IntVector v(2, 5);
	IntVector::iterator it = v.begin();
	IntVector::const_iterator cit = v.cbegin();
	IntVector::reference ref = *it;
	IntVector::const_reference cref = *cit;
	EXPECT_EQ(5, ref);
	EXPECT_EQ(5, cref);
	IntMap::value_type kv(1, 2);
	EXPECT_EQ(1, kv.first);
	EXPECT_EQ(2, kv.second);
}

// ---------------------------------------------------------------------------
// move-only 元素：容器拷贝的「声明存在、实例化失败」与 array 对齐
// ---------------------------------------------------------------------------
TEST(ContainerSpecialMembers, MoveOnlyElementContainerTraits)
{
	// C++14 标准：vector/list 的拷贝构造**声明存在**（非 deleted）→
	// is_copy_constructible 为真；真正拷贝时元素拷贝失败（负向用例锁定）。
	EXPECT_TRUE((cxx14::is_copy_constructible<IntVector>::value));
	EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::vector<PrivCopy> >::value));
	EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::list<PrivCopy> >::value));

	// 元素不可拷贝/不可赋值时，vector 的运行时拷贝会失败（负向用例
	// neg_container_move_only_element_copy.cpp），这里验证可正常构造与析构。
	cxx14::vector<PrivCopy> v(2);
	EXPECT_EQ(2u, v.size());
	EXPECT_TRUE((cxx14::is_copy_assignable<cxx14::vector<PrivCopy> >::value));
}
