// ===========================================================================
// smart_ptr_exception_paths_test.cpp
//
// shared_ptr/unique_ptr 的**异常安全路径**黑盒测试（只经模块聚合头）：
//   1. 控制块分配失败：`shared_ptr<T>(new T)` 的 new 抛 bad_alloc 时，
//      被管理对象必须由构造函数的 catch 路径释放（不泄漏、不双删）；
//   2. 删除器构造/拷贝抛异常时，接管的对象必须恰好释放一次（删除器调用 1 次）；
//   3. make_shared/allocate_shared 元素构造抛异常：分配器分配/释放配平
//      （异常回滚不泄漏控制块内存）；
//   4. 过期 weak_ptr 构造 shared_ptr 抛 bad_weak_ptr（控制块不死锁/不泄漏）；
//   5. unique_ptr 删除器抛异常时的基本保证（对象已释放、异常继续传播）。
//
// 标准依据：[util.smartptr.shared.const] p3/p7（异常时 delete p，删除器调用）、
// [util.smartptr.shared.create]（元素构造抛异常时释放内存）、
// [util.smartptr.weak.const]（bad_weak_ptr）、[unique.ptr.single.ctor]。
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <cstddef>
#include <cstdlib>
#include <new>

// ---------------------------------------------------------------------------
// 分配失败注入：只替换全局 operator new/delete 的分配计数，窗口极短。
// ---------------------------------------------------------------------------
namespace
{

long g_alloc_count = 0;
long g_fail_at = -1;
bool g_enabled = false;

void reset_injector()
{
  g_alloc_count = 0;
  g_fail_at = -1;
  g_enabled = false;
}

void *injected_alloc(std::size_t __n)
{
  if (g_enabled)
    {
      ++g_alloc_count;
      if (g_alloc_count == g_fail_at)
        throw std::bad_alloc();
    }
  void *__p = std::malloc(__n == 0 ? 1 : __n);
  if (__p == 0)
    throw std::bad_alloc();
  return __p;
}

void injected_free(void *__p)
{
  std::free(__p);
}

struct Tracked
{
  static int alive;
  static int destroyed;
  int v;
  explicit Tracked(int __v = 0) : v(__v) { ++alive; }
  Tracked(const Tracked &__r) : v(__r.v) { ++alive; }
  ~Tracked()
  {
    --alive;
    ++destroyed;
  }
  static void reset()
  {
    alive = 0;
    destroyed = 0;
  }
};

int Tracked::alive = 0;
int Tracked::destroyed = 0;

// 统计删除器调用次数。
struct StateDel
{
  int *calls;
  explicit StateDel(int *__c) : calls(__c) {}
  StateDel(const StateDel &__r) : calls(__r.calls) {}
  void operator()(Tracked *__p) const
  {
    ++*calls;
    delete __p;
  }
};

// C++98 风格分配器：allocate 抛 bad_alloc（验证控制块分配失败的 catch 路径）。
template <typename _Tp>
struct ThrowingAlloc
{
  typedef _Tp value_type;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  typedef _Tp *pointer;
  typedef const _Tp *const_pointer;
  typedef _Tp &reference;
  typedef const _Tp &const_reference;
  template <typename _U>
  struct rebind
  {
    typedef ThrowingAlloc<_U> other;
  };
  ThrowingAlloc() {}
  template <typename _U>
  ThrowingAlloc(const ThrowingAlloc<_U> &) {}
  pointer allocate(size_type, const void * = 0) { throw std::bad_alloc(); }
  void deallocate(pointer, size_type) {}
  void construct(pointer __p, const _Tp &__v) { new (__p) _Tp(__v); }
  void destroy(pointer __p) { __p->~_Tp(); }
  size_type max_size() const { return size_type(-1) / sizeof(_Tp); }
};

// 统计分配次数并委托 std::allocator 的分配器（验证异常回滚时分配/释放配平）。
int g_count_allocs = 0;
int g_count_deallocs = 0;

template <typename _Tp>
struct CountingAlloc
{
  static int allocs;
  static int deallocs;
  typedef _Tp value_type;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  typedef _Tp *pointer;
  typedef const _Tp *const_pointer;
  typedef _Tp &reference;
  typedef const _Tp &const_reference;
  template <typename _U>
  struct rebind
  {
    typedef CountingAlloc<_U> other;
  };
  CountingAlloc() {}
  template <typename _U>
  CountingAlloc(const CountingAlloc<_U> &) {}
  pointer allocate(size_type __n, const void * = 0)
  {
    ++allocs;
    ++g_count_allocs;
    return std::allocator<_Tp>().allocate(__n);
  }
  void deallocate(pointer __p, size_type __n)
  {
    ++deallocs;
    ++g_count_deallocs;
    std::allocator<_Tp>().deallocate(__p, __n);
  }
  void construct(pointer __p, const _Tp &__v) { new (__p) _Tp(__v); }
  void destroy(pointer __p) { __p->~_Tp(); }
  size_type max_size() const { return size_type(-1) / sizeof(_Tp); }
  static void reset()
  {
    allocs = 0;
    deallocs = 0;
    g_count_allocs = 0;
    g_count_deallocs = 0;
  }
};

template <typename _Tp>
int CountingAlloc<_Tp>::allocs = 0;
template <typename _Tp>
int CountingAlloc<_Tp>::deallocs = 0;

// 元素构造必抛异常（验证 make_shared/allocate_shared 的异常回滚）。
struct ThrowingCtor
{
  static int attempts;
  ThrowingCtor() { boom(); }
  ThrowingCtor(int) { boom(); }
  ThrowingCtor(int, int) { boom(); }
  ThrowingCtor(int, int, int) { boom(); }
  ThrowingCtor(int, int, int, int) { boom(); }
  ThrowingCtor(int, int, int, int, int) { boom(); }
  ThrowingCtor(int, int, int, int, int, int) { boom(); }
  ThrowingCtor(int, int, int, int, int, int, int) { boom(); }
  ThrowingCtor(int, int, int, int, int, int, int, int) { boom(); }
  static void boom()
  {
    ++attempts;
    throw 7; // 非 std 异常，验证 catch(...) 路径
  }
};

// -O3 分配消除回归（task-145）：make_unique<int[]>(n) 的结果未被使用且元素
// 类型平凡时，g++11 -O3 可把 new[]/delete[] 整对消除（死代码消除），导致
// 分配失败注入器的全局 operator new[] 根本不被调用。改用**非平凡元素类型**
// （构造/析构有可观测副作用）阻止消除，并断言注入器确实拦截到一次分配。
struct AllocWatchedElem
{
  static int constructed;
  /* WIN-F2（ubuntu26 g++15 -O2 / win11 gcc16 -O2 实测）：原实现只有
   * constructed 的「构造 ++ / 析构 --」一对可观测副作用，净效果为 0；-O2 的
   * 分配 DCE 把 new[]/delete[] 连元素构造/析构整体当死代码消除（标准允许省略
   * 可替换全局分配函数调用），于是注入了 new[] 失败的全局 operator new[] 根本
   * 不被调用，用例静默失败（threw=false、injector_allocations=0）。
   * 修法：加一个 **volatile 只增不减** 的副作用计数 effect —— 元素构造/析构
   * 都有不可消除的可观测写入，分配就不能被整体消除，注入器必然拦截到 new[]
   * （断言 injector_allocations>=1 仍是真断言，不按优化档跳过）。 */
  static volatile int effect;
  int value;
  AllocWatchedElem() : value(0) { ++constructed; ++effect; }
  explicit AllocWatchedElem(int __v) : value(__v) { ++constructed; ++effect; }
  AllocWatchedElem(const AllocWatchedElem &__o) : value(__o.value) { ++constructed; ++effect; }
  ~AllocWatchedElem() { --constructed; ++effect; }
};

int AllocWatchedElem::constructed = 0;
volatile int AllocWatchedElem::effect = 0;

// 数组元素构造在 make_unique<T[]>(n) 中抛异常：new[] 表达式回滚已构造元素。
struct ThrowingElem
{
  static int constructed;
  static int destroyed;
  ThrowingElem()
  {
    if (++constructed == 3)
      {
        --constructed; // 第 3 个元素构造失败，不计数
        throw 12;
      }
  }
  ~ThrowingElem() { ++destroyed; }
};

int ThrowingElem::constructed = 0;
int ThrowingElem::destroyed = 0;

int ThrowingCtor::attempts = 0;

} // namespace

// 全局 operator new/delete 替换（仅注入用；flag 关闭时等价 malloc/free）。
/* C++98 的替换函数必须与 <new> 声明同异常规格（g++4.4 硬错，现代 GCC/Clang 宽松）。 */
void *operator new(std::size_t __n) throw(std::bad_alloc)
{
  return injected_alloc(__n);
}
void *operator new[](std::size_t __n) throw(std::bad_alloc)
{
  return injected_alloc(__n);
}
void operator delete(void *__p) throw() { injected_free(__p); }
void operator delete[](void *__p) throw() { injected_free(__p); }

// ---------------------------------------------------------------------------
// 1. `shared_ptr<T>(new T)` 的控制块分配失败：对象由 catch 释放
// ---------------------------------------------------------------------------
TEST(SmartPtrExceptionPaths, ControlBlockAllocFailureDeletesObject)
{
  Tracked::reset();
  reset_injector();
  g_alloc_count = 0;
  g_fail_at = 2; // 第 1 次分配是对象本身，第 2 次是控制块 -> 抛
  g_enabled = true;
  bool threw = false;
  try
    {
      cxx14::shared_ptr<Tracked> sp(new Tracked(1));
    }
  catch (const std::bad_alloc &)
    {
      threw = true;
    }
  g_enabled = false;
  reset_injector();
  EXPECT_TRUE(threw);
  EXPECT_EQ(Tracked::destroyed, 1);
  EXPECT_EQ(Tracked::alive, 0);
}

// ---------------------------------------------------------------------------
// 2. 控制块分配失败（带删除器）：删除器必须恰好调用一次
// ---------------------------------------------------------------------------
TEST(SmartPtrExceptionPaths, ControlBlockAllocFailureCallsDeleter)
{
  Tracked::reset();
  int calls = 0;
  reset_injector();
  g_alloc_count = 0;
  g_fail_at = 2;
  g_enabled = true;
  bool threw = false;
  try
    {
      cxx14::shared_ptr<Tracked> sp(new Tracked(2), StateDel(&calls));
    }
  catch (const std::bad_alloc &)
    {
      threw = true;
    }
  g_enabled = false;
  reset_injector();
  EXPECT_TRUE(threw);
  EXPECT_EQ(calls, 1);
  EXPECT_EQ(Tracked::destroyed, 1);
  EXPECT_EQ(Tracked::alive, 0);
}

// 3 参数（自定义分配器）构造：分配器 allocate 抛 bad_alloc -> 删除器释放对象
TEST(SmartPtrExceptionPaths, CustomAllocatorAllocFailureCallsDeleter)
{
  Tracked::reset();
  int calls = 0;
  bool threw = false;
  try
    {
      cxx14::shared_ptr<Tracked> sp(new Tracked(3), StateDel(&calls),
                                    ThrowingAlloc<Tracked>());
    }
  catch (const std::bad_alloc &)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(calls, 1);
  EXPECT_EQ(Tracked::destroyed, 1);
  EXPECT_EQ(Tracked::alive, 0);
}

// ---------------------------------------------------------------------------
// 3. make_shared / allocate_shared 元素构造抛异常：分配/释放配平
// ---------------------------------------------------------------------------
TEST(SmartPtrExceptionPaths, MakeSharedCtorThrowRollsBack)
{
  ThrowingCtor::attempts = 0;
  CountingAlloc<ThrowingCtor>::reset();
  bool threw = false;
  try
    {
      cxx14::shared_ptr<ThrowingCtor> p
          = cxx14::allocate_shared<ThrowingCtor>(CountingAlloc<ThrowingCtor>());
    }
  catch (int)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(ThrowingCtor::attempts, 1);
  EXPECT_EQ(g_count_allocs, 1);
  EXPECT_EQ(g_count_deallocs, 1);

  // 带参数档（1/2 元）同样回滚
  ThrowingCtor::attempts = 0;
  CountingAlloc<ThrowingCtor>::reset();
  threw = false;
  try
    {
      cxx14::shared_ptr<ThrowingCtor> p
          = cxx14::allocate_shared<ThrowingCtor>(CountingAlloc<ThrowingCtor>(),
                                                  1);
    }
  catch (int)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(ThrowingCtor::attempts, 1);
  EXPECT_EQ(g_count_allocs, 1);
  EXPECT_EQ(g_count_deallocs, 1);

  // make_shared（std::allocator 路径）元素构造抛异常：不崩溃、可继续使用
  ThrowingCtor::attempts = 0;
  threw = false;
  try
    {
      cxx14::shared_ptr<ThrowingCtor> p = cxx14::make_shared<ThrowingCtor>();
    }
  catch (int)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(ThrowingCtor::attempts, 1);
}

// ---------------------------------------------------------------------------
// 4. 过期 weak_ptr 构造 shared_ptr：bad_weak_ptr 且控制块不泄漏
// ---------------------------------------------------------------------------
TEST(SmartPtrExceptionPaths, ExpiredWeakThrowsBadWeakPtr)
{
  Tracked::reset();
  cxx14::weak_ptr<Tracked> w;
  {
    cxx14::shared_ptr<Tracked> owner(new Tracked(4));
    w = owner;
    EXPECT_FALSE(w.expired());
  }
  EXPECT_TRUE(w.expired());
  bool threw = false;
  try
    {
      cxx14::shared_ptr<Tracked> sp(w);
    }
  catch (const cxx14::bad_weak_ptr &)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
  EXPECT_TRUE(w.lock().get() == 0);
  EXPECT_EQ(Tracked::destroyed, 1);

  // 空 weak（从未绑定）同样抛 bad_weak_ptr
  cxx14::weak_ptr<Tracked> empty;
  bool threw2 = false;
  try
    {
      cxx14::shared_ptr<Tracked> sp(empty);
    }
  catch (const cxx14::bad_weak_ptr &)
    {
      threw2 = true;
    }
  EXPECT_TRUE(threw2);
}

// ---------------------------------------------------------------------------
// 5. unique_ptr：删除器抛异常时对象已释放、异常传播
// ---------------------------------------------------------------------------
namespace
{
struct ThrowingDel
{
  int *calls;
  explicit ThrowingDel(int *__c) : calls(__c) {}
  ThrowingDel(const ThrowingDel &__r) : calls(__r.calls) {}
  void operator()(int *__p) const
  {
    ++*calls;
    delete __p;
    throw 9;
  }
};
} // namespace

TEST(SmartPtrExceptionPaths, UniquePtrThrowingDeleterPropagates)
{
  int calls = 0;
  bool threw = false;
  try
    {
      cxx14::unique_ptr<int, ThrowingDel> p(new int(5), ThrowingDel(&calls));
      p.reset(); // 删除器抛异常：对象已 delete，异常继续传播
    }
  catch (int __v)
    {
      threw = (__v == 9);
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(calls, 1);
}

// ---------------------------------------------------------------------------
// 6. make_shared 元素构造在 0~8 元各档抛异常：控制块内存回滚、不泄漏
// ---------------------------------------------------------------------------
TEST(SmartPtrExceptionPaths, MakeSharedAllAritiesCtorThrow)
{
  for (int arity = 0; arity <= 8; ++arity)
    {
      ThrowingCtor::attempts = 0;
      bool threw = false;
      try
        {
          switch (arity)
            {
            case 0:
              {
                cxx14::shared_ptr<ThrowingCtor> p
                    = cxx14::make_shared<ThrowingCtor>();
              }
              break;
            case 1:
              {
                cxx14::shared_ptr<ThrowingCtor> p
                    = cxx14::make_shared<ThrowingCtor>(1);
              }
              break;
            case 2:
              {
                cxx14::shared_ptr<ThrowingCtor> p
                    = cxx14::make_shared<ThrowingCtor>(1, 2);
              }
              break;
            case 3:
              {
                cxx14::shared_ptr<ThrowingCtor> p
                    = cxx14::make_shared<ThrowingCtor>(1, 2, 3);
              }
              break;
            case 4:
              {
                cxx14::shared_ptr<ThrowingCtor> p
                    = cxx14::make_shared<ThrowingCtor>(1, 2, 3, 4);
              }
              break;
            case 5:
              {
                cxx14::shared_ptr<ThrowingCtor> p
                    = cxx14::make_shared<ThrowingCtor>(1, 2, 3, 4, 5);
              }
              break;
            case 6:
              {
                cxx14::shared_ptr<ThrowingCtor> p
                    = cxx14::make_shared<ThrowingCtor>(1, 2, 3, 4, 5, 6);
              }
              break;
            case 7:
              {
                cxx14::shared_ptr<ThrowingCtor> p
                    = cxx14::make_shared<ThrowingCtor>(1, 2, 3, 4, 5, 6, 7);
              }
              break;
            default:
              {
                cxx14::shared_ptr<ThrowingCtor> p
                    = cxx14::make_shared<ThrowingCtor>(1, 2, 3, 4, 5, 6, 7,
                                                        8);
              }
              break;
            }
        }
      catch (int)
        {
          threw = true;
        }
      EXPECT_TRUE(threw);
      EXPECT_EQ(ThrowingCtor::attempts, 1);
    }
}

// ---------------------------------------------------------------------------
// 7. make_unique<T[]>(n) 元素构造抛异常：new[] 回滚已构造元素
// ---------------------------------------------------------------------------
TEST(SmartPtrExceptionPaths, MakeUniqueArrayCtorThrow)
{
  ThrowingElem::constructed = 0;
  ThrowingElem::destroyed = 0;
  bool threw = false;
  try
    {
      cxx14::unique_ptr<ThrowingElem[]> p(
          cxx14::make_unique<ThrowingElem[]>(5));
    }
  catch (int)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
  // 前 2 个元素已构造，new[] 回滚时析构 2 次（不析构未构造的第 3 个）
  EXPECT_EQ(ThrowingElem::constructed, 2);
  EXPECT_EQ(ThrowingElem::destroyed, 2);
}

// ---------------------------------------------------------------------------
// 8. make_shared 控制块分配失败：bad_alloc、不泄漏
// ---------------------------------------------------------------------------
TEST(SmartPtrExceptionPaths, MakeSharedAllocFailure)
{
  reset_injector();
  g_alloc_count = 0;
  g_fail_at = 1;
  g_enabled = true;
  bool threw = false;
  try
    {
      cxx14::shared_ptr<Tracked> p = cxx14::make_shared<Tracked>(77);
    }
  catch (const std::bad_alloc &)
    {
      threw = true;
    }
  g_enabled = false;
  reset_injector();
  EXPECT_TRUE(threw);
  EXPECT_EQ(Tracked::alive, 0);
}

// ---------------------------------------------------------------------------
// 9. make_unique<T[]>(n) 的 new[] 分配失败：bad_alloc 传播、无泄漏
// ---------------------------------------------------------------------------
TEST(SmartPtrExceptionPaths, MakeUniqueArrayAllocFailure)
{
  AllocWatchedElem::constructed = 0;
  reset_injector();
  g_alloc_count = 0;
  g_fail_at = 1; // new[] 分配本身失败
  g_enabled = true;
  bool threw = false;
  try
    {
      /* 非平凡元素类型：构造/析构副作用阻止 -O3 把 new[] 当死代码消除
       * （task-145 回归：原先 int[] 在 ubuntu22 g++11 -O3 下被整对消除）。 */
      cxx14::unique_ptr<AllocWatchedElem[]> p(
          cxx14::make_unique<AllocWatchedElem[]>(16));
    }
  catch (const std::bad_alloc &)
    {
      threw = true;
    }
  const long injector_allocations = g_alloc_count; // reset 前快照
  g_enabled = false;
  reset_injector();
  EXPECT_TRUE(threw) << "new[] 分配失败必须传播 std::bad_alloc";
  /* 注入器只有在全局 operator new[] 真被调用时才会计数；若 -O3 把分配消除，
   * 此断言会直接失败（而不是像 threw 那样静默通过）。 */
  EXPECT_GE(injector_allocations, 1)
      << "分配注入器必须拦截到至少一次分配（new[] 未被优化消除）";
  EXPECT_EQ(0, AllocWatchedElem::constructed) << "分配失败时不得构造任何元素";
}

// ---------------------------------------------------------------------------
// 10. unique_ptr 的 bool 转换：各种删除器形态下的空/非空
// ---------------------------------------------------------------------------
namespace
{
struct NoopIntDel
{
  void operator()(int *) const {}
};
struct RefDel
{
  int *counter;
  RefDel() : counter(0) {}
  explicit RefDel(int *__c) : counter(__c) {}
  void operator()(int *__p) const
  {
    ++*counter;
    delete __p;
  }
};
} // namespace

TEST(SmartPtrExceptionPaths, UniquePtrBoolAcrossDeleters)
{
  // 默认删除器
  cxx14::unique_ptr<int> d1;
  cxx14::unique_ptr<int> d2(new int(1));
  bool b1 = false;
  bool b2 = false;
  if (d1)
    b1 = true;
  if (d2)
    b2 = true;
  EXPECT_FALSE(b1);
  EXPECT_TRUE(b2);
  EXPECT_TRUE(static_cast<bool>(!!d1) == false);
  EXPECT_TRUE(static_cast<bool>(!!d2) == true);

  // 自定义引用删除器（计数删除）
  int counter = 0;
  cxx14::unique_ptr<int, RefDel> r1;
  cxx14::unique_ptr<int, RefDel> r2(new int(2), RefDel(&counter));
  bool c1 = false;
  bool c2 = false;
  if (r1)
    c1 = true;
  if (r2)
    c2 = true;
  EXPECT_FALSE(c1);
  EXPECT_TRUE(c2);

  // 数组特化的空/非空 bool
  cxx14::unique_ptr<int[]> a1;
  cxx14::unique_ptr<int[]> a2(new int[2]);
  bool e1 = false;
  bool e2 = false;
  if (a1)
    e1 = true;
  if (a2)
    e2 = true;
  EXPECT_FALSE(e1);
  EXPECT_TRUE(e2);
}
