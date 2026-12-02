// ===========================================================================
// src/tests/unit/smart_ptr/shared_ptr_bug_void_raw_test.cpp
//
// 【缺陷回归 / 正向守卫】上一条负向用例 neg_shared_ptr_void_from_raw.cpp
// 要求「裸 void* 构造 shared_ptr<void>」必须编译失败；本文件守住反方向：
// 所有**合法**的 shared_ptr<void> 用法不能被新增的编译期约束误伤。
//
// 规格：GCC 6.4 bits/shared_ptr_base.h:884-886 的静态断言只约束「裸指针参数
// _Tp1 不是 void / 不是不完整类型」，不约束元素类型 _Tp 为 void：
//   * shared_ptr<void> 元素类型（_Tp=void）本身合法；
//   * 从 int*（非 void 源指针）构造 shared_ptr<void> 合法；
//   * 从 shared_ptr<int>/shared_ptr<A> 转换、别名构造、weak_ptr<void> 均合法；
//   * 空 shared_ptr<void>、reset、swap 合法。
//
// 编译：g++ -std=c++98 -Wall -Wextra -pedantic -Werror -pthread
//           -I src/include src/tests/unit/smart_ptr/shared_ptr_bug_void_raw_test.cpp -o /tmp/t
// ===========================================================================

#include <gtest/gtest.h>
#include <cstdio>

#include <cxx14/smart_ptr/smart_ptr.hpp>

struct A
{
  int v;
  A() : v(3) {}
  ~A() {}
};

TEST(SharedPtrBugVoidRaw, void_from_nonvoid_raw)
{
  // 非 void 源指针 → shared_ptr<void>：合法（控制块知道 delete int）
  {
    cxx14::shared_ptr<void> p(new int(7));
    EXPECT_TRUE(p.get() != 0);
    EXPECT_TRUE(p.use_count() == 1);
  }
  // 空 int*：指针值为空但仍构造控制块（与非 void 的 shared_ptr<int> 语义
  // 一致：use_count==1，get()==0；只有 shared_ptr<T>() 才是 use_count==0）。
  {
    cxx14::shared_ptr<void> p((int *)0);
    EXPECT_TRUE(p.get() == 0);
    EXPECT_TRUE(p.use_count() == 1);
  }
  // const int* → shared_ptr<const void>
  {
    cxx14::shared_ptr<const void> p((const int *)0);
    EXPECT_TRUE(p.get() == 0);
  }
}

TEST(SharedPtrBugVoidRaw, void_from_conversion_and_alias)
{
  // shared_ptr<int> → shared_ptr<void>（转换构造）
  {
    cxx14::shared_ptr<int> pi = cxx14::make_shared<int>(11);
    cxx14::shared_ptr<void> pv = pi;
    EXPECT_TRUE(pv.get() == pi.get());
    EXPECT_TRUE(pv.use_count() == 2);
  }
  // shared_ptr<A> → shared_ptr<void> + weak_ptr<void>
  {
    cxx14::shared_ptr<A> pa = cxx14::make_shared<A>();
    cxx14::shared_ptr<void> pv(pa);
    EXPECT_TRUE(pv.get() == pa.get());
    cxx14::weak_ptr<void> wv(pv);
    EXPECT_TRUE(!wv.expired());
    EXPECT_TRUE(wv.lock().get() == pv.get());
  }
  // 别名构造：元素类型 void，指针来自子对象
  {
    cxx14::shared_ptr<A> pa = cxx14::make_shared<A>();
    cxx14::shared_ptr<void> alias(pa, static_cast<void *>(pa.get()));
    EXPECT_TRUE(alias.get() == pa.get());
    EXPECT_TRUE(alias.use_count() == 2);
  }
}

TEST(SharedPtrBugVoidRaw, empty_void_ops)
{
  cxx14::shared_ptr<void> p;
  EXPECT_TRUE(p.get() == 0);
  EXPECT_TRUE(p.use_count() == 0);
  p.reset();
  EXPECT_TRUE(!p);

  cxx14::shared_ptr<void> q(new int(1));
  p.swap(q);
  EXPECT_TRUE(p.get() != 0);
  EXPECT_TRUE(q.get() == 0);
  p.reset();
  EXPECT_TRUE(p.get() == 0);
}
