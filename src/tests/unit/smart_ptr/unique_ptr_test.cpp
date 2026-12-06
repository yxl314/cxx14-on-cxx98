// ===========================================================================
// src/tests/unit/smart_ptr/unique_ptr_test.cpp
//
// cxx14/smart_ptr/smart_ptr.hpp（unique_ptr 细头改造自 GCC 6.4
// bits/unique_ptr.h 的纯 C++98 版本） 的自测 TU。覆盖：
//   * 默认构造、裸指针构造、operator* / operator->、安全布尔
//   * 自定义删除器（含无默认构造的删除器）
//   * 引用形删除器 unique_ptr<T, D&>（单对象 / 数组、移动构造、移动赋值、swap）
//   * 移动构造 / 移动赋值（cxx14::tag 形态）、自移动赋值
//   * 转换移动构造 / 转换移动赋值（Derived -> Base）
//   * release / reset / swap（成员 + 自由函数）
//   * 数组形制：构造、operator[]、move、reset()、reset(p)、swap、
//     以及 int[] -> const int[] 的转换移动
//   * make_unique：单对象 0~8 元、无界数组
//
// 注意（C++98 限制）：unique_ptr 的拷贝构造被禁用，而 C++98 的“拷贝初始化”
// （`unique_ptr<T> p = make_unique<T>(...)`）即使发生拷贝省略也要求拷贝构造
// 可访问，故 make_unique 的载体必须用**直接初始化**接收：
//     cxx14::unique_ptr<T> p(cxx14::make_unique<T>(args...));
// 或先默认构造再赋值：
//     cxx14::unique_ptr<T> p;  p = cxx14::make_unique<T>(args...);
//   * 六个比较运算符（同型 / 跨型）、与空指针常量 0 的比较、get_deleter 的
//     const / 非 const 重载、hash 特化
//
// 同一份 TU 同时支持 -std=c++98 与 -std=c++11 编译（头文件按 __cplusplus 分档，
// C++11 下不定义任何宏或对象）。
//
// 编译运行（零告警、退出码 0 为通过）：
//   g++ -std=c++98 -Wall -Wextra -pedantic -Werror
//       -I src/include src/tests/unit/smart_ptr/unique_ptr_test.cpp -o /tmp/upt && /tmp/upt
// ===========================================================================

#include <gtest/gtest.h>

/* v8.1 warning 矩阵：该用例刻意触发 -Wbind-to-temporary-copy 形态（语义不变），仅 clang 对该诊断告警 → 文件内定点抑制。 */
#if defined(__clang__)
# pragma clang diagnostic ignored "-Wbind-to-temporary-copy"
#endif
#include <cstddef>
#include <cstdio>

#include <cxx14/smart_ptr/smart_ptr.hpp>

namespace uptest
{

/* ─────────────────────────── 测试用类型 ─────────────────────────── */

// 多态基类 / 派生类：验证转换移动与经基类指针的虚析构。
int g_base_destroyed = 0;

struct Base
{
  Base() : tag(0) {}
  explicit Base(int __t) : tag(__t) {}
  virtual ~Base() { ++g_base_destroyed; }
  int tag;
};

struct Derived : Base
{
  Derived() { tag = 42; }
};

struct Widget
{
  static int s_destroyed;

  int a;
  int b;
  int c;

  Widget() : a(0), b(0), c(0) {}
  explicit Widget(int __a) : a(__a), b(0), c(0) {}
  Widget(int __a, int __b) : a(__a), b(__b), c(0) {}
  Widget(int __a, int __b, int __c) : a(__a), b(__b), c(__c) {}
  ~Widget() { ++s_destroyed; }
};

int Widget::s_destroyed = 0;

// 派生类数组用：验证数组删除器经数组元素类型调用。
struct Sum
{
  int total;

  Sum() : total(0) {}
  explicit Sum(int __a) : total(__a) {}
  Sum(int __a, int __b) : total(__a + __b) {}
  Sum(int __a, int __b, int __c) : total(__a + __b + __c) {}
  Sum(int __a, int __b, int __c, int __d) : total(__a + __b + __c + __d) {}
  Sum(int __a, int __b, int __c, int __d, int __e)
    : total(__a + __b + __c + __d + __e)
  {
  }
  Sum(int __a, int __b, int __c, int __d, int __e, int __f)
    : total(__a + __b + __c + __d + __e + __f)
  {
  }
  Sum(int __a, int __b, int __c, int __d, int __e, int __f, int __g)
    : total(__a + __b + __c + __d + __e + __f + __g)
  {
  }
  Sum(int __a, int __b, int __c, int __d, int __e, int __f, int __g, int __h)
    : total(__a + __b + __c + __d + __e + __f + __g + __h)
  {
  }
};

// 有状态的计数删除器（可默认构造）。
struct CountedDeleter
{
  static int &
  count()
  {
    static int __n = 0;
    return __n;
  }

  void
  operator()(int *__p) const
  {
    ++count();
    delete __p;
  }
};

// 无默认构造的删除器：只能由 (指针, 删除器) 构造 / 移动构造得到。
struct NoDefaultDeleter
{
  explicit NoDefaultDeleter(int &__counter) : _M_counter(&__counter) {}

  void
  operator()(int *__p) const
  {
    ++*_M_counter;
    delete __p;
  }

private:
  int *_M_counter;
};

// 引用形删除器：unique_ptr<int, RefDeleter&>，删除器对象由外部持有。
struct RefDeleter
{
  explicit RefDeleter(int &__counter) : _M_counter(&__counter) {}

  void
  operator()(int *__p) const
  {
    ++*_M_counter;
    delete __p;
  }

private:
  int *_M_counter;
};

/* ─────────────────────────── 各测试段 ─────────────────────────── */

TEST(UniquePtr, default_construct)
{
  cxx14::unique_ptr<int> __p;
  EXPECT_TRUE(!__p);
  EXPECT_TRUE(__p.get() == 0);

  cxx14::unique_ptr<int[]> __a;
  EXPECT_TRUE(!__a);
  EXPECT_TRUE(__a.get() == 0);
}

TEST(UniquePtr, pointer_construct_and_observers)
{
  cxx14::unique_ptr<int> __p(new int(42));
  EXPECT_TRUE(static_cast<bool>(!!__p));
  EXPECT_TRUE(__p.get() != 0);
  EXPECT_TRUE(*__p == 42);
  *__p = 43;
  EXPECT_TRUE(*__p == 43);

  cxx14::unique_ptr<Widget> __w(new Widget(7, 8, 9));
  EXPECT_TRUE(__w->a == 7);
  EXPECT_TRUE(__w->b == 8);
  EXPECT_TRUE(__w->c == 9);

  // 安全布尔：上下文转换（if 上下文）
  bool __bool_ctx = false;
  if (__p)
    __bool_ctx = true;
  EXPECT_TRUE(__bool_ctx);
  bool __empty_bool_ctx = true;
  if (cxx14::unique_ptr<int>())
    __empty_bool_ctx = true;
  else
    __empty_bool_ctx = false;
  EXPECT_FALSE(__empty_bool_ctx);
}

TEST(UniquePtr, default_delete_conversion)
{
  // default_delete 的转换构造 / 数组形态：经 unique_ptr 的转换移动间接验证
  cxx14::default_delete<int> __d1;
  cxx14::default_delete<const int> __d2(__d1);
  (void)__d2;

  cxx14::default_delete<int[]> __da1;
  cxx14::default_delete<const int[]> __da2(__da1);
  (void)__da2;
}

TEST(UniquePtr, custom_deleter)
{
  CountedDeleter::count() = 0;
  {
    cxx14::unique_ptr<int, CountedDeleter> __p(new int(5));
    EXPECT_TRUE(*__p == 5);
    CountedDeleter &__d = __p.get_deleter();
    const cxx14::unique_ptr<int, CountedDeleter> &__cp = __p;
    const CountedDeleter &__cd = __cp.get_deleter();
    EXPECT_TRUE(&__d == &__cd);
  }
  EXPECT_TRUE(CountedDeleter::count() == 1);

  // 指针 + 删除器构造（GCC 的 tuple(__p, __d) 路径）
  CountedDeleter::count() = 0;
  {
    CountedDeleter __d;
    cxx14::unique_ptr<int, CountedDeleter> __p(new int(6), __d);
    EXPECT_TRUE(*__p == 6);
  }
  EXPECT_TRUE(CountedDeleter::count() == 1);
}

TEST(UniquePtr, no_default_deleter)
{
  int __counter = 0;
  {
    cxx14::unique_ptr<int, NoDefaultDeleter> __p(new int(3),
                                                 NoDefaultDeleter(__counter));
    EXPECT_TRUE(*__p == 3);
    EXPECT_TRUE(__counter == 0);

    // 移动构造：不需要删除器默认构造
    cxx14::unique_ptr<int, NoDefaultDeleter> __q(cxx14::move(__p));
    EXPECT_TRUE(!__p);
    EXPECT_TRUE(__q.get() != 0);
    EXPECT_TRUE(*__q == 3);

    // 移动赋值（先释放 __q 已持有的对象）
    cxx14::unique_ptr<int, NoDefaultDeleter> __r(new int(4),
                                                 NoDefaultDeleter(__counter));
    __r = cxx14::move(__q);
    EXPECT_TRUE(__counter == 1); // __r 原有的 int(4) 被删除
    EXPECT_TRUE(!__q);
    EXPECT_TRUE(*__r == 3);
  }
  EXPECT_TRUE(__counter == 2); // __r 析构会再删一次
}

TEST(UniquePtr, reference_deleter)
{
  int __counter = 0;
  RefDeleter __del(__counter);
  {
    // 引用形删除器：GCC 依赖 C++11 引用折叠（deleter_type& / const
    // deleter_type&）， C++98 侧用 _Deleter_arg / add_lvalue_reference /
    // _Const_deleter_ref 展开。
    cxx14::unique_ptr<int, RefDeleter &> __p(new int(11), __del);
    EXPECT_TRUE(*__p == 11);
    EXPECT_TRUE(&__p.get_deleter() == &__del);

    cxx14::unique_ptr<int, RefDeleter &> __q(cxx14::move(__p));
    EXPECT_TRUE(!__p);
    EXPECT_TRUE(__q.get() != 0);
    EXPECT_TRUE(&__q.get_deleter() == &__del);

    // const 对象上的 get_deleter：引用删除器语义与 GCC 一致（仍是 D&）
    const cxx14::unique_ptr<int, RefDeleter &> &__c = __q;
    EXPECT_TRUE(&__c.get_deleter() == &__del);
  }
  EXPECT_TRUE(__counter == 1);

  // 数组形制 + 引用删除器：裸指针 0 构造（FAIL-LIB 场景的 deleter 形态）
  {
    cxx14::unique_ptr<int[], RefDeleter &> __a(0, __del);
    EXPECT_TRUE(!__a);
    cxx14::unique_ptr<int[], RefDeleter &> __b(cxx14::move(__a));
    EXPECT_TRUE(!__a);
    EXPECT_TRUE(!__b);
  }
  EXPECT_TRUE(__counter == 1);
}

TEST(UniquePtr, move_construct_and_assign)
{
  // 同型移动构造
  CountedDeleter::count() = 0;
  {
    cxx14::unique_ptr<int, CountedDeleter> __p(new int(1));
    cxx14::unique_ptr<int, CountedDeleter> __q(cxx14::move(__p));
    EXPECT_TRUE(!__p);
    EXPECT_TRUE(__q.get() != 0);
    EXPECT_TRUE(*__q == 1);
    EXPECT_TRUE(__p.get() == 0);
  }
  EXPECT_TRUE(CountedDeleter::count() == 1);

  // 同型移动赋值：被赋值方原有对象先被删除
  CountedDeleter::count() = 0;
  {
    cxx14::unique_ptr<int, CountedDeleter> __p(new int(2));
    cxx14::unique_ptr<int, CountedDeleter> __q(new int(3));
    __q = cxx14::move(__p);
    EXPECT_TRUE(CountedDeleter::count() == 1);
    EXPECT_TRUE(!__p);
    EXPECT_TRUE(*__q == 2);
  }
  EXPECT_TRUE(CountedDeleter::count() == 2);

  // 自移动赋值：标准要求对象仍有效（不自我删除）
  cxx14::unique_ptr<int> __s(new int(9));
  __s = cxx14::move(__s);
  EXPECT_TRUE(__s.get() != 0);
  EXPECT_TRUE(*__s == 9);
}

TEST(UniquePtr, converting_move)
{
  // 转换移动构造：Derived -> Base（GCC 的 __safe_conversion_up 条件生效）
  g_base_destroyed = 0;
  {
    cxx14::unique_ptr<Derived> __d(new Derived());
    EXPECT_TRUE(__d->tag == 42);
    cxx14::unique_ptr<Base> __b(cxx14::move(__d));
    EXPECT_TRUE(!__d);
    EXPECT_TRUE(__b.get() != 0);
    EXPECT_TRUE(__b->tag == 42);
  }
  EXPECT_TRUE(g_base_destroyed == 1); // 删除经由 Base* + 虚析构

  // 转换移动赋值
  g_base_destroyed = 0;
  {
    cxx14::unique_ptr<Base> __b;
    cxx14::unique_ptr<Derived> __d(new Derived());
    __b = cxx14::move(__d);
    EXPECT_TRUE(!__d);
    EXPECT_TRUE(__b.get() != 0);
  }
  EXPECT_TRUE(g_base_destroyed == 1);
}

TEST(UniquePtr, release_reset_swap)
{
  CountedDeleter::count() = 0;

  cxx14::unique_ptr<int, CountedDeleter> __p(new int(1));
  int *__raw = __p.release();
  EXPECT_TRUE(!__p);
  EXPECT_TRUE(__raw != 0);
  EXPECT_TRUE(*__raw == 1);
  delete __raw; // release 后由调用方负责释放

  __p.reset(new int(2)); // reset(pointer)
  EXPECT_TRUE(*__p == 2);
  __p.reset(); // reset() 清空并删除
  EXPECT_TRUE(!__p);
  EXPECT_TRUE(CountedDeleter::count() == 1);

  cxx14::unique_ptr<int> __x(new int(10));
  cxx14::unique_ptr<int> __y(new int(20));
  __x.swap(__y);
  EXPECT_TRUE(*__x == 20);
  EXPECT_TRUE(*__y == 10);

  // 自由函数 swap（本文件 ADL / 限定调用均可）
  cxx14::swap(__x, __y);
  EXPECT_TRUE(*__x == 10);
  EXPECT_TRUE(*__y == 20);
}

TEST(UniquePtr, array)
{
  // 构造 + operator[] + 值初始化
  cxx14::unique_ptr<int[]> __a(new int[3]());
  EXPECT_TRUE(!!__a);
  EXPECT_TRUE(__a[0] == 0);
  EXPECT_TRUE(__a[1] == 0);
  __a[0] = 7;
  __a[1] = 8;
  __a[2] = 9;
  EXPECT_TRUE(__a[0] == 7);
  EXPECT_TRUE(__a[2] == 9);

  // const 形态的 operator[]
  const cxx14::unique_ptr<int[]> &__ca = __a;
  EXPECT_TRUE(__ca[1] == 8);

  // 移动构造 / 移动赋值（数组形制）
  cxx14::unique_ptr<int[]> __b(cxx14::move(__a));
  EXPECT_TRUE(!__a);
  EXPECT_TRUE(__b.get() != 0);
  EXPECT_TRUE(__b[2] == 9);

  cxx14::unique_ptr<int[]> __c;
  __c = cxx14::move(__b);
  EXPECT_TRUE(!__b);
  EXPECT_TRUE(__c[0] == 7);

  // reset(pointer) / reset() / swap
  __c.reset(new int[2]());
  EXPECT_TRUE(__c[0] == 0);
  __c.reset();
  EXPECT_TRUE(!__c);

  cxx14::unique_ptr<int[]> __x(new int[1]());
  cxx14::unique_ptr<int[]> __y(new int[1]());
  __x[0] = 1;
  __y[0] = 2;
  __x.swap(__y);
  EXPECT_TRUE(__x[0] == 2);
  EXPECT_TRUE(__y[0] == 1);

  // 数组转换移动：int[] -> const int[]
  cxx14::unique_ptr<int[]> __i(new int[2]());
  __i[0] = 5;
  cxx14::unique_ptr<const int[]> __ci(cxx14::move(__i));
  EXPECT_TRUE(!__i);
  EXPECT_TRUE(__ci.get() != 0);
  EXPECT_TRUE(__ci[0] == 5);

  // 数组转换移动赋值：int[] -> const int[]
  cxx14::unique_ptr<const int[]> __ci2;
  cxx14::unique_ptr<int[]> __i2(new int[1]());
  __i2[0] = 6;
  __ci2 = cxx14::move(__i2);
  EXPECT_TRUE(!__i2);
  EXPECT_TRUE(__ci2.get() != 0);
  EXPECT_TRUE(__ci2[0] == 6);
}

TEST(UniquePtr, make_unique)
{
  Widget::s_destroyed = 0;
  {
    // 0~3 元
    cxx14::unique_ptr<Widget> __w0(cxx14::make_unique<Widget>());
    EXPECT_TRUE(__w0->a == 0);
    cxx14::unique_ptr<Widget> __w1(cxx14::make_unique<Widget>(5));
    EXPECT_TRUE(__w1->a == 5);
    cxx14::unique_ptr<Widget> __w2(cxx14::make_unique<Widget>(1, 2));
    EXPECT_TRUE(__w2->a == 1 && __w2->b == 2);
    cxx14::unique_ptr<Widget> __w3(cxx14::make_unique<Widget>(1, 2, 3));
    EXPECT_TRUE(__w3->a == 1 && __w3->b == 2 && __w3->c == 3);

    // 4~8 元（Sum 的每个元数一个重载构造）
    cxx14::unique_ptr<Sum> __s4(cxx14::make_unique<Sum>(1, 2, 3, 4));
    EXPECT_TRUE(__s4->total == 10);
    cxx14::unique_ptr<Sum> __s5(cxx14::make_unique<Sum>(1, 2, 3, 4, 5));
    EXPECT_TRUE(__s5->total == 15);
    cxx14::unique_ptr<Sum> __s6(cxx14::make_unique<Sum>(1, 2, 3, 4, 5, 6));
    EXPECT_TRUE(__s6->total == 21);
    cxx14::unique_ptr<Sum> __s7(cxx14::make_unique<Sum>(1, 2, 3, 4, 5, 6, 7));
    EXPECT_TRUE(__s7->total == 28);
    cxx14::unique_ptr<Sum> __s8(
      cxx14::make_unique<Sum>(1, 2, 3, 4, 5, 6, 7, 8));
    EXPECT_TRUE(__s8->total == 36);

    // 也可以直接移动赋值/构造自 make_unique 的返回值（载体 -> tag 形参）
    cxx14::unique_ptr<Sum> __s9;
    __s9 = cxx14::make_unique<Sum>(2, 3);
    EXPECT_TRUE(__s9->total == 5);

    // 无界数组
    cxx14::unique_ptr<int[]> __arr(cxx14::make_unique<int[]>(4));
    EXPECT_TRUE(__arr.get() != 0);
    EXPECT_TRUE(__arr[0] == 0);
    EXPECT_TRUE(__arr[3] == 0);
    __arr[2] = 12;
    EXPECT_TRUE(__arr[2] == 12);
  }
  EXPECT_TRUE(Widget::s_destroyed == 4);
}

TEST(UniquePtr, comparisons)
{
  cxx14::unique_ptr<int> __p(new int(1));
  cxx14::unique_ptr<int> __q(new int(2));
  cxx14::unique_ptr<int> __n;

  EXPECT_TRUE(!(__p == __n));
  EXPECT_TRUE(!(__p == __q));
  EXPECT_TRUE(__p != __q);
  EXPECT_TRUE(__n == cxx14::unique_ptr<int>());
  EXPECT_TRUE(__n != __p);

  // < 用统一转换到 const void* 后的内置比较（GCC 是 common_type + less）
  EXPECT_TRUE((__p < __q) != (__q < __p));
  EXPECT_TRUE((__p <= __q) == !(__q < __p));
  EXPECT_TRUE((__p > __q) == (__q < __p));
  EXPECT_TRUE((__p >= __q) == !(__p < __q));
  EXPECT_TRUE(__p <= __p);
  EXPECT_TRUE(__p >= __p);

  // 跨类型比较：Derived* 与 Base* 都能转 const void*
  cxx14::unique_ptr<Derived> __d(new Derived());
  cxx14::unique_ptr<Base> __b(new Base());
  EXPECT_TRUE(__d != __b);
  EXPECT_TRUE((__d < __b) != (__b < __d));

  // 空指针统一转换后与自身比较
  EXPECT_TRUE((__n < __p) == (__n.get() < __p.get()));

  // C++14 的 u == nullptr 在 C++98 里写 u == 0（nullptr_t 垫片）
  EXPECT_TRUE(!(__p == 0));
  EXPECT_TRUE(__p != 0);
  EXPECT_TRUE(__n == 0);
  EXPECT_TRUE(!(__n != 0));
  EXPECT_TRUE(!(0 == __p));
  EXPECT_TRUE(0 == __n);
  EXPECT_TRUE((__n < 0) == false); // 空指针不小于空指针
  EXPECT_TRUE(!(__p < 0));         // 非空指针与空指针比较

  // hash 特化（GCC 原文的 std::hash<unique_ptr<...>>；C++98 走 cxx14::hash）
  cxx14::hash<cxx14::unique_ptr<int> > __h;
  EXPECT_TRUE(__h(__p) == (std::size_t)__p.get());
}

TEST(UniquePtr, get_deleter)
{
  CountedDeleter __d;
  cxx14::unique_ptr<int, CountedDeleter> __p(new int(1), __d);
  CountedDeleter &__ref = __p.get_deleter();
  const cxx14::unique_ptr<int, CountedDeleter> &__cp = __p;
  const CountedDeleter &__cref = __cp.get_deleter();
  EXPECT_TRUE(&__ref == &__cref);

  // 数组形制同样有 get_deleter
  cxx14::unique_ptr<int[]> __a(new int[1]());
  cxx14::default_delete<int[]> &__ad = __a.get_deleter();
  (void)__ad;
}

} // namespace uptest
