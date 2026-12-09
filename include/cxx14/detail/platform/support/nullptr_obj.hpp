#ifndef CXX14_DETAIL_NULLPTR_OBJ_HPP
#define CXX14_DETAIL_NULLPTR_OBJ_HPP 1

// ===========================================================================
// cxx14/detail/platform/support/nullptr_obj.hpp —— C++98 nullptr 替身对象（内部实现头）
//
// 背景：GCC 原文（unique_ptr / shared_ptr）大量使用 C++11 关键字 nullptr。
// 本库是纯 C++98 实现：库头内部对应位置已改写为空指针常量 0（语义与 C++98
// 完全一致）；本头额外提供一个**类类型常量对象** `cxx14::null_ptr` 供测试与
// 等价写法使用——它是 _Nullptr_obj 类型（可隐式转换到任意指针类型），
//     if (__ptr != cxx14::null_ptr)
//     std::less<pointer>()(__x.get(), cxx14::null_ptr)
// 等写法可表达“与空指针比较”，且不定义任何宏、不向 std 注入名字。
//
// 为什么单独放在 detail 下、并加 #pragma GCC system_header：
//   GCC 9.1 在 `-std=c++98 -Wall` 下会对“声明名为 nullptr 的标识符”报
//   `-Wc++11-compat`；本头因此**不声明**名为 nullptr 的对象，只提供宏安全名
//   null_ptr（纯 C++98 口径，C++14 编译时同样不会与关键字冲突）。
//   标识符 nullptr 的 C++11 兼容告警不会出现；该 pragma 保留用于屏蔽
//   老工具链对内部实现头的其它诊断。
//
// 注意：本头由库内部头包含，消费者不要直接包含（布局守卫 L5）。
// ===========================================================================

#include <cxx14/detail/platform/compiler/compiler.hpp>
CXX14_SYSTEM_HEADER

namespace cxx14
{

// 可隐式转换到任意对象指针/函数指针的空指针替身对象类型。
struct _Nullptr_obj
{
  template<typename _Tp>
    operator _Tp*() const { return 0; }
};

// 内部链接常量：每个 TU 一份，无 ODR 问题。纯 C++98 单一口径，无条件定义；
// 不使用名为 nullptr 的标识符（C++14 编译器下 nullptr 是关键字）。
const _Nullptr_obj null_ptr = _Nullptr_obj();

} // namespace cxx14

#endif // CXX14_DETAIL_NULLPTR_OBJ_HPP
