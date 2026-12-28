// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <new>

namespace
{

struct Ledger
{
  enum
  {
    max_ids = 512
  };

  static long* allocated()
  {
    static long values[max_ids] = {0};
    return values;
  }
  static long* freed()
  {
    static long values[max_ids] = {0};
    return values;
  }

  static void reset()
  {
    for (int i = 0; i < max_ids; ++i)
      {
        allocated()[i] = 0;
        freed()[i] = 0;
      }
  }

  static bool balanced()
  {
    for (int i = 0; i < max_ids; ++i)
      {
        if (allocated()[i] != freed()[i])
          return false;
      }
    return true;
  }
};

template <typename T, bool Propagate>
class LedgerAlloc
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
    typedef LedgerAlloc<U, Propagate> other;
  };

  LedgerAlloc() : _M_id(0) {}
  explicit LedgerAlloc(int id) : _M_id(id) {}
  template <typename U>
  LedgerAlloc(const LedgerAlloc<U, Propagate>& other) : _M_id(other.id())
  {
  }

  typedef cxx14::integral_constant<bool, Propagate>
      propagate_on_container_copy_assignment;
  typedef cxx14::false_type propagate_on_container_move_assignment;
  typedef cxx14::false_type propagate_on_container_swap;

  pointer allocate(size_type n, const void* = 0)
  {
    Ledger::allocated()[_M_id] += static_cast<long>(n * sizeof(T));
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }

  void deallocate(pointer p, size_type n)
  {
    Ledger::freed()[_M_id] += static_cast<long>(n * sizeof(T));
    ::operator delete(static_cast<void*>(p));
  }

  size_type max_size() const
  {
    return static_cast<size_type>(-1) / sizeof(T);
  }

  int id() const { return _M_id; }

private:
  int _M_id;
};

template <typename T, typename U, bool Propagate>
inline bool operator==(const LedgerAlloc<T, Propagate>& lhs,
                       const LedgerAlloc<U, Propagate>& rhs)
{
  return lhs.id() == rhs.id();
}

template <typename T, typename U, bool Propagate>
inline bool operator!=(const LedgerAlloc<T, Propagate>& lhs,
                       const LedgerAlloc<U, Propagate>& rhs)
{
  return !(lhs == rhs);
}

template <typename Container>
inline std::size_t element_count(const Container& values)
{
  std::size_t count = 0;
  for (typename Container::const_iterator it = values.begin();
       it != values.end(); ++it)
    ++count;
  return count;
}

}

TEST(ContainerRegression, HuntR2A02SequenceCopyAssignmentPropagatesAllocator)
{
  Ledger::reset();
  {
    {
      typedef LedgerAlloc<int, true> Alloc;
      typedef cxx14::vector<int, Alloc> Vector;

      Vector source((Alloc(1)));
      source.push_back(11);
      source.push_back(12);
      Vector target((Alloc(2)));
      target.push_back(99);

      target = source;
      EXPECT_EQ(1, target.get_allocator().id());
      EXPECT_EQ(static_cast<std::size_t>(2), target.size());
      EXPECT_EQ(11, target[0]);
      EXPECT_EQ(12, target[1]);
      EXPECT_EQ(static_cast<std::size_t>(2), source.size());

      Vector same_source((Alloc(3)));
      same_source.push_back(31);
      Vector same_target((Alloc(3)));
      same_target.push_back(32);
      same_target = same_source;
      EXPECT_EQ(3, same_target.get_allocator().id());
      EXPECT_EQ(static_cast<std::size_t>(1), same_target.size());
      EXPECT_EQ(31, same_target[0]);

      Vector empty_target((Alloc(16)));
      empty_target = source;
      EXPECT_EQ(1, empty_target.get_allocator().id());
      EXPECT_EQ(static_cast<std::size_t>(2), empty_target.size());
      EXPECT_EQ(11, empty_target[0]);
      EXPECT_EQ(12, empty_target[1]);
    }

    {
      typedef LedgerAlloc<bool, true> Alloc;
      typedef cxx14::vector<bool, Alloc> BoolVector;

      BoolVector source((Alloc(4)));
      source.push_back(true);
      source.push_back(false);
      BoolVector target((Alloc(5)));
      target.push_back(true);

      target = source;
      EXPECT_EQ(4, target.get_allocator().id());
      EXPECT_EQ(static_cast<std::size_t>(2), target.size());
      EXPECT_TRUE(target[0]);
      EXPECT_FALSE(target[1]);
    }

    {
      typedef LedgerAlloc<int, true> Alloc;
      typedef cxx14::deque<int, Alloc> Deque;

      Deque source((Alloc(6)));
      source.push_back(61);
      source.push_back(62);
      Deque target((Alloc(7)));
      target.push_back(70);

      target = source;
      EXPECT_EQ(6, target.get_allocator().id());
      EXPECT_EQ(static_cast<std::size_t>(2), target.size());
      EXPECT_EQ(61, target[0]);
      EXPECT_EQ(62, target[1]);
    }

    {
      typedef LedgerAlloc<int, true> Alloc;
      typedef cxx14::list<int, Alloc> List;

      List source((Alloc(8)));
      source.push_back(81);
      source.push_back(82);
      List target((Alloc(9)));
      target.push_back(90);

      target = source;
      EXPECT_EQ(8, target.get_allocator().id());
      EXPECT_EQ(static_cast<std::size_t>(2), target.size());
      EXPECT_EQ(81, *target.begin());
      EXPECT_EQ(82, *(++target.begin()));
    }

    {
      typedef LedgerAlloc<int, true> Alloc;
      typedef cxx14::forward_list<int, Alloc> ForwardList;

      ForwardList source((Alloc(10)));
      source.push_front(102);
      source.push_front(101);
      ForwardList target((Alloc(11)));
      target.push_front(110);

      target = source;
      EXPECT_EQ(10, target.get_allocator().id());
      EXPECT_EQ(static_cast<std::size_t>(2), element_count(target));
      EXPECT_EQ(101, *target.begin());
      EXPECT_EQ(102, *(++target.begin()));
    }

    {
      typedef LedgerAlloc<int, false> Alloc;
      typedef cxx14::vector<int, Alloc> Vector;
      typedef cxx14::list<int, Alloc> List;

      Vector vector_source((Alloc(12)));
      vector_source.push_back(120);
      Vector vector_target((Alloc(13)));
      vector_target.push_back(130);
      vector_target = vector_source;
      EXPECT_EQ(13, vector_target.get_allocator().id());
      EXPECT_EQ(static_cast<std::size_t>(1), vector_target.size());
      EXPECT_EQ(120, vector_target[0]);

      List list_source((Alloc(14)));
      list_source.push_back(140);
      List list_target((Alloc(15)));
      list_target.push_back(150);
      list_target = list_source;
      EXPECT_EQ(15, list_target.get_allocator().id());
      EXPECT_EQ(static_cast<std::size_t>(1), list_target.size());
      EXPECT_EQ(140, *list_target.begin());
    }
  }
  EXPECT_TRUE(Ledger::balanced());
}
