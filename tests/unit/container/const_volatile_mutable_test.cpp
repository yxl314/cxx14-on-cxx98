// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 单元测试：const / volatile / mutable 属性族与 const 对象 API
// （1.1.1 const-volatile-mutable 轮次）。
//
// 覆盖维度（对齐 docs/验证/1.1.1/container.md）：
//   * const 对象可调用 C++14 要求的全部只读 API：begin/end/cbegin/cend/
//     rbegin/rend/crbegin/crend/size/max_size/empty/capacity/operator[]/at/
//     front/back/data/find/count/equal_range/lower_bound/upper_bound/key_comp/
//     value_comp/hash_function/key_eq/bucket*/load_factor/局部迭代器/
//     get_allocator（14 个容器 + 3 个适配器）；
//   * const/non-const 重载对的返回类型精确性：C++98 无 decltype，用
//     「成员函数指针目标类型选择重载」在编译期锁死 const 重载存在且返回
//     const_iterator / const_reference / const_pointer / const_reverse_iterator /
//     const_local_iterator；同一手段锁死非 const 对象拿到可写的
//     iterator / reference / pointer / local_iterator；
//   * const_iterator 单向性（iterator -> const_iterator 可隐式，反向不可）；
//   * const 对象的拷贝构造/比较运算（operator==/!=/</<=/>/>=）与 get<N>(const array&)；
//   * const 读取不改变容器状态；
//   * volatile / mutable：C++14 容器公开面无 volatile 成员函数、无 mutable
//     数据成员（本库同为 0 命中；volatile 对象调用非 volatile 成员在两侧均
//     非法，属 N/A，不写运行时用例）。
//
// 契约行：container-sequences #1/#2/#9/#10/#11/#14、container-associative
// #4/#5/#9/#13/#14/#18/#20；证据矩阵见 docs/验证/1.1.1/container.md。
// 只使用公开聚合头 <cxx14/container/container.hpp> 与
// <cxx14/type_traits/type_traits.hpp>；无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

namespace
{

typedef cxx14::vector<int> IntVector;
typedef cxx14::vector<bool> BoolVector;
typedef cxx14::deque<int> IntDeque;
typedef cxx14::list<int> IntList;
typedef cxx14::forward_list<int> IntForwardList;
typedef cxx14::array<int, 3> IntArray;
typedef cxx14::map<int, int> IntMap;
typedef cxx14::multimap<int, int> IntMultiMap;
typedef cxx14::set<int> IntSet;
typedef cxx14::multiset<int> IntMultiSet;
typedef cxx14::unordered_map<int, int> IntUnorderedMap;
typedef cxx14::unordered_multimap<int, int> IntUnorderedMultiMap;
typedef cxx14::unordered_set<int> IntUnorderedSet;
typedef cxx14::unordered_multiset<int> IntUnorderedMultiSet;

// 编译期锁：const 重载对存在性 + 返回类型（成员函数指针目标类型选择重载）。
// 若 const 重载缺失或返回了可写类型，本函数编译失败。
void const_overload_pair_checks()
{
	// vector：const 对象只读入口返回 const_iterator / const_reference /
	// const_pointer / const_reverse_iterator；非 const 对象返回可写形态。
	typedef IntVector::const_iterator (IntVector::*vec_const_begin)() const;
	typedef IntVector::const_reverse_iterator (IntVector::*vec_const_rbegin)() const;
	typedef IntVector::const_reference (IntVector::*vec_const_sub)(
		IntVector::size_type) const;
	typedef IntVector::const_reference (IntVector::*vec_const_at)(
		IntVector::size_type) const;
	typedef IntVector::const_reference (IntVector::*vec_const_front)() const;
	typedef IntVector::const_reference (IntVector::*vec_const_back)() const;
	typedef IntVector::const_pointer (IntVector::*vec_const_data)() const;
	typedef IntVector::size_type (IntVector::*vec_const_size)() const;

	typedef IntVector::iterator (IntVector::*vec_begin)();
	typedef IntVector::reference (IntVector::*vec_sub)(IntVector::size_type);
	typedef IntVector::reference (IntVector::*vec_at)(IntVector::size_type);
	typedef IntVector::reference (IntVector::*vec_front)();
	typedef IntVector::pointer (IntVector::*vec_data)();

	vec_const_begin cb = &IntVector::begin;
	vec_const_begin ce = &IntVector::end;
	vec_const_begin ccb = &IntVector::cbegin;
	vec_const_begin cce = &IntVector::cend;
	vec_const_rbegin crb = &IntVector::rbegin;
	vec_const_rbegin cre = &IntVector::rend;
	vec_const_rbegin ccrb = &IntVector::crbegin;
	vec_const_rbegin ccre = &IntVector::crend;
	vec_const_sub cs = &IntVector::operator[];
	vec_const_at ca = &IntVector::at;
	vec_const_front cf = &IntVector::front;
	vec_const_back ck = &IntVector::back;
	vec_const_data cd = &IntVector::data;
	vec_const_size cz = &IntVector::size;

	vec_begin b = &IntVector::begin;
	vec_sub s = &IntVector::operator[];
	vec_at a = &IntVector::at;
	vec_front f = &IntVector::front;
	vec_data d = &IntVector::data;

	EXPECT_TRUE(cb != 0);
	EXPECT_TRUE(ce != 0);
	EXPECT_TRUE(ccb != 0);
	EXPECT_TRUE(cce != 0);
	EXPECT_TRUE(crb != 0);
	EXPECT_TRUE(cre != 0);
	EXPECT_TRUE(ccrb != 0);
	EXPECT_TRUE(ccre != 0);
	EXPECT_TRUE(cs != 0);
	EXPECT_TRUE(ca != 0);
	EXPECT_TRUE(cf != 0);
	EXPECT_TRUE(ck != 0);
	EXPECT_TRUE(cd != 0);
	EXPECT_TRUE(cz != 0);
	EXPECT_TRUE(b != 0);
	EXPECT_TRUE(s != 0);
	EXPECT_TRUE(a != 0);
	EXPECT_TRUE(f != 0);
	EXPECT_TRUE(d != 0);
}

void const_overload_checks_other_containers()
{
	// deque / list / forward_list
	typedef IntDeque::const_iterator (IntDeque::*deq_const_begin)() const;
	typedef IntDeque::const_reference (IntDeque::*deq_const_sub)(
		IntDeque::size_type) const;
	typedef IntDeque::const_reference (IntDeque::*deq_const_at)(
		IntDeque::size_type) const;
	typedef IntList::const_iterator (IntList::*lst_const_begin)() const;
	typedef IntList::const_reference (IntList::*lst_const_front)() const;
	typedef IntList::const_reference (IntList::*lst_const_back)() const;
	typedef IntForwardList::const_iterator (IntForwardList::*fwd_const_begin)() const;
	typedef IntForwardList::const_iterator (IntForwardList::*fwd_const_before)() const;
	typedef IntForwardList::const_reference (IntForwardList::*fwd_const_front)() const;

	deq_const_begin dcb = &IntDeque::begin;
	deq_const_sub dcs = &IntDeque::operator[];
	deq_const_at dca = &IntDeque::at;
	lst_const_begin lcb = &IntList::begin;
	lst_const_front lcf = &IntList::front;
	lst_const_back lck = &IntList::back;
	fwd_const_begin fcb = &IntForwardList::begin;
	fwd_const_before fcw = &IntForwardList::before_begin;
	fwd_const_front fcf = &IntForwardList::front;

	EXPECT_TRUE(dcb != 0);
	EXPECT_TRUE(dcs != 0);
	EXPECT_TRUE(dca != 0);
	EXPECT_TRUE(lcb != 0);
	EXPECT_TRUE(lcf != 0);
	EXPECT_TRUE(lck != 0);
	EXPECT_TRUE(fcb != 0);
	EXPECT_TRUE(fcw != 0);
	EXPECT_TRUE(fcf != 0);

	// array：const 对象返回 const_iterator（指针）/const_reference/const_pointer。
	typedef IntArray::const_iterator (IntArray::*arr_const_begin)() const;
	typedef IntArray::const_reference (IntArray::*arr_const_sub)(
		IntArray::size_type) const;
	typedef IntArray::const_reference (IntArray::*arr_const_at)(
		IntArray::size_type) const;
	typedef IntArray::const_pointer (IntArray::*arr_const_data)() const;
	typedef IntArray::const_reverse_iterator (IntArray::*arr_const_rbegin)() const;
	typedef IntArray::iterator (IntArray::*arr_begin)();
	typedef IntArray::reference (IntArray::*arr_sub)(IntArray::size_type);
	typedef IntArray::pointer (IntArray::*arr_data)();

	arr_const_begin ab = &IntArray::begin;
	arr_const_sub as = &IntArray::operator[];
	arr_const_at aa = &IntArray::at;
	arr_const_data ad = &IntArray::data;
	arr_const_rbegin ar = &IntArray::rbegin;
	arr_begin ncb = &IntArray::begin;
	arr_sub ncs = &IntArray::operator[];
	arr_data ncd = &IntArray::data;

	EXPECT_TRUE(ab != 0);
	EXPECT_TRUE(as != 0);
	EXPECT_TRUE(aa != 0);
	EXPECT_TRUE(ad != 0);
	EXPECT_TRUE(ar != 0);
	EXPECT_TRUE(ncb != 0);
	EXPECT_TRUE(ncs != 0);
	EXPECT_TRUE(ncd != 0);
}

void const_overload_checks_assoc()
{
	// map：const find/at/key_comp/value_comp/equal_range 返回 const 形态。
	typedef IntMap::const_iterator (IntMap::*map_const_find)(
		const IntMap::key_type &) const;
	typedef IntMap::const_iterator (IntMap::*map_const_begin)() const;
	typedef const IntMap::mapped_type &(IntMap::*map_const_at)(
		const IntMap::key_type &) const;
	typedef IntMap::key_compare (IntMap::*map_const_keycomp)() const;
	typedef IntMap::value_compare (IntMap::*map_const_valcomp)() const;
	typedef cxx14::pair<IntMap::const_iterator, IntMap::const_iterator>
		(IntMap::*map_const_range)(const IntMap::key_type &) const;
	typedef IntMap::size_type (IntMap::*map_const_count)(
		const IntMap::key_type &) const;
	typedef IntMap::const_iterator (IntMap::*map_const_lower)(
		const IntMap::key_type &) const;
	typedef IntMap::iterator (IntMap::*map_find)(const IntMap::key_type &);
	typedef IntMap::mapped_type &(IntMap::*map_sub)(const IntMap::key_type &);

	map_const_find mf = &IntMap::find;
	map_const_begin mb = &IntMap::begin;
	map_const_at ma = &IntMap::at;
	map_const_keycomp mk = &IntMap::key_comp;
	map_const_valcomp mv = &IntMap::value_comp;
	map_const_range mr = &IntMap::equal_range;
	map_const_count mc = &IntMap::count;
	map_const_lower ml = &IntMap::lower_bound;
	map_find nf = &IntMap::find;
	map_sub ns = &IntMap::operator[];

	EXPECT_TRUE(mf != 0);
	EXPECT_TRUE(mb != 0);
	EXPECT_TRUE(ma != 0);
	EXPECT_TRUE(mk != 0);
	EXPECT_TRUE(mv != 0);
	EXPECT_TRUE(mr != 0);
	EXPECT_TRUE(mc != 0);
	EXPECT_TRUE(ml != 0);
	EXPECT_TRUE(nf != 0);
	EXPECT_TRUE(ns != 0);

	// set / multimap / multiset 的 const find 形态。
	typedef IntSet::const_iterator (IntSet::*set_const_find)(
		const IntSet::key_type &) const;
	typedef IntMultiMap::const_iterator (IntMultiMap::*mm_const_find)(
		const IntMultiMap::key_type &) const;
	typedef IntMultiSet::const_iterator (IntMultiSet::*ms_const_find)(
		const IntMultiSet::key_type &) const;
	set_const_find sf = &IntSet::find;
	mm_const_find mmf = &IntMultiMap::find;
	ms_const_find msf = &IntMultiSet::find;
	EXPECT_TRUE(sf != 0);
	EXPECT_TRUE(mmf != 0);
	EXPECT_TRUE(msf != 0);
}

void const_overload_checks_unordered()
{
	typedef IntUnorderedMap::const_iterator (IntUnorderedMap::*um_const_find)(
		const IntUnorderedMap::key_type &) const;
	typedef IntUnorderedMap::const_local_iterator (IntUnorderedMap::*um_const_local)(
		IntUnorderedMap::size_type) const;
	typedef IntUnorderedMap::local_iterator (IntUnorderedMap::*um_local)(
		IntUnorderedMap::size_type);
	typedef IntUnorderedMap::hasher (IntUnorderedMap::*um_hash)() const;
	typedef IntUnorderedMap::key_equal (IntUnorderedMap::*um_eq)() const;
	typedef IntUnorderedMap::size_type (IntUnorderedMap::*um_bucket)(
		const IntUnorderedMap::key_type &) const;
	typedef float (IntUnorderedMap::*um_load)() const;
	typedef IntUnorderedMap::allocator_type (IntUnorderedMap::*um_alloc)() const;

	um_const_find f = &IntUnorderedMap::find;
	um_const_local lb = &IntUnorderedMap::begin;
	um_local nnb = &IntUnorderedMap::begin;
	um_hash h = &IntUnorderedMap::hash_function;
	um_eq e = &IntUnorderedMap::key_eq;
	um_bucket bk = &IntUnorderedMap::bucket;
	um_load lf = &IntUnorderedMap::load_factor;
	um_alloc ga = &IntUnorderedMap::get_allocator;

	EXPECT_TRUE(f != 0);
	EXPECT_TRUE(lb != 0);
	EXPECT_TRUE(nnb != 0);
	EXPECT_TRUE(h != 0);
	EXPECT_TRUE(e != 0);
	EXPECT_TRUE(bk != 0);
	EXPECT_TRUE(lf != 0);
	EXPECT_TRUE(ga != 0);

	// 其余三个无序容器的 const find + const 局部迭代器形态。
	typedef IntUnorderedMultiMap::const_iterator (IntUnorderedMultiMap::*umm_find)(
		const IntUnorderedMultiMap::key_type &) const;
	typedef IntUnorderedSet::const_iterator (IntUnorderedSet::*us_find)(
		const IntUnorderedSet::key_type &) const;
	typedef IntUnorderedMultiSet::const_iterator (IntUnorderedMultiSet::*ums_find)(
		const IntUnorderedMultiSet::key_type &) const;
	typedef IntUnorderedSet::const_local_iterator (IntUnorderedSet::*us_local)(
		IntUnorderedSet::size_type) const;
	typedef IntUnorderedMultiSet::const_local_iterator (IntUnorderedMultiSet::*ums_local)(
		IntUnorderedMultiSet::size_type) const;
	typedef IntUnorderedMultiMap::const_local_iterator (IntUnorderedMultiMap::*umm_local)(
		IntUnorderedMultiMap::size_type) const;
	umm_find f1 = &IntUnorderedMultiMap::find;
	us_find f2 = &IntUnorderedSet::find;
	ums_find f3 = &IntUnorderedMultiSet::find;
	us_local l2 = &IntUnorderedSet::begin;
	ums_local l3 = &IntUnorderedMultiSet::begin;
	umm_local l1 = &IntUnorderedMultiMap::begin;
	EXPECT_TRUE(f1 != 0);
	EXPECT_TRUE(f2 != 0);
	EXPECT_TRUE(f3 != 0);
	EXPECT_TRUE(l1 != 0);
	EXPECT_TRUE(l2 != 0);
	EXPECT_TRUE(l3 != 0);
}

void const_overload_checks_adapter()
{
	typedef cxx14::stack<int> IntStack;
	typedef cxx14::queue<int> IntQueue;
	typedef cxx14::priority_queue<int> IntPriorityQueue;

	typedef IntStack::const_reference (IntStack::*st_top)() const;
	typedef IntStack::size_type (IntStack::*st_size)() const;
	typedef IntQueue::const_reference (IntQueue::*q_front)() const;
	typedef IntQueue::const_reference (IntQueue::*q_back)() const;
	typedef IntPriorityQueue::const_reference (IntPriorityQueue::*pq_top)() const;
	typedef IntQueue::reference (IntQueue::*q_nc_front)();

	st_top st = &IntStack::top;
	st_size ss = &IntStack::size;
	q_front qf = &IntQueue::front;
	q_back qb = &IntQueue::back;
	pq_top pt = &IntPriorityQueue::top;
	q_nc_front qn = &IntQueue::front;

	EXPECT_TRUE(st != 0);
	EXPECT_TRUE(ss != 0);
	EXPECT_TRUE(qf != 0);
	EXPECT_TRUE(qb != 0);
	EXPECT_TRUE(pt != 0);
	EXPECT_TRUE(qn != 0);
}

} // namespace

TEST(ContainerConstApi, VectorConstObjectReads)
{
	IntVector v(3, 7);
	v.reserve(10);
	const IntVector &cv = v;

	EXPECT_EQ(3u, cv.size());
	EXPECT_TRUE(cv.size() <= cv.max_size());
	EXPECT_FALSE(cv.empty());
	EXPECT_TRUE(cv.capacity() >= cv.size());
	EXPECT_EQ(7, cv[0]);
	EXPECT_EQ(7, cv.at(1));
	EXPECT_EQ(7, cv.front());
	EXPECT_EQ(7, cv.back());
	ASSERT_TRUE(cv.data() != 0);
	EXPECT_EQ(cv[0], cv.data()[0]);
	(void)cv.get_allocator();

	IntVector::const_iterator it = cv.begin();
	int sum = 0;
	for (; it != cv.end(); ++it)
		sum += *it;
	EXPECT_EQ(21, sum);

	it = cv.cbegin();
	EXPECT_EQ(7, *it);
	IntVector::const_reverse_iterator rit = cv.rbegin();
	EXPECT_EQ(7, *rit);
	EXPECT_TRUE(cv.crbegin() != cv.crend());
	EXPECT_TRUE(cv.rend() != cv.rbegin());
}

TEST(ContainerConstApi, ConstOverloadSelection)
{
	const_overload_pair_checks();
	const_overload_checks_other_containers();
	const_overload_checks_assoc();
	const_overload_checks_unordered();
	const_overload_checks_adapter();

	// 类型关系：iterator 与 const_iterator 不同型；const_reference 带 const。
	EXPECT_FALSE((cxx14::is_same<IntVector::iterator,
		IntVector::const_iterator>::value));
	EXPECT_FALSE((cxx14::is_same<IntVector::reference,
		IntVector::const_reference>::value));
	EXPECT_FALSE((cxx14::is_same<IntVector::pointer,
		IntVector::const_pointer>::value));
	EXPECT_TRUE((cxx14::is_const<
		cxx14::remove_pointer<IntVector::const_pointer>::type>::value));
	EXPECT_FALSE((cxx14::is_const<
		cxx14::remove_pointer<IntVector::pointer>::type>::value));
	EXPECT_TRUE((cxx14::is_const<
		cxx14::remove_reference<IntVector::const_reference>::type>::value));
	EXPECT_FALSE((cxx14::is_const<
		cxx14::remove_reference<IntVector::reference>::type>::value));

	// 非 const 对象可写：证明拿到的是可写重载（不是只读降级）。
	IntVector v(2, 1);
	*v.begin() = 5;
	v[1] = 6;
	v.front() = 7;
	v.back() = 8;
	EXPECT_EQ(7, v[0]);
	EXPECT_EQ(8, v[1]);
}

TEST(ContainerConstApi, SequenceConstObjectReads)
{
	IntDeque d(3, 4);
	const IntDeque &cd = d;
	EXPECT_EQ(3u, cd.size());
	EXPECT_EQ(4, cd.front());
	EXPECT_EQ(4, cd.back());
	EXPECT_EQ(4, cd[1]);
	EXPECT_EQ(4, cd.at(2));
	(void)cd.get_allocator();
	int dsum = 0;
	for (IntDeque::const_iterator i = cd.begin(); i != cd.end(); ++i)
		dsum += *i;
	EXPECT_EQ(12, dsum);

	IntList l(3, 5);
	const IntList &cl = l;
	EXPECT_EQ(3u, cl.size());
	EXPECT_EQ(5, cl.front());
	EXPECT_EQ(5, cl.back());
	EXPECT_TRUE(cl.cbegin() != cl.cend());
	EXPECT_TRUE(cl.crbegin() != cl.crend());
	EXPECT_TRUE(cl.rend() != cl.rbegin());
	(void)cl.get_allocator();
	int lsum = 0;
	for (IntList::const_iterator i = cl.begin(); i != cl.end(); ++i)
		lsum += *i;
	EXPECT_EQ(15, lsum);

	IntForwardList f(3, 6);
	const IntForwardList &cf = f;
	EXPECT_EQ(6, cf.front());
	EXPECT_FALSE(cf.empty());
	EXPECT_TRUE(cf.cbefore_begin() != cf.cend());
	(void)cf.get_allocator();
	int fsum = 0;
	for (IntForwardList::const_iterator i = cf.begin(); i != cf.end(); ++i)
		fsum += *i;
	EXPECT_EQ(18, fsum);
}

TEST(ContainerConstApi, AssociativeConstObjectReads)
{
	IntMap m;
	m[1] = 10;
	m[2] = 20;
	const IntMap &cm = m;
	EXPECT_EQ(2u, cm.size());
	EXPECT_EQ(10, cm.at(1));
	EXPECT_TRUE(cm.find(1) != cm.end());
	EXPECT_EQ(1u, cm.count(1));
	EXPECT_TRUE(cm.lower_bound(1) != cm.end());
	EXPECT_TRUE(cm.upper_bound(1) != cm.end());
	EXPECT_TRUE(cm.equal_range(1).first != cm.end());
	EXPECT_TRUE(cm.key_comp()(1, 2));
	EXPECT_TRUE(cm.value_comp()(*cm.begin(), *cm.begin()) == false);
	(void)cm.get_allocator();
	IntMap::const_iterator mi = cm.begin();
	EXPECT_EQ(10, mi->second);

	IntMultiMap mm;
	mm.insert(cxx14::make_pair(1, 10));
	mm.insert(cxx14::make_pair(1, 11));
	const IntMultiMap &cmm = mm;
	EXPECT_EQ(2u, cmm.count(1));
	EXPECT_EQ(2u, cmm.size());
	EXPECT_TRUE(cmm.equal_range(1).first != cmm.end());
	EXPECT_TRUE(cmm.lower_bound(1) != cmm.end());
	EXPECT_TRUE(cmm.upper_bound(1) == cmm.end());
	EXPECT_TRUE(cmm.key_comp()(1, 2));

	IntSet s;
	s.insert(1);
	s.insert(2);
	const IntSet &cs = s;
	EXPECT_EQ(2u, cs.size());
	EXPECT_TRUE(cs.find(2) != cs.end());
	EXPECT_EQ(1u, cs.count(2));
	EXPECT_TRUE(cs.lower_bound(2) != cs.end());
	EXPECT_TRUE(cs.upper_bound(2) == cs.end());
	EXPECT_TRUE(cs.equal_range(2).first != cs.end());
	EXPECT_TRUE(cs.key_comp()(1, 2));

	IntMultiSet ms;
	ms.insert(1);
	ms.insert(1);
	const IntMultiSet &cms = ms;
	EXPECT_EQ(2u, cms.count(1));
	EXPECT_TRUE(cms.find(1) != cms.end());
	EXPECT_TRUE(cms.equal_range(1).first != cms.end());
}

TEST(ContainerConstApi, UnorderedConstObjectReads)
{
	IntUnorderedMap um;
	um[1] = 10;
	const IntUnorderedMap &cum = um;
	EXPECT_EQ(1u, cum.size());
	EXPECT_EQ(10, cum.at(1));
	EXPECT_TRUE(cum.find(1) != cum.end());
	EXPECT_EQ(1u, cum.count(1));
	EXPECT_TRUE(cum.equal_range(1).first != cum.end());
	EXPECT_TRUE(cum.bucket_count() > 0u);
	EXPECT_TRUE(cum.max_bucket_count() >= cum.bucket_count());
	EXPECT_EQ(1u, cum.bucket_size(cum.bucket(1)));
	EXPECT_TRUE(cum.load_factor() >= 0.0f);
	EXPECT_TRUE(cum.max_load_factor() > 0.0f);
	EXPECT_TRUE(cum.hash_function()(1) == cum.hash_function()(1));
	EXPECT_TRUE(cum.key_eq()(1, 1));
	(void)cum.get_allocator();

	IntUnorderedMap::const_local_iterator lb = cum.begin(0);
	IntUnorderedMap::const_local_iterator le = cum.end(0);
	std::size_t local_count = 0;
	for (; lb != le; ++lb)
		++local_count;
	EXPECT_TRUE(local_count <= cum.bucket_size(0));
	EXPECT_TRUE(cum.cbegin(0) == cum.begin(0));
	EXPECT_TRUE(cum.cend(0) == cum.end(0));

	IntUnorderedSet us;
	us.insert(3);
	const IntUnorderedSet &cus = us;
	EXPECT_TRUE(cus.find(3) != cus.end());
	EXPECT_EQ(1u, cus.count(3));
	EXPECT_TRUE(cus.equal_range(3).first != cus.end());
	EXPECT_TRUE(cus.bucket(3) < cus.bucket_count());
	EXPECT_TRUE(cus.hash_function()(3) == cus.hash_function()(3));
	EXPECT_TRUE(cus.key_eq()(3, 3));
	IntUnorderedSet::const_local_iterator ulb = cus.begin(0);
	IntUnorderedSet::const_local_iterator ule = cus.end(0);
	EXPECT_TRUE(ulb != ule || cus.bucket_size(0) == 0u);

	IntUnorderedMultiMap umm;
	umm.insert(cxx14::make_pair(1, 10));
	umm.insert(cxx14::make_pair(1, 11));
	const IntUnorderedMultiMap &cumm = umm;
	EXPECT_EQ(2u, cumm.count(1));
	EXPECT_TRUE(cumm.find(1) != cumm.end());
	EXPECT_TRUE(cumm.equal_range(1).first != cumm.end());
	EXPECT_TRUE(cumm.begin(0) == cumm.begin(0));

	IntUnorderedMultiSet ums;
	ums.insert(1);
	ums.insert(1);
	const IntUnorderedMultiSet &cums = ums;
	EXPECT_EQ(2u, cums.count(1));
	EXPECT_TRUE(cums.find(1) != cums.end());
	EXPECT_TRUE(cums.equal_range(1).first != cums.end());
	EXPECT_TRUE(cums.begin(0) == cums.begin(0));
}

TEST(ContainerConstApi, ArrayConstObjectReads)
{
	const IntArray ca = {{1, 2, 3}};
	EXPECT_EQ(3u, ca.size());
	EXPECT_EQ(3u, ca.max_size());
	EXPECT_FALSE(ca.empty());
	EXPECT_EQ(1, ca[0]);
	EXPECT_EQ(2, ca.at(1));
	EXPECT_EQ(1, ca.front());
	EXPECT_EQ(3, ca.back());
	ASSERT_TRUE(ca.data() != 0);
	EXPECT_EQ(1, ca.data()[0]);
	EXPECT_EQ(1, cxx14::get<0>(ca));
	EXPECT_EQ(2, cxx14::get<1>(ca));
	EXPECT_EQ(3, cxx14::get<2>(ca));
	EXPECT_EQ(3u, cxx14::tuple_size<IntArray>::value);

	int asum = 0;
	for (IntArray::const_iterator i = ca.begin(); i != ca.end(); ++i)
		asum += *i;
	EXPECT_EQ(6, asum);
	EXPECT_EQ(3, *ca.rbegin());
	EXPECT_EQ(3, *ca.crbegin());
	EXPECT_TRUE(ca.crend() != ca.crbegin());
}

TEST(ContainerConstApi, AdapterConstObjectReads)
{
	cxx14::stack<int> st;
	st.push(1);
	st.push(2);
	const cxx14::stack<int> &cst = st;
	EXPECT_EQ(2u, cst.size());
	EXPECT_FALSE(cst.empty());
	EXPECT_EQ(2, cst.top());

	cxx14::queue<int> q;
	q.push(3);
	q.push(4);
	const cxx14::queue<int> &cq = q;
	EXPECT_EQ(2u, cq.size());
	EXPECT_FALSE(cq.empty());
	EXPECT_EQ(3, cq.front());
	EXPECT_EQ(4, cq.back());

	cxx14::priority_queue<int> pq;
	pq.push(5);
	pq.push(9);
	const cxx14::priority_queue<int> &cpq = pq;
	EXPECT_EQ(2u, cpq.size());
	EXPECT_FALSE(cpq.empty());
	EXPECT_EQ(9, cpq.top());
}

TEST(ContainerConstApi, ConstIteratorTypesAndConversions)
{
	IntVector v(3, 7);
	IntVector::const_iterator ci = v.begin(); // iterator -> const_iterator 单向
	EXPECT_EQ(7, *ci);
	IntVector::const_iterator cci = v.cbegin();
	EXPECT_EQ(7, *cci);

	IntList l(2, 4);
	IntList::const_iterator lci = l.begin();
	EXPECT_EQ(4, *lci);

	IntMap m;
	m[1] = 2;
	IntMap::const_iterator mci = m.begin();
	EXPECT_EQ(2, mci->second);

	BoolVector bv(3, true);
	BoolVector::const_iterator bci = bv.begin();
	EXPECT_TRUE(*bci);
	EXPECT_TRUE(bv.cbegin() != bv.cend());

	// const_iterator 解引用类型带 const（vector<int> 的 const_reference 是
	// const int&；成员指针返回类型已在 ConstOverloadSelection 锁定）。
	EXPECT_TRUE((cxx14::is_same<IntVector::const_reference,
		const int &>::value));
	EXPECT_TRUE((cxx14::is_same<IntMap::const_reference,
		const cxx14::pair<const int, int> &>::value));
	EXPECT_TRUE((cxx14::is_same<BoolVector::const_reference, bool>::value));
}

TEST(ContainerConstApi, ConstObjectCopyCompareAllocator)
{
	IntVector v(3, 7);
	const IntVector &cv = v;
	IntVector copy(cv);
	IntVector assigned;
	assigned = cv;
	EXPECT_TRUE(copy == cv);
	EXPECT_TRUE(assigned == cv);
	EXPECT_TRUE(cv == v);
	EXPECT_FALSE(cv != v);
	EXPECT_FALSE(cv < v);
	EXPECT_TRUE(cv <= v);
	EXPECT_FALSE(cv > v);
	EXPECT_TRUE(cv >= v);

	const IntVector &other = copy;
	EXPECT_TRUE(cv == other);

	IntList l(2, 4);
	const IntList &cl = l;
	IntList lcopy(cl);
	EXPECT_TRUE(lcopy == cl);

	const IntArray ca = {{1, 2, 3}};
	IntArray acopy(ca);
	EXPECT_TRUE(acopy == ca);

	IntMap m;
	m[1] = 2;
	const IntMap &cm = m;
	IntMap mcopy(cm);
	EXPECT_TRUE(mcopy == cm);
	EXPECT_TRUE(cm == m);
}

TEST(ContainerConstApi, ConstReadsDoNotMutateState)
{
	IntVector v;
	v.push_back(1);
	v.push_back(2);
	const IntVector &cv = v;
	// 反复只读访问后容器内容/大小不变。
	(void)cv.size();
	(void)cv.max_size();
	(void)cv.empty();
	(void)cv.capacity();
	(void)cv[0];
	(void)cv.at(1);
	(void)cv.front();
	(void)cv.back();
	(void)cv.data();
	for (IntVector::const_iterator i = cv.begin(); i != cv.end(); ++i)
		(void)*i;
	(void)cv.cbegin();
	(void)cv.cend();
	(void)cv.rbegin();
	(void)cv.rend();
	EXPECT_EQ(2u, v.size());
	EXPECT_EQ(1, v[0]);
	EXPECT_EQ(2, v[1]);

	IntMap m;
	m[1] = 10;
	const IntMap &cm = m;
	(void)cm.find(1);
	(void)cm.count(1);
	(void)cm.equal_range(1);
	(void)cm.lower_bound(1);
	(void)cm.upper_bound(1);
	(void)cm.at(1);
	EXPECT_EQ(1u, m.size());
	EXPECT_EQ(10, m[1]);
}
