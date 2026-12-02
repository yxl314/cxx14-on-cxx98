// ===========================================================================
// src/tests/move_optim_test.cpp —— 移动载体“零额外堆分配”优化回归测试
//
// 背景：早期 rvalue<T> 载体持有“堆上的 T 对象”，make_unique 会分配两次
// （T 本体 + 载体的堆壳）；优化后载体把 T 就地存在自身存储里：
//   * make_unique/工厂返回：只分配 T 本体（1 次）；
//   * 从 move(x) 构造载体（存包装）：0 次额外分配（纯转移）；
//   * 载体经函数按值返回：不产生额外分配（载体拷贝 = 转移）。
//
// 本测试通过替换全局 operator new/delete 计数来验证上述不变量。
//
// 计数健壮性（缺陷 F2）：C++14 起标准允许实现省略 new 表达式对可替换分配函数
// 的调用（N3664；GCC 在 -O1/-Os 等档位会对“成对且结果可分析”的 new/delete
// 做分配消除）。若把计数用的 new/delete 直接写在本 TU 的可内联代码里，优化器
// 可能把分配整对消掉，导致“计数为 0”的假失败——这是测试脆弱性，不是库缺陷。
// 修复：所有“被计数的分配/释放”都经过本 TU 的 noinline 辅助函数（指针跨函数
// 逃逸，优化器无法证明可消除），并加编译器屏障。测试语义不变（仍验证
// make_unique 1 次 / 工厂 1 次 / 存包装 0 次 / release 1 次），在
// -O0/-O1/-O2/-O3/-Os 下都稳定。
// ===========================================================================

#include <gtest/gtest.h>
#include <cxx14/cxx14.hpp>

#include <cstdio>
#include <cstdlib>
#include <cstddef>
#include <new>

namespace
{

long g_allocs = 0;
long g_frees = 0;
int g_checks = 0;
int g_failures = 0;

void
check(bool ok, const char *what)
{
  EXPECT_TRUE(ok) << what;
  ++g_checks;
  if (!ok)
    {
      ++g_failures;
      std::printf("FAIL: %s\n", what);
    }
}

struct Widget
{
  explicit Widget(int v) : value(v) {}
  ~Widget() {}
  int value;
};

// 计数健壮性：noinline + 指针跨函数逃逸，阻止编译器做“成对 new/delete 消除”。
#if defined(__GNUC__) || defined(__clang__)
#define MOVE_OPT_NOINLINE __attribute__((noinline))
#if defined(__GNUC__)
#define MOVE_OPT_BARRIER() __asm__ __volatile__("" ::: "memory")
#else
#define MOVE_OPT_BARRIER() __asm__ __volatile__("" ::: "memory")
#endif
#else
#define MOVE_OPT_NOINLINE
#define MOVE_OPT_BARRIER()                                                     \
  do                                                                           \
    {                                                                          \
    }                                                                          \
  while (0)
#endif

MOVE_OPT_NOINLINE Widget *
new_widget(int v)
{
  return new Widget(v);
}

MOVE_OPT_NOINLINE void
delete_widget(Widget *p)
{
  delete p;
}

// C++98 下按值返回 unique_ptr 要求可访问拷贝构造（move-only 类型不行），
// 因此辅助函数返回 rvalue 载体，调用方直接初始化
// unique_ptr（转移，零额外分配）。
MOVE_OPT_NOINLINE cxx14::rvalue<cxx14::unique_ptr<Widget> >
make_unique_carrier(int v)
{
  return cxx14::make_unique<Widget>(v);
}

// 工厂按值返回载体：分配发生在 noinline 边界之内，调用方无法把返回的
// unique_ptr 生命周期与分配配对消掉。
MOVE_OPT_NOINLINE cxx14::rvalue<cxx14::unique_ptr<Widget> >
factory()
{
  return cxx14::make_unique<Widget>(8);
}

// release 的“搬回堆”分配发生在库模板内；让它跨 noinline 边界返回裸指针，
// 保证该分配必须真实发生（N3664 允许的实现自由在跨不透明函数边界时失效）。
MOVE_OPT_NOINLINE Widget *
release_carrier(cxx14::rvalue<Widget> &r)
{
  return r.release();
}

} // namespace

// 全局替换 new/delete：只计数，不做其它事。
void *
operator new(std::size_t n) throw(std::bad_alloc)
{
  ++g_allocs;
  return std::malloc(n);
}

void
operator delete(void *p) throw()
{
  if (p)
    ++g_frees;
  std::free(p);
}


TEST(MoveOptim, main_cases)
{

  // GoogleTest 框架在用例开始前已有常驻分配（UnitTest 单例等），不属于本用例的
  // 分配账；从 0 起算，保持迁移前“静态计数器从 0 开始”的原始语义。
  g_allocs = 0;
  g_frees = 0;

  // 1) make_unique：应只分配 Widget 本体（1 次）
  {
    MOVE_OPT_BARRIER();
    long before = g_allocs;
    cxx14::unique_ptr<Widget> p(make_unique_carrier(7));
    MOVE_OPT_BARRIER();
    check(p->value == 7, "make_unique 对象值正确");
    check(g_allocs - before == 1, "make_unique 只做 1 次堆分配（无载体堆壳）");
  }

  // 2) 工厂按值返回载体：仍只分配 Widget 本体（1 次）
  {
    MOVE_OPT_BARRIER();
    long before = g_allocs;
    cxx14::unique_ptr<Widget> p(factory());
    MOVE_OPT_BARRIER();
    check(p->value == 8, "工厂返回载体后对象值正确");
    check(g_allocs - before == 1, "工厂返回不产生额外载体分配");
  }

  // 3) 存包装 rvalue<T> r = cxx14::move(x)：0 次额外分配（纯转移）
  {
    cxx14::unique_ptr<Widget> q(new_widget(9));
    MOVE_OPT_BARRIER();
    long before = g_allocs;
    cxx14::rvalue<cxx14::unique_ptr<Widget> > r = cxx14::move(q);
    cxx14::unique_ptr<Widget> p(r);
    MOVE_OPT_BARRIER();
    check(p->value == 9, "存包装后对象值正确");
    check(q.get() == 0, "存包装后源 unique_ptr 为空");
    check(g_allocs - before == 0, "存包装形态零额外堆分配");
  }

  // 4) 载体 release()：内容搬回堆（1 次分配），由调用方释放
  {
    cxx14::rvalue<Widget> r(new_widget(10));
    MOVE_OPT_BARRIER();
    long before = g_allocs;
    Widget *raw = release_carrier(r);
    MOVE_OPT_BARRIER();
    check(g_allocs - before == 1, "release 只分配搬回堆的那 1 次");
    check(raw != 0 && raw->value == 10, "release 返回对象内容正确");
    check(r.empty(), "release 后载体为空");
    delete_widget(raw);
  }

  // 5) 全部释放：分配/释放次数配平
  std::printf(
    "move_optim_test: %d checks, %d failures (allocs=%ld frees=%ld)\n",
    g_checks,
    g_failures,
    g_allocs,
    g_frees);
  check(g_allocs == g_frees, "分配与释放次数配平（无泄漏）");
  EXPECT_EQ(g_failures, 0);

}

