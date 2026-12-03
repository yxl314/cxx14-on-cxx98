// ===========================================================================
// src/tests/integration/composite/cross/odr_exception_ptr_tu1.cpp
//
// include 顺序 A（与 tu2 不同）：error 聚合头 → future → 伞头。
// 只包含公开聚合头；与 tu2 链接后验证唯一 exception_ptr 定义（ODR/单类型）。
// ===========================================================================
#include <cxx14/error/error.hpp>
#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/cxx14.hpp>

#include "odr_exception_ptr_common.hpp"

// 编译期锁：公共 API 的返回类型就是唯一公共壳类型。
CXX14_STATIC_ASSERT(
  (cxx14::is_same<CXX14_TYPEOF(cxx14::current_exception()),
                  cxx14::exception_ptr>::value),
  ep_odr_tu1_current_returns_exception_ptr);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<CXX14_TYPEOF(cxx14::make_exception_ptr(cross_ep::payload(0))),
                  cxx14::exception_ptr>::value),
  ep_odr_tu1_make_returns_exception_ptr);

namespace
{

cxx14::exception_ptr
make_impl(int value)
{
  return cxx14::make_exception_ptr(cross_ep::payload(value));
}

} // namespace

namespace cross_ep
{

cxx14::exception_ptr
make_from_tu1(int value)
{
  return make_impl(value);
}

int
rethrow_from_tu1(const cxx14::exception_ptr &ep)
{
  try
    {
      cxx14::rethrow_exception(ep);
    }
  catch (const cross_ep::payload &e)
    {
      return e.value;
    }
  return -1;
}

cxx14::exception_ptr
current_from_tu1()
{
  return cxx14::current_exception();
}

std::size_t
ep_size_tu1()
{
  return sizeof(cxx14::exception_ptr);
}

free_swap_fn
free_swap_addr_tu1()
{
  return &cxx14::swap;
}

member_swap_fn
member_swap_addr_tu1()
{
  return &cxx14::exception_ptr::swap;
}

int
odr_counter_tu1()
{
  return odr_static_counter();
}

void
ep_signature_lock_tu1()
{
  // 编译期锁：唯一公共壳的公开签名（返回类型 / 成员函数指针 / 自由函数）。
  current_fn cur = &cxx14::current_exception;
  member_swap_fn swap_member = &cxx14::exception_ptr::swap;
  free_swap_fn swap_free = &cxx14::swap;
  (void)cur;
  (void)swap_member;
  (void)swap_free;
}

} // namespace cross_ep
