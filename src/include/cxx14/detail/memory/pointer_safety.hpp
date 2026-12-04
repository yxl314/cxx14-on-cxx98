#ifndef _CXX14_DETAIL_MEMORY_POINTER_SAFETY_HPP
#define _CXX14_DETAIL_MEMORY_POINTER_SAFETY_HPP 1

// ===========================================================================
// cxx14/detail/memory/pointer_safety.hpp —— [util.dynamic.safety]（公共
// <memory> 面，最小 GC / 指针安全钩子）
//
// 来源：GCC 6.4 libstdc++ <memory> C++14 分支 L120-147（20.6.4
// [pointer.safety]；C++11 引入、C++23 起弃用，本库按“移植 GCC 6.4 C++14
// 语义”定位提供）：
//
//   enum class pointer_safety { relaxed, preferred, strict };
//   void declare_reachable(void*);
//   template <typename _Tp> _Tp* undeclare_reachable(_Tp* __p);
//   void declare_no_pointers(char*, size_t);
//   void undeclare_no_pointers(char*, size_t);
//   pointer_safety get_pointer_safety() noexcept;
//
// C++98 改写口径（与 memory 模块“公开头只做 using 转发、实体在
// detail/**”的组织契约一致，公开名字由 memory/memory.hpp 用
// using-declaration 提升到 cxx14 顶层，同 align/pointer_traits）：
//   - `enum class pointer_safety` → 库内 enum-class 模拟惯例
//     `struct pointer_safety { enum _enum { ... }; }`（同 error/errc、
//     concurrency/cv_status/future_errc），保住 `pointer_safety::relaxed`
//     拼写且枚举值保持 0/1/2；额外提供内层 enum 的隐式转换与默认构造，
//     使 C++14 写法
//         pointer_safety ps = get_pointer_safety();
//         ps == pointer_safety::relaxed
//     原样可用。
//   - 已知载体差异（文档化，见 docs/test-contract/memory.md #45）：不是真正
//     scoped enum（可隐式转内层 `_enum`，故与 int 的比较比 C++14 宽松；
//     且可默认构造 = relaxed）；C++98 无 noexcept 语法，按本库惯例不声明
//     （空函数不抛）。
//   - 语义与 GCC 6.4 参考实现逐行一致：本实现只支持 relaxed pointer
//     safety（无 GC 要求），4 个 declare/undeclare 均为空操作；
//     undeclare_reachable 返回传入指针；get_pointer_safety 恒返回 relaxed。
//
// 回归：A-R4-MEMORY-001（修复前 6 个名字在 cxx14 完全缺失）。
// 测试：src/tests/unit/memory/pointer_safety_test.cpp。
// ===========================================================================

#include <cstddef>

namespace cxx14
{
namespace detail
{
namespace memory
{

/// Constants representing the different types of pointer safety.
struct pointer_safety
{
  enum _enum
  {
    relaxed = 0,
    preferred = 1,
    strict = 2
  };

  pointer_safety(_enum __e = relaxed) : _M_e(__e) { }
  operator _enum() const { return _M_e; }

  _enum _M_e;
};

/// Inform a garbage collector that an object is still in use.
inline void
declare_reachable(void*)
{
}

/// Unregister an object previously registered with declare_reachable.
template <typename _Tp>
inline _Tp*
undeclare_reachable(_Tp* __p)
{
  return __p;
}

/// Inform a garbage collector that a region of memory need not be traced.
inline void
declare_no_pointers(char*, std::size_t)
{
}

/// Unregister a range previously registered with declare_no_pointers.
inline void
undeclare_no_pointers(char*, std::size_t)
{
}

/// The type of pointer safety supported by the implementation.
inline pointer_safety
get_pointer_safety()
{
  return pointer_safety::relaxed;
}

} // namespace memory
} // namespace detail
} // namespace cxx14

#endif // _CXX14_DETAIL_MEMORY_POINTER_SAFETY_HPP
