#ifndef CXX14_DETAIL_SMART_PTR_UNWRAP_REF_HPP
#define CXX14_DETAIL_SMART_PTR_UNWRAP_REF_HPP 1

#include <cxx14/detail/platform/compiler/version.hpp>  /* CXX14_COMPILER_MSVC（本头无其它 include，不可依赖包含顺序） */

// ===========================================================================
// cxx14/detail/smart_ptr/unwrap_ref.hpp —— 智能指针工厂的 reference_wrapper 解包
//
// 背景（v8.1 P0：参考项目 CXX14 吸收「工厂支持 ctor(T&)」+ 未来改进清单 #4）
//
//   C++98 移植版工厂（make_shared / allocate_shared / make_unique）按
//   `const A&` 转发实参（C++98 无转发引用）；被构造类型的构造函数要求
//   **非 const 左值引用**（如 `S(int&)`）时无法经工厂构造：
//
//       struct S { explicit S(int&); };
//       cxx14::make_shared<S>(x);        // C++98：const int& 不能绑定 int&
//
//   std 的惯用解法是 `std::ref(x)`（reference_wrapper 解包）；本头给工厂
//   增加同样的解包能力，**不引入 mut_ref 一类新载体**（采纳能力、不采纳形式）。
//
// 机制（为什么只需改工厂入口）
//   工厂 → 私有构造 → inplace 控制块 → allocator construct / variadic::construct
//   这一整条链的形参都是模板推导出的 `const _Ai&`。若在**工厂入口**把
//   `reference_wrapper<T>` 换成一个小格值 `_Ref_arg<T>`（只存 T*），后续所有
//   层自动按 `const _Ref_arg<T>&` 透传；到最终 `new T(args...)` 时由
//   `_Ref_arg<T>::operator T&()` 解包成真正的左值引用。因此不需要 2^N 组
//   const/non-const 重载，也不改变非 wrapper 实参的既有 `const&` 口径。
//
// 边界（B 类，文档见 docs/test-contract/smart_ptr.md S14/U16）：
//   * 仅解包 `reference_wrapper<T>` / `reference_wrapper<const T>`
//     （即 cxx14::ref / cxx14::cref 的产物）；裸左值实参仍按 const& 转发
//     （与 std::make_shared 的直接调用不同：C++98 无法完美转发，这是既有口径）；
//   * tag<T> 移动载体原样透传（不解包、不改变 tag 构造协议）；
//   * 无新增公开 API：ref/cref 仍是 functional 模块的唯一公开入口。
//
// 依赖方向：本头只**前置声明** cxx14::reference_wrapper（定义在
// functional/reference_wrapper.hpp），保持 smart_ptr 模块对 functional 模块
// 无编译期依赖（smart_ptr 聚合头单独包含时仍自足）。
// ===========================================================================

namespace cxx14
{

// 定义见 <cxx14/functional/reference_wrapper.hpp>；这里只前置声明用于
// 偏特化匹配。实例化 _Unwrap_ref<reference_wrapper<T>> 的函数体时该类型
// 必然已完整（用户使用 cxx14::ref/cref 前已包含 functional 模块）。
template <typename _Tp>
class reference_wrapper;

namespace detail
{
namespace smart_ptr
{

// ---------------------------------------------------------------------------
// _Ref_arg<T>：reference_wrapper<T> 的工厂侧承载格值。
//
// 只含一个 T*，可拷贝；`operator T&() const` 在最终构造点解包。
// T 可为 const 限定（cref 场景 → 解包为 const T&）。
// 构造点用 `explicit` 防隐式转换污染其他重载；解包运算符刻意**非 explicit**
// （placement-new 构造目标类型时按隐式转换取引用）。
// ---------------------------------------------------------------------------
template <typename _Tp>
class _Ref_arg
{
public:
  explicit _Ref_arg(_Tp& __t) : _M_p(&__t) { }

  // 解包：返回被引用对象的左值引用（const _Ref_arg& 也能解包到可写 T&，
  // 因为被引用对象本身不是 const —— 与 reference_wrapper<T>::get() 同口径）。
  operator _Tp&() const { return *_M_p; }

private:
  _Tp *_M_p;
};

// ---------------------------------------------------------------------------
// _Unwrap_ref<A>：
//   * A 为 reference_wrapper<T> → type = _Ref_arg<T>，apply 返回格值；
//   * 其它 A（含 tag<T>、普通 const 左值）→ type = A，apply 原样按 const& 透传。
// `apply` 的返回类型在不同特化下不同（引用 / 格值），调用点按模板推导工作。
// ---------------------------------------------------------------------------
#if CXX14_COMPILER_MSVC
/* C4180 说明：标准 [dcl.fct]/7 规定函数类型上的 cv 限定被忽略（合法）；
 * MSVC /W4 仍对此给信息性告警。本段模板按标准显式支持函数类型实参，
 * 故定点抑制（仅 MSVC、仅本段，非全局关告警）。 */
# pragma warning(push)
# pragma warning(disable: 4180)
#endif
template <typename _A>
struct _Unwrap_ref
{
  typedef _A type;

  static const _A &
  apply(const _A &__a)
  {
    return __a;
  }
};

#if CXX14_COMPILER_MSVC
# pragma warning(pop)
#endif
template <typename _Tp>
struct _Unwrap_ref<reference_wrapper<_Tp> >
{
  typedef _Ref_arg<_Tp> type;

  static type
  apply(const reference_wrapper<_Tp> &__r)
  {
    return type(__r.get());
  }
};

} // namespace smart_ptr
} // namespace detail
} // namespace cxx14

#endif // CXX14_DETAIL_SMART_PTR_UNWRAP_REF_HPP
