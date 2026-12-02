// ===========================================================================
// src/tests/move_bug_random_test.cpp —— 随机操作序列不变量测试
//
// 目的：用“随机动作序列 + 全局不变量”长时间施压 tag/rvalue/move/swap/
// exchange/拷贝/析构 的组合，抓单点用例覆盖不到的生命周期/资源账 bug。
//
// 被操作类型 Tracked：
//   * 自注册表：构造时登记 this，析构时注销。若对同一对象二次析构（double
//     destroy / 双 free 的前兆），登记表会当场发现并报错；
//   * live 计数 + 全局 operator new/delete 计数：会话尾部必须 live==0、
//     allocs==frees；
//   * 所有成员函数都容忍“已搬空（p==0）”的 moved-from 状态。
//
// 随机动作（12 个）：
//   建对象 / 拷贝构造 / 标签移动构造 / 删除对象 / 拷贝赋值 / 标签移动赋值 /
//   交换两个对象 / 从对象构造载体 / 消费载体（tag 借用）/ 载体 release /
//   删除载体 / exchange（copy 入口）/ exchange（tag 入口）/ 载体间转移赋值 /
//   载体 swap / 自交换 / tag 双消费。
//
// 规模：8 个种子 × 3000 步 = 24000 次随机操作（可用环境变量调整）。
// 通过标准：全部不变量通过、最终 live==0、allocs==frees；在 ASAN/UBSAN 与
// valgrind 下同样必须干净。
// ===========================================================================

#include <gtest/gtest.h>
#include <cxx14/move/move.hpp>

#include <cstdio>
#include <cstdlib>
#include <cstddef>
#include <new>

/* ── GCC 11+ -Wmismatched-new-delete 误报规避（只作用于本测试的统计脚手架）──
 *
 * 本测试替换全局 operator new/delete 统计分配/释放次数：new -> std::malloc、
 * delete -> std::free，配对正确。但 GCC 11 起被 -Wall 启用的
 * -Wmismatched-new-delete 在 -O2 内联后只把 new 一侧追到 std::malloc，却没有把
 * delete 一侧追到 std::free，于是在库头的 delete 处误报“释放函数与分配函数不
 * 匹配”（本机 g++15.2 实测 23 处，最小复现可 100% 复现）。这是编译器误报；
 * 给两侧 wrapper 标 noinline 让跨过程分析看不到 malloc/free 来源即可消除，
 * 计数与配对语义完全不变（与 move_optim_test.cpp 的 MOVE_OPT_NOINLINE 同法）。
 * 详见 docs/cxx14兼容说明.md。 */
#if defined(__GNUC__) || defined(__clang__)
#define CXX14_TEST_ALLOC_NOINLINE __attribute__((noinline))
#else
#define CXX14_TEST_ALLOC_NOINLINE
#endif

namespace
{

long g_allocs = 0;
long g_frees = 0;
int g_failures = 0;
long g_steps = 0;

// ---------------------------------------------------------------------------
// 被操作类型（带析构登记表，抓双析构）
// ---------------------------------------------------------------------------
struct Tracked
{
  static long live;
  static void *reg[256];
  static int reg_used;

  int *p;
  int tag;

  static int
  reg_find(void *q)
  {
    for (int i = 0; i < 256; ++i)
      {
        if (reg[i] == q)
          return i;
      }
    return -1;
  }
  static int
  reg_free_slot()
  {
    for (int i = 0; i < 256; ++i)
      {
        if (reg[i] == 0)
          return i;
      }
    return -1;
  }
  static void
  reg_add(void *q)
  {
    int i = reg_free_slot();
    if (i < 0)
      {
        ++g_failures;
        std::printf("FAIL: registry overflow\n");
        return;
      }
    reg[i] = q;
    ++reg_used;
  }
  static void
  reg_del(void *q)
  {
    int i = reg_find(q);
    if (i < 0)
      {
        ++g_failures;
        std::printf("FAIL: double destroy of %p\n", q);
        return;
      }
    reg[i] = 0;
    --reg_used;
  }

  explicit Tracked(int v) : p(new int(v)), tag(v + 1)
  {
    ++live;
    reg_add(this);
  }
  Tracked(const Tracked &o) : p(o.p ? new int(*o.p) : 0), tag(o.tag)
  {
    ++live;
    reg_add(this);
  }
  Tracked(const cxx14::tag<Tracked> &o) : p(o.get().p), tag(o.get().tag)
  {
    o.get().p = 0;
    ++live;
    reg_add(this);
  }
  Tracked &
  operator=(const Tracked &o)
  {
    if (this != &o)
      {
        int *q = o.p ? new int(*o.p) : 0;
        delete p;
        p = q;
        tag = o.tag;
      }
    return *this;
  }
  Tracked &
  operator=(const cxx14::tag<Tracked> &o)
  {
    if (this != &o.get())
      {
        delete p;
        p = o.get().p;
        tag = o.get().tag;
        o.get().p = 0;
      }
    return *this;
  }
  ~Tracked()
  {
    reg_del(this);
    delete p;
    --live;
  }

  int
  value() const
  {
    return p ? *p : -1;
  }
};

long Tracked::live = 0;
void *Tracked::reg[256] = { 0 };
int Tracked::reg_used = 0;

// ---------------------------------------------------------------------------
// 随机数（固定 LCG，保证可复现）
// ---------------------------------------------------------------------------
unsigned long g_rng = 1;
unsigned long
rnd()
{
  g_rng = g_rng * 1103515245UL + 12345UL;
  return (g_rng >> 16) & 0x7fffUL;
}
int
rnd_int(int n)
{
  return (int)(rnd() % (unsigned long)n);
}

const int NSLOTS = 12;
const int NCARS = 8;

Tracked *slots[NSLOTS] = { 0 };
typedef cxx14::rvalue<Tracked> Carrier;
Carrier *cars[NCARS] = { 0 };

int
pick_slot()
{
  int idx[NSLOTS];
  int n = 0;
  for (int i = 0; i < NSLOTS; ++i)
    {
      if (slots[i])
        idx[n++] = i;
    }
  return n == 0 ? -1 : idx[rnd_int(n)];
}

int
pick_car()
{
  int idx[NCARS];
  int n = 0;
  for (int i = 0; i < NCARS; ++i)
    {
      if (cars[i])
        idx[n++] = i;
    }
  return n == 0 ? -1 : idx[rnd_int(n)];
}

int
pick_free_slot()
{
  int idx[NSLOTS];
  int n = 0;
  for (int i = 0; i < NSLOTS; ++i)
    {
      if (!slots[i])
        idx[n++] = i;
    }
  return n == 0 ? -1 : idx[rnd_int(n)];
}

int
pick_free_car()
{
  for (int t = 0; t < 32; ++t)
    {
      int i = rnd_int(NCARS);
      if (!cars[i])
        return i;
    }
  return -1;
}

void
check_invariants()
{
  EXPECT_TRUE(Tracked::live == Tracked::reg_used)
    << "live != registered at step " << g_steps;
  if (Tracked::live != Tracked::reg_used)
    {
      ++g_failures;
      std::printf("FAIL: live(%ld) != registered(%d) at step %ld\n",
                  Tracked::live,
                  Tracked::reg_used,
                  g_steps);
    }
  EXPECT_TRUE(g_allocs - g_frees >= 0)
    << "negative alloc balance at step " << g_steps;
  if (g_allocs - g_frees < 0)
    {
      ++g_failures;
      std::printf("FAIL: negative alloc balance at step %ld\n", g_steps);
    }
}

// 随机动作；返回 false 表示本步无可执行动作（重抽即可）。
bool
do_step()
{
  int op = rnd_int(16);
  int a = pick_slot();
  int b = pick_slot();
  int f = pick_free_slot();

  switch (op)
    {
    case 0: // 新建对象
      if (f >= 0)
        {
          slots[f] = new Tracked(rnd_int(1000));
        }
      return f >= 0;
    case 1: // 拷贝构造
      if (a >= 0 && f >= 0)
        {
          slots[f] = new Tracked(*slots[a]);
        }
      return a >= 0 && f >= 0;
    case 2: // 标签移动构造（源变 moved-from 空壳）
      if (a >= 0 && f >= 0)
        {
          slots[f] = new Tracked(cxx14::move(*slots[a]));
        }
      return a >= 0 && f >= 0;
    case 3: // 删除对象
      if (a >= 0)
        {
          delete slots[a];
          slots[a] = 0;
        }
      return a >= 0;
    case 4: // 拷贝赋值
      if (a >= 0 && b >= 0 && a != b)
        {
          *slots[a] = *slots[b];
        }
      return a >= 0 && b >= 0 && a != b;
    case 5: // 标签移动赋值
      if (a >= 0 && b >= 0 && a != b)
        {
          *slots[a] = cxx14::move(*slots[b]);
        }
      return a >= 0 && b >= 0 && a != b;
    case 6: // 对象 swap（含自交换）
      if (a >= 0 && b >= 0)
        {
          cxx14::swap(*slots[a], *slots[b]);
        }
      return a >= 0 && b >= 0;
    case 7: // 从对象构造载体（窃取；对象留下 moved-from 空壳）
      {
        if (a >= 0)
          {
            int ci = pick_free_car();
            if (ci >= 0)
              {
                cars[ci] = new Carrier(*slots[a]);
                return true;
              }
          }
        return false;
      }
    case 8: // 消费载体（tag 借用）到空槽
      {
        int ci = pick_car();
        if (ci >= 0 && f >= 0 && !cars[ci]->empty())
          {
            slots[f] = new Tracked(*cars[ci]);
            return true;
          }
        return false;
      }
    case 9: // 载体 release 到空槽
      {
        int ci = pick_car();
        if (ci >= 0 && f >= 0)
          {
            Tracked *raw = cars[ci]->release();
            if (raw)
              {
                slots[f] = raw;
                delete cars[ci];
                cars[ci] = 0;
                return true;
              }
          }
        return false;
      }
    case 10: // 删除载体（内部对象随析构回收）
      {
        int ci = pick_car();
        if (ci >= 0)
          {
            delete cars[ci];
            cars[ci] = 0;
          }
        return ci >= 0;
      }
    case 11: // exchange copy 入口：旧值拷到临时对象，新值拷赋值
      {
        if (a >= 0 && b >= 0 && a != b)
          {
            Tracked tmp(cxx14::exchange(*slots[a], *slots[b]));
            (void)tmp.value();
          }
        return a >= 0 && b >= 0 && a != b;
      }
    case 12: // exchange tag 入口：旧值进载体
      {
        if (a >= 0 && b >= 0 && a != b)
          {
            int ci = pick_free_car();
            if (ci >= 0)
              {
                cars[ci] = new Carrier(
                  cxx14::exchange(*slots[a], cxx14::move(*slots[b])));
                return true;
              }
          }
        return false;
      }
    case 13: // 载体间转移赋值（空/满组合）
      {
        int c1 = pick_car();
        int c2 = pick_car();
        if (c1 >= 0 && c2 >= 0 && c1 != c2)
          {
            *cars[c1] = *cars[c2];
          }
        return c1 >= 0 && c2 >= 0 && c1 != c2;
      }
    case 14: // 载体 swap（含满/空）
      {
        int c1 = pick_car();
        int c2 = pick_car();
        if (c1 >= 0 && c2 >= 0)
          {
            cxx14::swap(*cars[c1], *cars[c2]);
          }
        return c1 >= 0 && c2 >= 0;
      }
    case 15: // tag 双消费：第一次拿值，第二次拿 moved-from 值
      {
        if (a >= 0 && f >= 0)
          {
            cxx14::tag<Tracked> t = cxx14::move(*slots[a]);
            slots[f] = new Tracked(t);
            int f2 = pick_free_slot();
            if (f2 >= 0)
              {
                slots[f2] = new Tracked(t);
              }
          }
        return a >= 0 && f >= 0;
      }
    default:
      return false;
    }
}

} // namespace

CXX14_TEST_ALLOC_NOINLINE void *
operator new(std::size_t n) throw(std::bad_alloc)
{
  ++g_allocs;
  return std::malloc(n);
}

CXX14_TEST_ALLOC_NOINLINE void
operator delete(void *p) throw()
{
  if (p)
    {
      ++g_frees;
    }
  std::free(p);
}


TEST(MoveBugRandom, main_cases)
{

  // GoogleTest 框架在用例开始前已有常驻分配（UnitTest 单例等），不属于本用例的
  // 分配账；从 0 起算，保持迁移前“静态计数器从 0 开始”的原始语义。
  g_allocs = 0;
  g_frees = 0;

  unsigned long total_ops = 0;
  int seeds = 8;
  int steps = 3000;
  // 便于在 valgrind 等慢速工具下缩短序列（默认 8x3000=24000 步）。
  const char *env_steps = std::getenv("MOVE_RANDOM_STEPS");
  if (env_steps != 0)
    {
      steps = std::atoi(env_steps);
      if (steps <= 0)
        steps = 3000;
    }
  const char *env_seeds = std::getenv("MOVE_RANDOM_SEEDS");
  if (env_seeds != 0)
    {
      seeds = std::atoi(env_seeds);
      if (seeds <= 0)
        seeds = 8;
    }

  for (int s = 1; s <= seeds; ++s)
    {
      g_rng = (unsigned long)s * 2654435761UL + 1UL;
      for (int i = 0; i < steps; ++i)
        {
          ++g_steps;
          int tries = 0;
          bool done = false;
          while (!done && tries < 8)
            {
              done = do_step();
              ++tries;
            }
          if (!done)
            {
              // 池全满/全空导致本步无动作：强制清理一个对象继续。
              int a = pick_slot();
              if (a >= 0)
                {
                  delete slots[a];
                  slots[a] = 0;
                }
              else
                {
                  int ci = pick_car();
                  if (ci >= 0)
                    {
                      delete cars[ci];
                      cars[ci] = 0;
                    }
                }
            }
          ++total_ops;
          check_invariants();
          if (g_failures > 0)
            {
              std::printf("abort at seed %d step %d\n", s, i);
              break;
            }
        }
      if (g_failures > 0)
        break;
    }

  // 收尾：销毁所有对象/载体，检查不变量归零。
  for (int i = 0; i < NSLOTS; ++i)
    {
      delete slots[i];
      slots[i] = 0;
    }
  for (int i = 0; i < NCARS; ++i)
    {
      delete cars[i];
      cars[i] = 0;
    }

  if (Tracked::live != 0)
    {
      ++g_failures;
      std::printf("FAIL: live=%ld at end\n", Tracked::live);
    }
  if (Tracked::reg_used != 0)
    {
      ++g_failures;
      std::printf("FAIL: reg_used=%d at end\n", Tracked::reg_used);
    }
  if (g_allocs != g_frees)
    {
      ++g_failures;
      std::printf("FAIL: allocs=%ld frees=%ld at end\n", g_allocs, g_frees);
    }

  EXPECT_EQ(g_failures, 0);

  std::printf(
    "move_bug_random_test: %ld ops (%d seeds x %d steps), invariants OK "
    "(allocs=%ld frees=%ld)\n",
    total_ops,
    seeds,
    steps,
    g_allocs,
    g_frees);

}

