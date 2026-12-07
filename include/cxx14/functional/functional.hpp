// ===========================================================================
// cxx14/functional/functional.hpp —— 函数对象模块聚合头（GCC 6.4 C++14 分支改造）
//
// 本文件是函数对象模块的唯一公共聚合入口：伞头 <cxx14/cxx14.hpp> 经本头引入
// 函数对象全家、适配器与 <functional> 公开设施。按 GCC 6.4 <functional> /
// bits/stl_function.h 的 C++14 分支逐段改造，C++98 词汇替换矩阵见
// docs/cxx14差分-02-STL.md。
//
// 聚合内容（按 GCC 头文件顺序）：
//   function_objects.hpp  函数对象（算术/比较/逻辑/位运算 + 透明比较/逻辑形态）
//   invoke.hpp            invoke / __invoke（C++14 内部 __invoke 的公开等价物）
//   reference_wrapper.hpp reference_wrapper / ref / cref（全库唯一实现）
//   mem_fn.hpp            mem_fn / _Mem_fn
//   bind.hpp              bind / _Bind / _Bind_result / placeholders
//   function.hpp          function / bad_function_call
// ===========================================================================
#ifndef _CXX14_FUNCTIONAL_FUNCTIONAL_HPP
#define _CXX14_FUNCTIONAL_FUNCTIONAL_HPP 1


#include <cxx14/functional/function_objects.hpp>
#include <cxx14/functional/result_of.hpp>
#include <cxx14/functional/invoke.hpp>
#include <cxx14/functional/reference_wrapper.hpp>
#include <cxx14/functional/mem_fn.hpp>
#include <cxx14/functional/bind.hpp>
#include <cxx14/functional/function.hpp>

// ---------------------------------------------------------------------------
// 公开面（v8.1 P0：CXX14 参考项目吸收 + 未来改进清单 #2）
//
// `cxx14::result_of<F(Args...)>` 是 C++14 的公开标准名（[meta.trans.other]），
// 不再是内部契约。本库按 TR1 弱结果类型口径实现（C++98 无 decltype）：
//   * 函数对象：取 F 的 `result_type`；
//   * 函数/函数指针/成员函数指针：由类型本身推导；
//   * 成员数据指针（PMD）：C++14 INVOKE 语义给 `_Res&`；
//   * reference_wrapper<T>：委托底层 T 的弱结果类型；
//   * 无 result_type 的对象：**没有** `::type`（SFINAE 干净失败，可探测）。
// 与 std 的差异（B 类边界，见 docs/test-contract/functional.md #53）：
//   * 实参类型不参与推导（C++14 由表达式推导）；
//   * C++98 无 alias template，故不提供 C++14 的 `result_of_t` 别名
//     （等价写法 `typename cxx14::result_of<...>::type`）；
//   * 纯 C++98：`result_of<F(int)>` 的签名按「函数类型」写成 `F(int)`，
//     引用/const 可调用体经 remove_reference 处理。
// ---------------------------------------------------------------------------
namespace cxx14
{

using detail::functional::result_of;

// ---------------------------------------------------------------------------
// owner 内部契约（非 std 公共 API；跨模块只允许经本聚合头使用）
// future/async 需要 C++98 版 result_of 与 weak-result 检测；它们定义在
// detail/functional（不属于标准公开面），这里显式公开为内部契约，
// 避免消费方直接引用 detail::functional::*。using-declaration 绑定同一实体。
// ---------------------------------------------------------------------------
namespace functional_contract
{

using detail::functional::result_of;
using detail::functional::_Weak_has;

} // namespace functional_contract
} // namespace cxx14

#endif // _CXX14_FUNCTIONAL_FUNCTIONAL_HPP
