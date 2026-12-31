// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <stdexcept>

namespace
{

template <typename T, bool Propagate, bool AlwaysEqual>
class test_alloc
{
public:
  typedef T value_type;
  typedef T* pointer;
  typedef const T* const_pointer;
  typedef T& reference;
  typedef const T& const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;

  template <typename U>
  struct rebind
  {
    typedef test_alloc<U, Propagate, AlwaysEqual> other;
  };

  test_alloc() : id_(0) { }
  explicit test_alloc(int id) : id_(id) { }
  template <typename U>
  test_alloc(const test_alloc<U, Propagate, AlwaysEqual>& other)
    : id_(other.id())
  {
  }

  pointer allocate(size_type count)
  {
    return static_cast<pointer>(::operator new(count * sizeof(T)));
  }
  void deallocate(pointer pointer_value, size_type)
  {
    ::operator delete(static_cast<void*>(pointer_value));
  }
  size_type max_size() const
  {
    return static_cast<size_type>(-1) / sizeof(T);
  }

  typedef cxx14::integral_constant<bool, Propagate>
      propagate_on_container_move_assignment;
  typedef cxx14::integral_constant<bool, AlwaysEqual> is_always_equal;

  int id() const { return id_; }

private:
  int id_;
};

template <typename T, typename U, bool P, bool E>
bool operator==(const test_alloc<T, P, E>& lhs,
                const test_alloc<U, P, E>& rhs)
{
  return lhs.id() == rhs.id();
}

template <typename T, typename U, bool P, bool E>
bool operator!=(const test_alloc<T, P, E>& lhs,
                const test_alloc<U, P, E>& rhs)
{
  return !(lhs == rhs);
}

template <typename T>
class stateless_alloc
{
public:
  typedef T value_type;
  typedef T* pointer;
  typedef const T* const_pointer;
  typedef T& reference;
  typedef const T& const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;

  template <typename U>
  struct rebind
  {
    typedef stateless_alloc<U> other;
  };

  stateless_alloc() { }
  template <typename U>
  stateless_alloc(const stateless_alloc<U>&) { }

  pointer allocate(size_type count)
  {
    return static_cast<pointer>(::operator new(count * sizeof(T)));
  }
  void deallocate(pointer pointer_value, size_type)
  {
    ::operator delete(static_cast<void*>(pointer_value));
  }
  size_type max_size() const
  {
    return static_cast<size_type>(-1) / sizeof(T);
  }
};

template <typename T, typename U>
bool operator==(const stateless_alloc<T>&, const stateless_alloc<U>&)
{
  return true;
}

template <typename T, typename U>
bool operator!=(const stateless_alloc<T>&, const stateless_alloc<U>&)
{
  return false;
}

template <typename T, std::size_t Limit>
class bounded_alloc
{
public:
  typedef T value_type;
  typedef T* pointer;
  typedef const T* const_pointer;
  typedef T& reference;
  typedef const T& const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;

  template <typename U>
  struct rebind
  {
    typedef bounded_alloc<U, Limit> other;
  };

  bounded_alloc() { }
  template <typename U>
  bounded_alloc(const bounded_alloc<U, Limit>&) { }

  pointer allocate(size_type count)
  {
    if (count > max_size()) throw std::bad_alloc();
    return static_cast<pointer>(::operator new(count * sizeof(T)));
  }
  void deallocate(pointer pointer_value, size_type)
  {
    ::operator delete(static_cast<void*>(pointer_value));
  }
  size_type max_size() const { return Limit; }
};

template <typename T, typename U, std::size_t Limit>
bool operator==(const bounded_alloc<T, Limit>&,
                const bounded_alloc<U, Limit>&)
{
  return true;
}

template <typename T, typename U, std::size_t Limit>
bool operator!=(const bounded_alloc<T, Limit>&,
                const bounded_alloc<U, Limit>&)
{
  return false;
}

template <typename Container>
int forward_count(const Container& values)
{
  int count = 0;
  for (typename Container::const_iterator it = values.begin();
       it != values.end(); ++it)
    ++count;
  return count;
}

struct throwing_tag_value
{
  static bool& armed()
  {
    static bool value = false;
    return value;
  }
  static int& live()
  {
    static int value = 0;
    return value;
  }

  int value;
  explicit throwing_tag_value(int value_value = 0) : value(value_value)
  {
    ++live();
  }
  throwing_tag_value(const throwing_tag_value& other)
    : value(other.value)
  {
    ++live();
  }
  throwing_tag_value(const cxx14::tag<throwing_tag_value>& other)
    : value(other.get().value)
  {
    ++live();
  }
  throwing_tag_value& operator=(const throwing_tag_value& other)
  {
    if (armed()) throw std::runtime_error("tag value copy assign");
    value = other.value;
    return *this;
  }
  throwing_tag_value& operator=(const cxx14::tag<throwing_tag_value>& other)
  {
    if (armed()) throw std::runtime_error("tag value move assign");
    value = other.get().value;
    return *this;
  }
  ~throwing_tag_value() { --live(); }
};

void check_forward_list_tag_assignment()
{
  typedef test_alloc<int, false, false> Alloc;
  typedef cxx14::forward_list<int, Alloc> List;
  {
    List target(Alloc(1));
    target.push_front(1);
    target.push_front(2);
    List source(Alloc(1));
    source.push_front(3);
    source.push_front(4);
    target = cxx14::move(source);
    EXPECT_EQ(2, forward_count(target));
    EXPECT_EQ(4, *target.begin());
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(1, target.get_allocator().id());
  }
  {
    List target(Alloc(1));
    target.push_front(1);
    List source(Alloc(2));
    source.push_front(3);
    source.push_front(4);
    target = cxx14::move(source);
    EXPECT_EQ(2, forward_count(target));
    EXPECT_EQ(4, *target.begin());
    EXPECT_EQ(1, target.get_allocator().id());
  }
}

void check_list_tag_assignment()
{
  typedef test_alloc<int, true, true> PropagatingAlloc;
  typedef cxx14::list<int, PropagatingAlloc> PropagatingList;
  {
    PropagatingList target(PropagatingAlloc(1));
    target.push_back(1);
    PropagatingList source(PropagatingAlloc(2));
    source.push_back(3);
    source.push_back(4);
    target = cxx14::move(source);
    EXPECT_EQ(2u, target.size());
    EXPECT_EQ(4, target.back());
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(2, target.get_allocator().id());
  }

  typedef stateless_alloc<int> AlwaysEqualAlloc;
  typedef cxx14::list<int, AlwaysEqualAlloc> AlwaysEqualList;
  {
    AlwaysEqualList target;
    target.push_back(1);
    AlwaysEqualList source;
    source.push_back(5);
    source.push_back(6);
    target = cxx14::move(source);
    EXPECT_EQ(2u, target.size());
    EXPECT_EQ(6, target.back());
    EXPECT_TRUE(source.empty());
  }

  typedef test_alloc<int, false, false> StatefulAlloc;
  typedef cxx14::list<int, StatefulAlloc> StatefulList;
  {
    StatefulList target(StatefulAlloc(1));
    target.push_back(1);
    StatefulList source(StatefulAlloc(2));
    source.push_back(7);
    source.push_back(8);
    target = cxx14::move(source);
    EXPECT_EQ(2u, target.size());
    EXPECT_EQ(8, target.back());
    EXPECT_EQ(1, target.get_allocator().id());
  }
  {
    StatefulList target(StatefulAlloc(3));
    target.push_back(1);
    StatefulList source(StatefulAlloc(3));
    source.push_back(9);
    target = cxx14::move(source);
    EXPECT_EQ(1u, target.size());
    EXPECT_EQ(9, target.front());
    EXPECT_TRUE(source.empty());
  }
}

void check_list_merge_and_splice_edges()
{
  cxx14::list<int> lhs;
  lhs.push_back(1);
  lhs.push_back(4);
  cxx14::list<int> rhs;
  rhs.push_back(2);
  rhs.push_back(3);
  lhs.merge(rhs);
  EXPECT_EQ(4u, lhs.size());
  cxx14::list<int>::const_iterator it = lhs.begin();
  EXPECT_EQ(1, *it); ++it;
  EXPECT_EQ(2, *it); ++it;
  EXPECT_EQ(3, *it); ++it;
  EXPECT_EQ(4, *it);

  cxx14::list<int> descending_lhs;
  descending_lhs.push_back(4);
  descending_lhs.push_back(2);
  cxx14::list<int> descending_rhs;
  descending_rhs.push_back(3);
  descending_rhs.push_back(1);
  descending_lhs.merge(descending_rhs, cxx14::greater<int>());
  EXPECT_EQ(4, descending_lhs.front());
  EXPECT_EQ(1, descending_lhs.back());

  cxx14::list<int> values;
  values.push_back(5);
  values.push_back(6);
  values.splice(values.begin(), values, values.begin(), values.begin());
  EXPECT_EQ(2u, values.size());
  EXPECT_EQ(5, values.front());
  cxx14::list<int> empty;
  values.splice(values.end(), empty);
  EXPECT_EQ(2u, values.size());
  EXPECT_EQ(6, values.back());
}

void check_associative_edges()
{
  cxx14::map<int, int> values;
  values.insert(cxx14::make_pair(1, 10));
  values.insert(cxx14::make_pair(3, 30));
  const cxx14::map<int, int>& const_values = values;
  EXPECT_EQ(10, values.at(1));
  EXPECT_EQ(30, const_values.at(3));
  EXPECT_THROW(values.at(2), std::out_of_range);
  EXPECT_THROW(const_values.at(2), std::out_of_range);
  EXPECT_THROW(values.at(0), std::out_of_range);
  EXPECT_THROW(const_values.at(4), std::out_of_range);

  typedef test_alloc<cxx14::pair<const int, int>, false, false> MapAlloc;
  typedef cxx14::map<int, int, cxx14::container::less<int>, MapAlloc>
      StatefulMap;
  {
    StatefulMap source(MapAlloc(1));
    source.insert(cxx14::make_pair(1, 10));
    StatefulMap equal_target(cxx14::move(source), MapAlloc(1));
    EXPECT_EQ(10, equal_target[1]);
    EXPECT_EQ(1, equal_target.get_allocator().id());

    StatefulMap unequal_source(MapAlloc(1));
    unequal_source.insert(cxx14::make_pair(2, 20));
    StatefulMap unequal_target(cxx14::move(unequal_source), MapAlloc(3));
    EXPECT_EQ(20, unequal_target[2]);
    EXPECT_EQ(3, unequal_target.get_allocator().id());
  }

  typedef test_alloc<cxx14::pair<const int, int>, false, false>
      MultiMapAlloc;
  typedef cxx14::multimap<int, int, cxx14::container::less<int>,
                          MultiMapAlloc> StatefulMultiMap;
  {
    StatefulMultiMap source(MultiMapAlloc(1));
    source.insert(cxx14::make_pair(1, 10));
    StatefulMultiMap equal_target(cxx14::move(source), MultiMapAlloc(1));
    EXPECT_EQ(10, equal_target.begin()->second);
    StatefulMultiMap unequal_source(MultiMapAlloc(1));
    unequal_source.insert(cxx14::make_pair(2, 20));
    StatefulMultiMap unequal_target(cxx14::move(unequal_source),
                                    MultiMapAlloc(3));
    EXPECT_EQ(20, unequal_target.begin()->second);
    EXPECT_EQ(3, unequal_target.get_allocator().id());
  }

  typedef test_alloc<int, false, false> SetAlloc;
  typedef cxx14::multiset<int, cxx14::container::less<int>, SetAlloc>
      StatefulMultiSet;
  {
    StatefulMultiSet source(SetAlloc(1));
    source.insert(5);
    StatefulMultiSet equal_target(cxx14::move(source), SetAlloc(1));
    EXPECT_EQ(5, *equal_target.begin());
    StatefulMultiSet unequal_source(SetAlloc(1));
    unequal_source.insert(6);
    StatefulMultiSet unequal_target(cxx14::move(unequal_source),
                                    SetAlloc(3));
    EXPECT_EQ(6, *unequal_target.begin());
    EXPECT_EQ(3, unequal_target.get_allocator().id());
  }
}

void check_vector_bool_and_bounded_edges()
{
  cxx14::vector<bool> bits;
  bits.push_back(true);
  bits.push_back(false);
  bits.push_back(true);
  EXPECT_FALSE(bits[0] < bits[1]);
  EXPECT_TRUE(bits[1] < bits[0]);
  EXPECT_TRUE(bits[1] < bits[2]);
  EXPECT_FALSE(bits[0] < bits[2]);

  typedef test_alloc<bool, false, false> BoolAlloc;
  typedef cxx14::vector<bool, BoolAlloc> BoolVector;
  {
    BoolVector target(BoolAlloc(1));
    target.push_back(true);
    BoolVector source(BoolAlloc(2));
    source.push_back(false);
    source.push_back(true);
    target = cxx14::move(source);
    EXPECT_EQ(2u, target.size());
    EXPECT_FALSE(static_cast<bool>(target[0]));
    EXPECT_TRUE(static_cast<bool>(target[1]));
    EXPECT_EQ(1, target.get_allocator().id());
  }

  typedef bounded_alloc<int, 10> SmallIntAlloc;
  typedef cxx14::vector<int, SmallIntAlloc> SmallIntVector;
  SmallIntVector values;
  for (int i = 0; i < 6; ++i) values.push_back(i);
  values.insert(values.begin() + 2, 4, 9);
  EXPECT_EQ(10u, values.size());
  EXPECT_EQ(9, values[2]);
  EXPECT_EQ(5, values[9]);

  typedef bounded_alloc<bool, 3> SmallBoolAlloc;
  typedef cxx14::vector<bool, SmallBoolAlloc> SmallBoolVector;
  SmallBoolVector flags;
  for (int i = 0; i < 100; ++i) flags.push_back((i & 1) == 0);
  flags.insert(flags.begin() + 2, 29, true);
  EXPECT_EQ(129u, flags.size());
  EXPECT_TRUE(static_cast<bool>(flags[2]));
  EXPECT_FALSE(static_cast<bool>(flags[32]));
}

void check_vector_tag_assign_and_emplace_throw_edges()
{
  cxx14::vector<int> values;
  values.push_back(1);
  values.push_back(3);
  values.reserve(4);
  int inserted = 2;
  values.insert(values.begin() + 1, cxx14::tag<int>(inserted));
  EXPECT_EQ(3u, values.size());
  EXPECT_EQ(2, values[1]);

  typedef cxx14::vector<throwing_tag_value> ThrowingVector;
  throwing_tag_value::armed() = false;
  throwing_tag_value::live() = 0;
  {
    ThrowingVector source;
    source.push_back(throwing_tag_value(1));
    source.push_back(throwing_tag_value(2));
    ThrowingVector target;
    target.push_back(throwing_tag_value(9));
    target.reserve(4);
    throwing_tag_value::armed() = true;
    throwing_tag_value inserted_value(3);
    EXPECT_THROW(target.insert(target.begin(),
                               cxx14::tag<throwing_tag_value>(inserted_value)),
                 std::runtime_error);
    throwing_tag_value::armed() = false;

    ThrowingVector emplace_target;
    emplace_target.push_back(throwing_tag_value(4));
    emplace_target.push_back(throwing_tag_value(5));
    emplace_target.reserve(4);
    throwing_tag_value::armed() = true;
    EXPECT_THROW(emplace_target.emplace(emplace_target.begin(), 6),
                 std::runtime_error);
    throwing_tag_value::armed() = false;
  }
  EXPECT_EQ(0, throwing_tag_value::live());
}

}

TEST(ContainerAllocatorEdgeContract, ForwardListAndListAllocatorPaths)
{
  check_forward_list_tag_assignment();
  check_list_tag_assignment();
}

TEST(ContainerAllocatorEdgeContract, ListMergeAndSpliceEdges)
{
  check_list_merge_and_splice_edges();
}

TEST(ContainerAllocatorEdgeContract, AssociativeAtAndTagMoveEdges)
{
  check_associative_edges();
}

TEST(ContainerAllocatorEdgeContract, VectorBoolBoundedAndThrowEdges)
{
  check_vector_bool_and_bounded_edges();
  check_vector_tag_assign_and_emplace_throw_edges();
}
