#ifndef CXX14_DETAIL_NULLPTR_OBJ_HPP
#define CXX14_DETAIL_NULLPTR_OBJ_HPP 1

// ===========================================================================
// cxx14/detail/platform/support/nullptr_obj.hpp —— C++98 侧 nullptr 替身对象（内部实现头）
//
// 背景：GCC 原文的 unique_ptr 代码里大量使用 `nullptr`（C++11 关键字）。
// C++98 没有该关键字，本库用一个**类类型常量对象** `cxx14::nullptr` 冒充：
// 它是 _Nullptr_obj 类型（可隐式转换到任意指针类型），从而 GCC 原文的
//     if (__ptr != nullptr)
//     std::less<pointer>()(__x.get(), nullptr)
// 等行可以逐字保留，且不定义任何宏、不向 std 注入名字。
//
// 为什么单独放在 detail 下、并加 #pragma GCC system_header：
//   GCC 9.1 在 `-std=c++98 -Wall` 下会对“声明名为 nullptr 的标识符”报
//   `-Wc++11-compat`（把 nullptr 当 C++11 关键字的兼容告警）；该诊断在
//   pragma diagnostic 处理之前发出，`#pragma GCC diagnostic ignored` 与
//   `__extension__` 都无法屏蔽（GCC 已知行为）。按 GCC 文档对“实现头”的
//   推荐做法，把这一处声明隔离到独立头并标记 system header，使告警不进入
//   用户编译输出；其它编译器（clang）与 C++11/14 模式不受影响（后者由
//   unique_ptr.hpp 走 std::nullptr_t，不包含本头内容）。
//
// 注意：本头由库内部头包含，消费者不要直接包含（布局守卫 L5）。
// ===========================================================================

#include <cxx14/detail/platform/compiler/compiler.hpp>
CXX14_SYSTEM_HEADER

namespace cxx14
{

#if defined(__cplusplus) && (__cplusplus < 201103L)

struct _Nullptr_obj
{
  template<typename _Tp>
    operator _Tp*() const { return 0; }

  /* MSVC 的 /std:c++14 未开 /Zc:__cplusplus 时 __cplusplus 仍为 199711L，
     会走到本 C++98 替身分支；但本库 smart_ptr 在 C++11+ 的 unique_ptr/
     shared_ptr 比较运算符形参已是 nullptr_t（= decltype(nullptr)），
     需要从替身对象显式转换到 nullptr_t（win11 MSVC 19.51 实测 C2679）。 */
#if CXX14_LANG_VERSION >= 201103L
  operator decltype(nullptr)() const { return nullptr; }
#endif
};

// C++98 下内部链接常量：每个 TU 一份，无 ODR 问题。
//
// 深度扫描：宿主标准库在 C++98/C++03 模式下可能把 nullptr 定义成**宏**
// （libc++ 的 <__config>：`#define nullptr __nullptr`，而 __nullptr 在 clang
// 里是保留关键字，无法当标识符用）。此时不声明名为 nullptr 的对象，只提供
// 宏安全的等价名 null_ptr；本库内部代码的 nullptr 令牌由 ext_shim 映射
// （或宿主的宏展开成空指针），不受影响。
#ifdef nullptr
const _Nullptr_obj null_ptr = _Nullptr_obj();
#elif CXX14_COMPILER_MSVC
// MSVC 在 /std:c++14 下仍把 nullptr 当关键字；不声明同名对象。
const _Nullptr_obj null_ptr = _Nullptr_obj();
#else
const _Nullptr_obj nullptr = _Nullptr_obj();
const _Nullptr_obj null_ptr = _Nullptr_obj();
#endif

#endif // __cplusplus < 201103L

} // namespace cxx14

#endif // CXX14_DETAIL_NULLPTR_OBJ_HPP
