// ===========================================================================
// src/tests/unit/smart_ptr/unique_ptr_bug_gcc_adapted_test.cpp
//
// 把 GCC 6.4 原生测试集中因“测试源码用 C++11 语法/设施”被运行器跳过的
// 但语义本身在 C++98 可表达的 unique_ptr 用例，改写成纯 C++98 回归测试
// （对应 src/third_party/gcc-6.4/testsuite/20_util/unique_ptr/）：
//
//   1) comparison/dr1401.cc     —— 与 nullptr 的六个比较运算符（单对象/数组）
//   2) hash/1.cc                —— cxx14::hash<unique_ptr> 与 hash<pointer>
//   一致 3) assign/48635.cc          ——
//   引用形删除器移动赋值走“拷贝赋值”而非移动赋值 4)
//   requirements/pointer_type.cc / pointer_type_array.cc
//                               —— pointer 成员类型（含 D::pointer）静态检查
//                                  （类花式指针的可用性另见
//                                    unique_ptr_bug_fancy_pointer_test.cpp）
//
// 这些用例只有 std::/C++11 语法差异（std::nullptr_t、std::move、std::hash、
// = default、静态断言形式），不含 C++11 语义本身，故可在 cxx14 上等价表达。
//
// 编译（C++98，三端 0 警告）：
//   g++ -std=c++98 -Wall -Wextra -pedantic -Werror -I src/include <本文件>
// ===========================================================================

#include <gtest/gtest.h>
#include <cstddef>
#include <cstdio>

#include <cxx14/smart_ptr/smart_ptr.hpp>

// 宿主的 C++98/C++03 模式可能把 nullptr 定义成宏（libc++ 的 <__config>），
// 此时 `cxx14::nullptr` 令牌无法拼写；本库同时提供宏安全的 cxx14::null_ptr。
// 测试里统一用 CXX14_TEST_NULLPTR 代表“当前可用”的 nullptr 替身对象。
#if defined(nullptr) || defined(_MSC_VER)
/* nullptr 已是宿主宏（libc++ C++98 会宏化）或 MSVC 原生关键字（无法拼成
 * cxx14::nullptr 成员名）时，改用宏安全等价名 cxx14::null_ptr。 */
# define CXX14_TEST_NULLPTR cxx14::null_ptr
#else
# define CXX14_TEST_NULLPTR cxx14::nullptr
#endif

namespace uptest_adapted
{

/* ───────────── 1) comparison/dr1401.cc：与 nullptr 的六个比较 ───────────── */

TEST(UniquePtrBugGccAdapted, dr1401_single)
{
  cxx14::unique_ptr<int> ptr1;
  cxx14::unique_ptr<int> ptr2;

  EXPECT_TRUE(ptr1 == ptr2);
  EXPECT_TRUE(ptr1 == CXX14_TEST_NULLPTR);
  EXPECT_TRUE(CXX14_TEST_NULLPTR == ptr1);
  EXPECT_TRUE(!(ptr1 != ptr2));
  EXPECT_TRUE(!(ptr1 != CXX14_TEST_NULLPTR));
  EXPECT_TRUE(!(CXX14_TEST_NULLPTR != ptr1));
  EXPECT_TRUE(!(ptr1 < ptr2));
  EXPECT_TRUE(!(ptr1 < CXX14_TEST_NULLPTR));
  EXPECT_TRUE(!(CXX14_TEST_NULLPTR < ptr1));
  EXPECT_TRUE(ptr1 <= ptr2);
  EXPECT_TRUE(ptr1 <= CXX14_TEST_NULLPTR);
  EXPECT_TRUE(CXX14_TEST_NULLPTR <= ptr1);
  EXPECT_TRUE(!(ptr1 > ptr2));
  EXPECT_TRUE(!(ptr1 > CXX14_TEST_NULLPTR));
  EXPECT_TRUE(!(CXX14_TEST_NULLPTR > ptr1));
  EXPECT_TRUE(ptr1 >= ptr2);
  EXPECT_TRUE(ptr1 >= CXX14_TEST_NULLPTR);
  EXPECT_TRUE(CXX14_TEST_NULLPTR >= ptr1);
}

TEST(UniquePtrBugGccAdapted, dr1401_nonnull)
{
  cxx14::unique_ptr<int> ptr1(new int(1));
  cxx14::unique_ptr<int> ptr2(new int(2));

  EXPECT_TRUE(ptr1 != ptr2);
  EXPECT_TRUE(!(ptr1 == ptr2));
  EXPECT_TRUE(ptr1 != CXX14_TEST_NULLPTR);
  EXPECT_TRUE(CXX14_TEST_NULLPTR != ptr1);
  EXPECT_TRUE(!(ptr1 == CXX14_TEST_NULLPTR));
  EXPECT_TRUE(!(CXX14_TEST_NULLPTR == ptr1));
  // 与 std::less 的全序结果一致（std::unique_ptr 的 operator< 语义）
  EXPECT_TRUE((ptr1 < ptr2) == std::less<int *>()(ptr1.get(), ptr2.get()));
  EXPECT_TRUE((ptr1 <= ptr2) == !std::less<int *>()(ptr2.get(), ptr1.get()));
  EXPECT_TRUE((ptr1 > ptr2) == std::less<int *>()(ptr2.get(), ptr1.get()));
  EXPECT_TRUE((ptr1 >= ptr2) == !std::less<int *>()(ptr1.get(), ptr2.get()));
  EXPECT_TRUE(!(ptr1 < CXX14_TEST_NULLPTR));
  EXPECT_TRUE(ptr1 > CXX14_TEST_NULLPTR);
  EXPECT_TRUE(CXX14_TEST_NULLPTR < ptr1);
  EXPECT_TRUE(ptr1 >= CXX14_TEST_NULLPTR);
  EXPECT_TRUE(CXX14_TEST_NULLPTR <= ptr1);
}

TEST(UniquePtrBugGccAdapted, dr1401_array)
{
  cxx14::unique_ptr<int[]> ptr1;
  cxx14::unique_ptr<int[]> ptr2;

  EXPECT_TRUE(ptr1 == ptr2);
  EXPECT_TRUE(ptr1 == CXX14_TEST_NULLPTR);
  EXPECT_TRUE(CXX14_TEST_NULLPTR == ptr1);
  EXPECT_TRUE(!(ptr1 != CXX14_TEST_NULLPTR));
  EXPECT_TRUE(!(ptr1 != ptr2));
  EXPECT_TRUE(ptr1 <= CXX14_TEST_NULLPTR);
  EXPECT_TRUE(!(ptr1 < CXX14_TEST_NULLPTR));

  int *raw = new int[2];
  cxx14::unique_ptr<int[]> ptr3(raw);
  EXPECT_TRUE(ptr3 != CXX14_TEST_NULLPTR);
  EXPECT_TRUE(CXX14_TEST_NULLPTR != ptr3);
  EXPECT_TRUE(ptr3 > CXX14_TEST_NULLPTR);
  EXPECT_TRUE(CXX14_TEST_NULLPTR < ptr3);
  EXPECT_TRUE(ptr3 <= ptr3);
  EXPECT_TRUE(ptr3 >= ptr3);
}

/* ───────────── 2) hash/1.cc：hash<unique_ptr> 与 hash<pointer> 一致
 * ───────────── */

struct HashT
{
  int v;
  HashT() : v(0) {}
};

TEST(UniquePtrBugGccAdapted, hash_1)
{
  cxx14::unique_ptr<HashT> u0(new HashT);
  cxx14::hash<cxx14::unique_ptr<HashT> > hu0;
  cxx14::hash<cxx14::unique_ptr<HashT>::pointer> hp0;
  EXPECT_TRUE(hu0(u0) == hp0(u0.get()));

  cxx14::unique_ptr<HashT[]> u1(new HashT[10]);
  cxx14::hash<cxx14::unique_ptr<HashT[]> > hu1;
  cxx14::hash<cxx14::unique_ptr<HashT[]>::pointer> hp1;
  EXPECT_TRUE(hu1(u1) == hp1(u1.get()));

  // 空指针：两者都对空 pointer 取哈希
  cxx14::unique_ptr<HashT> u2;
  EXPECT_TRUE(hu0(u2) == hp0(u2.get()));
}

/* ───────────── 3) assign/48635.cc：引用删除器移动赋值 = 拷贝赋值 ─────────────
 */

struct CountingDeleter
{
  static int copy_assigns;
  static int move_assigns;
  static int copies;

  int tag;

  CountingDeleter() : tag(0) {}
  explicit CountingDeleter(int __t) : tag(__t) {}
  CountingDeleter(const CountingDeleter &__o) : tag(__o.tag) { ++copies; }

  CountingDeleter &
  operator=(const CountingDeleter &__o)
  {
    ++copy_assigns;
    tag = __o.tag;
    return *this;
  }

  template <typename _Tp>
  void
  operator()(_Tp *__p) const
  {
    delete __p;
  }
};

int CountingDeleter::copy_assigns = 0;
int CountingDeleter::move_assigns = 0;
int CountingDeleter::copies = 0;

TEST(UniquePtrBugGccAdapted, 48635)
{
  CountingDeleter::copy_assigns = 0;
  CountingDeleter::move_assigns = 0;
  CountingDeleter::copies = 0;

  CountingDeleter d(7);
  {
    cxx14::unique_ptr<int, CountingDeleter &> p1(0, d);
    cxx14::unique_ptr<int, CountingDeleter &> p2(0, d);
    p2 = cxx14::move(p1); // 引用删除器：赋值 &d = &d（拷贝赋值）
    EXPECT_TRUE(CountingDeleter::copy_assigns == 1);
    EXPECT_TRUE(CountingDeleter::move_assigns == 0);
    EXPECT_TRUE(d.tag == 7);
  }

  // 数组形制同上
  CountingDeleter::copy_assigns = 0;
  {
    cxx14::unique_ptr<int[], CountingDeleter &> p1a(0, d);
    cxx14::unique_ptr<int[], CountingDeleter &> p2a(0, d);
    p2a = cxx14::move(p1a);
    EXPECT_TRUE(CountingDeleter::copy_assigns == 1);
    EXPECT_TRUE(CountingDeleter::move_assigns == 0);
  }
}

/* ───────────── 4) requirements/pointer_type[_array].cc ───────────── */

struct VoidDel
{
  void
  operator()(void *) const
  {
  }
};

struct CharPtrDel
{
  typedef char *pointer;
  void
  operator()(pointer) const
  {
  }
};

TEST(UniquePtrBugGccAdapted, pointer_type)
{
  typedef cxx14::unique_ptr<int> up;
  typedef cxx14::unique_ptr<int, VoidDel> upA;
  typedef cxx14::unique_ptr<int, CharPtrDel> upB;
  typedef cxx14::unique_ptr<int, VoidDel &> upAr;
  typedef cxx14::unique_ptr<int, CharPtrDel &> upBr;

  EXPECT_TRUE(static_cast<bool>(cxx14::is_same<up::pointer, int *>::value));
  EXPECT_TRUE(static_cast<bool>(cxx14::is_same<upA::pointer, int *>::value));
  EXPECT_TRUE(static_cast<bool>(cxx14::is_same<upB::pointer, char *>::value));
  EXPECT_TRUE(static_cast<bool>(cxx14::is_same<upAr::pointer, int *>::value));
  EXPECT_TRUE(static_cast<bool>(cxx14::is_same<upBr::pointer, char *>::value));

  typedef cxx14::unique_ptr<int[]> upa;
  typedef cxx14::unique_ptr<int[], VoidDel> upaA;
  typedef cxx14::unique_ptr<int[], CharPtrDel> upaB;
  typedef cxx14::unique_ptr<int[], VoidDel &> upaAr;
  typedef cxx14::unique_ptr<int[], CharPtrDel &> upaBr;

  EXPECT_TRUE(static_cast<bool>(cxx14::is_same<upa::pointer, int *>::value));
  EXPECT_TRUE(static_cast<bool>(cxx14::is_same<upaA::pointer, int *>::value));
  EXPECT_TRUE(static_cast<bool>(cxx14::is_same<upaB::pointer, char *>::value));
  EXPECT_TRUE(static_cast<bool>(cxx14::is_same<upaAr::pointer, int *>::value));
  EXPECT_TRUE(static_cast<bool>(cxx14::is_same<upaBr::pointer, char *>::value));
}

} // namespace uptest_adapted
