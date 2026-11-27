// ===========================================================================
// src/tests/shared_ptr_bug_void_raw_test.cpp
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
//           -I src/include src/tests/shared_ptr_bug_void_raw_test.cpp -o /tmp/t
// ===========================================================================

#include <cstdio>

#include <cxx14/smart_ptr/smart_ptr.hpp>

static int g_checks = 0;
static int g_failures = 0;

static void
check_impl(bool __ok, const char *__what, int __line)
{
  ++g_checks;
  if (!__ok)
    {
      ++g_failures;
      std::printf("FAIL line %d: %s\n", __line, __what);
    }
}

#define CHECK(expr) check_impl((expr), #expr, __LINE__)

struct A
{
  int v;
  A() : v(3) {}
  ~A() {}
};

static void
test_void_from_nonvoid_raw()
{
  // 非 void 源指针 → shared_ptr<void>：合法（控制块知道 delete int）
  {
    cxx14::shared_ptr<void> p(new int(7));
    CHECK(p.get() != 0);
    CHECK(p.use_count() == 1);
  }
  // 空 int*：指针值为空但仍构造控制块（与非 void 的 shared_ptr<int> 语义
  // 一致：use_count==1，get()==0；只有 shared_ptr<T>() 才是 use_count==0）。
  {
    cxx14::shared_ptr<void> p((int *)0);
    CHECK(p.get() == 0);
    CHECK(p.use_count() == 1);
  }
  // const int* → shared_ptr<const void>
  {
    cxx14::shared_ptr<const void> p((const int *)0);
    CHECK(p.get() == 0);
  }
}

static void
test_void_from_conversion_and_alias()
{
  // shared_ptr<int> → shared_ptr<void>（转换构造）
  {
    cxx14::shared_ptr<int> pi = cxx14::make_shared<int>(11);
    cxx14::shared_ptr<void> pv = pi;
    CHECK(pv.get() == pi.get());
    CHECK(pv.use_count() == 2);
  }
  // shared_ptr<A> → shared_ptr<void> + weak_ptr<void>
  {
    cxx14::shared_ptr<A> pa = cxx14::make_shared<A>();
    cxx14::shared_ptr<void> pv(pa);
    CHECK(pv.get() == pa.get());
    cxx14::weak_ptr<void> wv(pv);
    CHECK(!wv.expired());
    CHECK(wv.lock().get() == pv.get());
  }
  // 别名构造：元素类型 void，指针来自子对象
  {
    cxx14::shared_ptr<A> pa = cxx14::make_shared<A>();
    cxx14::shared_ptr<void> alias(pa, static_cast<void *>(pa.get()));
    CHECK(alias.get() == pa.get());
    CHECK(alias.use_count() == 2);
  }
}

static void
test_empty_void_ops()
{
  cxx14::shared_ptr<void> p;
  CHECK(p.get() == 0);
  CHECK(p.use_count() == 0);
  p.reset();
  CHECK(!p);

  cxx14::shared_ptr<void> q(new int(1));
  p.swap(q);
  CHECK(p.get() != 0);
  CHECK(q.get() == 0);
  p.reset();
  CHECK(p.get() == 0);
}

int
main()
{
  test_void_from_nonvoid_raw();
  test_void_from_conversion_and_alias();
  test_empty_void_ops();

  std::printf("shared_ptr_bug_void_raw_test: %d checks, %d failures\n",
              g_checks,
              g_failures);
  return g_failures == 0 ? 0 : 1;
}
