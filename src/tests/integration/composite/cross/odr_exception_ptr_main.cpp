// ===========================================================================
// src/tests/integration/composite/cross/odr_exception_ptr_main.cpp
//
// exception_ptr「唯一公开类型 / 跨 TU ODR」探针 main：
//   * 链接 odr_exception_ptr_tu1.cpp + odr_exception_ptr_tu2.cpp（两 TU 的
//     公开头 include 顺序不同），任一 ODR 违规（两份类定义/布局不一致/内联
//     函数不合并）都会在链接或下列断言中暴露；
//   * 断言 exception_ptr 在 TU 间自由传递/拷贝/重抛，类型查询一致；
//   * 断言同一 inline 函数内 static 局部变量全程序共享（ODR 单一定义证据）。
// 退出码 0 且输出 "odr_exception_ptr: ok" 表示通过。
// ===========================================================================
#include <cxx14/cxx14.hpp>
#include <cxx14/error/error.hpp>

#include "odr_exception_ptr_common.hpp"

#include <cstdio>
#include <typeinfo>

namespace
{

int g_checks = 0;
int g_fails = 0;

void
check(bool ok, const char *what)
{
  ++g_checks;
  if (!ok)
    {
      ++g_fails;
      std::printf("FAIL: %s\n", what);
    }
}

} // namespace

int
main()
{
  // 1) 跨 TU 同一类型：sizeof / 成员函数指针 / 自由函数地址一致（ODR 合并）。
  const std::size_t sz = sizeof(cxx14::exception_ptr);
  check(cross_ep::ep_size_tu1() == sz, "tu1 sizeof(exception_ptr) 一致");
  check(cross_ep::ep_size_tu2() == sz, "tu2 sizeof(exception_ptr) 一致");
  check(cross_ep::free_swap_addr_tu1() == cross_ep::free_swap_addr_tu2(),
        "跨 TU &cxx14::swap 地址一致（inline 函数 ODR 合并）");
  check(cross_ep::member_swap_addr_tu1()
          == cross_ep::member_swap_addr_tu2(),
        "跨 TU &exception_ptr::swap 地址一致（唯一类定义）");
  cross_ep::free_swap_fn main_swap = &cxx14::swap; // 类型化上下文消歧
  check(cross_ep::free_swap_addr_tu1() == main_swap,
        "TU 内 &cxx14::swap 与公共符号一致");
  // 编译期签名锁函数随 TU 参与链接（内部已做函数指针类型检查）。
  cross_ep::ep_signature_lock_tu1();
  cross_ep::ep_signature_lock_tu2();

  // 2) inline 函数内 static 局部变量全程序共享（ODR 单一定义证据）。
  check(cross_ep::odr_counter_tu1() == 1, "inline static 计数首次 = 1");
  check(cross_ep::odr_counter_tu2() == 2, "跨 TU 共享同一 static 实例");
  check(cross_ep::odr_static_counter() == 3, "main 侧同一实例 = 3");

  // 3) TU1 创建 → 主 TU / TU2 重抛，动态类型保留。
  cxx14::exception_ptr p1 = cross_ep::make_from_tu1(41);
  check(static_cast<bool>(p1), "tu1 make 非空");
  check(p1.CXX14_EXCEPTION_TYPE_CXA() == &typeid(cross_ep::payload),
        "tu1 创建的类型在 main 可见");
  check(cross_ep::rethrow_from_tu2(p1) == 41, "tu1 创建 → tu2 重抛");
  check(p1.CXX14_EXCEPTION_TYPE_CXA() == &typeid(cross_ep::payload),
        "重抛后 exception_ptr 仍可用");

  // 4) TU2 创建 → TU1 重抛。
  cxx14::exception_ptr p2 = cross_ep::make_from_tu2(42);
  check(cross_ep::rethrow_from_tu1(p2) == 42, "tu2 创建 → tu1 重抛");

  // 5) 跨 TU 拷贝/赋值/swap（引用计数正确，单一定义下的值语义）。
  cxx14::exception_ptr copy1(p1);
  check(copy1 == p1, "跨 TU 拷贝相等");
  cxx14::exception_ptr empty;
  copy1.swap(empty);
  check(!copy1 && empty == p1, "跨 TU swap 语义");
  cxx14::swap(copy1, empty);
  check(copy1 == p1, "跨 TU 自由 swap 语义");
  copy1 = cxx14::exception_ptr();
  check(!copy1, "跨 TU 赋值释放引用");

  // 6) current_exception 从某 TU 的 catch 中取得，另一个 TU 重抛。
  int caught = 0;
  try
    {
      throw cross_ep::payload(43);
    }
  catch (...)
    {
      cxx14::exception_ptr cur = cross_ep::current_from_tu1();
      check(static_cast<bool>(cur), "catch 内 current_exception 非空");
      check(cur.CXX14_EXCEPTION_TYPE_CXA() == &typeid(cross_ep::payload),
            "catch 内类型一致");
      caught = cross_ep::rethrow_from_tu2(cur);
    }
  check(caught == 43, "catch 取得的 exception_ptr 跨 TU 重抛");

  // 7) nested_exception 跨 TU 传递。
  cxx14::exception_ptr nested = cross_ep::make_from_tu2(44);
  try
    {
      cxx14::rethrow_exception(nested);
    }
  catch (const cross_ep::payload &e)
    {
      check(e.value == 44, "main 侧捕获 TU2 创建的异常值");
    }

  if (g_fails != 0)
    {
      std::printf("odr_exception_ptr: %d checks, %d failures\n",
                  g_checks, g_fails);
      return 1;
    }
  std::printf("odr_exception_ptr: ok (%d checks)\n", g_checks);
  return 0;
}
