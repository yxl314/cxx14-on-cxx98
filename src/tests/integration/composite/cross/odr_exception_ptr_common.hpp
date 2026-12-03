// ===========================================================================
// src/tests/integration/composite/cross/odr_exception_ptr_common.hpp
//
// exception_ptr「唯一公开类型 / 跨 TU ODR」探针的共享头。
//
// 背景（/tmp/honor-docs/底层穿透与重复造轮子分析.md 2.2 P1）：P17 前
// exception_ptr 有两份公开类定义（error/exception.hpp 的 Itanium 版 +
// abi/msvc.hpp 的 MSVC 版），且公共类直连 __cxa_*/__host_*。P17 收敛为
// 唯一公共壳 + exception_ptr_ops 分发后，本探针锁住：
//   1. 不同 include 顺序 / 不同公开头组合下，cxx14::exception_ptr 仍只有一个
//      ODR 定义（跨 TU 的 sizeof、inline 函数地址、成员函数指针、函数内
//      static 局部变量必须一致/共享）；
//   2. exception_ptr 可以在 TU 之间自由传递/拷贝/重抛，CXX14_EXCEPTION_TYPE_CXA()
//      在同一程序中指向同一 type_info；
//   3. 公共 API 的返回类型/成员签名编译期固定（CXX14_STATIC_ASSERT）。
//
// 仅包含公开聚合头（不依赖 detail）；其 TU 的不同 include 顺序见
// odr_exception_ptr_tu1.cpp / odr_exception_ptr_tu2.cpp 头部注释。
// ===========================================================================
#ifndef CXX14_TESTS_CROSS_ODR_EXCEPTION_PTR_COMMON_HPP
#define CXX14_TESTS_CROSS_ODR_EXCEPTION_PTR_COMMON_HPP

#include <cstddef>

#include <cxx14/error/error.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace cross_ep
{

// 跨 TU 传递用的用户异常类型（同一定义，type_info 由链接器合并）。
struct payload
{
  int value;
  explicit payload(int v) : value(v) { }
};

// 同一 inline 函数在多个 TU 中定义：函数内 static 局部变量必须全程序共享
// （C++ 标准 ODR 要求；P17 唯一公开类型/单一定义的间接证据）。
inline int odr_static_counter()
{
  static int s_counter = 0;
  return ++s_counter;
}

// 各 TU 导出同一组签名（定义分别在各 TU 中；跨 TU 链接是单一定义的证据）。
typedef cxx14::exception_ptr (*make_fn)(int value);
typedef cxx14::exception_ptr (*current_fn)();
typedef int (*rethrow_fn)(const cxx14::exception_ptr &ep);
typedef void (cxx14::exception_ptr::*member_swap_fn)(
  cxx14::exception_ptr &);
typedef void (*free_swap_fn)(cxx14::exception_ptr &, cxx14::exception_ptr &);

cxx14::exception_ptr make_from_tu1(int value);
cxx14::exception_ptr make_from_tu2(int value);

int rethrow_from_tu1(const cxx14::exception_ptr &ep);
int rethrow_from_tu2(const cxx14::exception_ptr &ep);

cxx14::exception_ptr current_from_tu1();
cxx14::exception_ptr current_from_tu2();

std::size_t ep_size_tu1();
std::size_t ep_size_tu2();

free_swap_fn free_swap_addr_tu1();
free_swap_fn free_swap_addr_tu2();

member_swap_fn member_swap_addr_tu1();
member_swap_fn member_swap_addr_tu2();

int odr_counter_tu1();
int odr_counter_tu2();

// 编译期签名锁（各 TU 定义）：若公共 API 的返回类型/成员签名变化，函数体内
// 的显式函数指针初始化会编译失败（C++98 无 decltype，用类型化指针代替
// static_assert(is_same<...>)）。
void ep_signature_lock_tu1();
void ep_signature_lock_tu2();

} // namespace cross_ep

#endif // CXX14_TESTS_CROSS_ODR_EXCEPTION_PTR_COMMON_HPP
