// ===========================================================================
// cxx14/functional/function.hpp —— C++98 版 function / bad_function_call
//
// 来源：src/third_party/gcc-6.4/include/c++/6/functional（C++14 分支）
//       第 1427-2239 行：bad_function_call / _Nocopy_types / _Any_data /
//       _Manager_operation / _Function_base（含 _Base_manager/_Ref_manager）/
//       _Function_handler / function<_Res(_ArgTypes...)> / 比较与 swap。
// C++98 词汇替换（见 docs/cxx14差分-02-STL.md）：
//   * function<_Res(_ArgTypes...)> 变参 -> 0~8 元定长特化；
//   * _M_invoker 的变参类型 -> 按元数定长函数指针；
//   * 小对象优化（__is_location_invariant 判定）在 C++98 无
//     is_trivially_copyable，统一走堆存储（_Any_data/_Base_manager/
//     _M_manager 结构保留，仅 __stored_locally 恒 false；见文档）；
//   * function(function&&) -> tag<function> 重载（O(1) 接管 _M_functor）；
//   * noexcept/constexpr/= delete/std::forward 删除或改 tag/rvalue；
//   * RTTI 目标查询 target/target_type 保留（typeid 可用；无 RTTI 配置见文档）。
//
// B 边界（docs/cxx14模拟-02-STL.md §4 “function 需类型擦除（自研）”）：本实现
//   保留 GCC 的 _Any_data/_Manager_operation/_Function_handler 类型擦除结构，但
//   C++98 无 is_trivially_copyable，无法判定“可就地存储”，因此 `__stored_locally`
//   恒为 false —— **每个 function 对象的可调用体一律堆分配（无 SBO）**：
//   存储成本 = 一次 new；拷贝 = 深拷贝（再一次 new）；调用 = 一次间接跳转。
//   与 C++14 的差异仅限性能/内存（语义：调用、拷贝、tag 移动、空态、
//   bad_function_call 一致）。移动构造/赋值走 tag<function> 的 O(1) 接管。
// ===========================================================================
#ifndef _CXX14_FUNCTIONAL_FUNCTION_HPP
#define _CXX14_FUNCTIONAL_FUNCTION_HPP 1

// GCC 4.4 的 -Wstrict-aliasing 对 GCC 原始 _Any_data/_Nocopy_types 的**类型双关**
// （GCC 6.4 源码即如此，libstdc++ 头作为系统头会把该告警屏蔽）会误报；本移植头
// 是用户头，故仅在 GCC < 4.6 上把本文件标记为 system header，定点屏蔽该误报
// （与 detail/ext_shim_end.hpp、container/priority_queue.hpp 的既有做法一致；
// GCC 4.6+ / clang 不受影响、仍按普通头参与全部告警检查）。
#include <cxx14/detail/platform/platform.hpp>

#if CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION < 4006
CXX14_SYSTEM_HEADER
#endif

#include <cstddef>
#include <new>
#include <typeinfo>
#include <exception>
#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/functional/result_of.hpp>
#include <cxx14/functional/invoke.hpp>
#include <cxx14/functional/reference_wrapper.hpp>
#include <cxx14/functional/mem_fn.hpp>
#include <cxx14/functional/detail/arity_macros.hpp>

namespace cxx14
{

// GCC functional 第 1427-1438 行
class bad_function_call : public ::std::exception
{
public:
  virtual ~bad_function_call() throw() { }

  virtual const char*
  what() const throw()
  {
    return "bad_function_call";
  }
};

// GCC functional 第 1441-1444 行
template <typename _Tp>
struct __is_location_invariant : public false_type
{
};

class _Undefined_class;

// GCC functional 第 1446-1460 行
union _Nocopy_types
{
  void* _M_object;
  const void* _M_const_object;
  void (*_M_function_pointer)();
  void (_Undefined_class::*_M_member_pointer)();
};

// GCC functional 第 1462-1483 行
union _Any_data
{
  void*
  _M_access()
  {
    return &_M_pod_data[0];
  }

  const void*
  _M_access() const
  {
    return &_M_pod_data[0];
  }

  template <typename _Tp>
  _Tp&
  _M_access()
  {
    return *static_cast<_Tp*>(_M_access());
  }

  template <typename _Tp>
  const _Tp&
  _M_access() const
  {
    return *static_cast<const _Tp*>(_M_access());
  }

  _Nocopy_types _M_unused;
  // pod 存储被 _M_access<T>() 以任意 T* 访问；GCC 4.4 的 -Wstrict-aliasing
  // 对 union 内字节数组的类型双关会误报，加 may_alias 表明这是有意的类型双关
  // （GCC/Clang 均支持该属性；语义与 GCC 6.4 _Any_data 一致）。
  char _M_pod_data[sizeof(_Nocopy_types)] CXX14_ATTRIBUTE_MAY_ALIAS;
};

// GCC functional 第 1475-1483 行
enum _Manager_operation
{
  __get_type_info,
  __get_functor_ptr,
  __clone_functor,
  __destroy_functor
};

// GCC functional 第 1485-1491 行
template <typename _Tp>
struct _Simple_type_wrapper
{
  _Simple_type_wrapper(_Tp __value) : __value(__value) { }

  _Tp __value;
};

template <typename _Tp>
struct __is_location_invariant<_Simple_type_wrapper<_Tp> >
    : public __is_location_invariant<_Tp>
{
};

// GCC functional 第 1500-1523 行
template <typename _Functor>
inline _Functor&
__callable_functor(_Functor& __f)
{
  return __f;
}

// reference_wrapper 包裹“成员指针”变量时，间接层不是可调用体：
// 先 mem_fn 适配再调用（GCC 6.4 functional:1525 同款 __callable_functor 重载）。
template <typename _Member, typename _Class>
inline detail::functional::_Mem_fn<_Member _Class::*>
__callable_functor(_Member _Class::*& __p)
{
  return ::cxx14::mem_fn(__p);
}

template <typename _Member, typename _Class>
inline detail::functional::_Mem_fn<_Member _Class::*>
__callable_functor(_Member _Class::* const& __p)
{
  return ::cxx14::mem_fn(__p);
}

// C++98 无引用折叠：function 的形参类型 _A1 可能是引用类型（如 int&），
// 直接声明 _A1& 会形成“引用的引用”。_Fn_arg 负责引用形态归一（等价于
// GCC 原文转发引用在 C++98 的定长替代）。
//
// 语义（BUG-FUNCTIONAL-004 修复，对齐 GCC 6.4 functional:2094 的
// `_Res operator()(_ArgTypes... __args) const`）：
//   * 非引用形参 _Tp（按值）      -> 按值 _Tp（接受右值/const 左值，与 std 一致）
//   * 左值引用形参 _Tp& / const 引用 -> 原引用类型（不复制、保持绑定语义）
// 早先实现把非引用形参也归成 _Tp&，导致 function<int(int)>::operator()(int&)
// 无法用字面量调用（std 允许），见 reports/functional.md BUG-FUNCTIONAL-004。
namespace detail
{
namespace functional
{
template <typename _Tp>
struct _Fn_arg
{
  typedef _Tp type;
};

template <typename _Tp>
struct _Fn_arg<_Tp&>
{
  typedef _Tp& type;
};

// ---------------------------------------------------------------------------
// __is_lvalue_callable：C++14 Lvalue-Callable 约束的 C++98 表达式 SFINAE 探针
// （[func.wrap.func.con]/[func.require]；供 function 模板构造/赋值使用）
//
// 判定 = 「INVOKE(declval<F&>(), declval<Arg>()...) 良构」
//        && 「R 为 void，或调用结果可**隐式转换**到 R」。
// 调用形态按 function 的 handler 分派保持一致：
//   * 普通可调用体：直接调用表达式（不要求 result_type —— 无 result_type 的
//     函数对象仍可构造，见 reports/functional.md 文档化边界）；
//   * 成员指针（函数/数据）：经 cxx14::mem_fn 做 INVOKE 探测（与成员指针 handler
//     的 mem_fn 调用形态一致；数据成员指针返回 R&/const R&）；
//   * reference_wrapper<G>：handler 会解引用后直接调用 G（即使 G 无 result_type），
//     故按「解引用后 G 可调用 / G 为成员指针时经 mem_fn」探测。
// C++98 边界：非引用形参的实参探测用 `const Arg&` 近似 C++14 的右值
// declval<Arg>()；引用形参保持原引用类型。故“非 const 左值引用形参 + 按值实参”
// 的调用与 std 一样被拒绝（见 reports/fix-tb-functional-01.md）。
// 探针全部在 sizeof 未求值上下文，仅在模板形参替换时求值 → 失败是干净 SFINAE。
// ---------------------------------------------------------------------------

// 结果落点：只声明不定义，用于“调用结果能否隐式转换到 R”的探针。
template <typename _R>
struct _Lvalue_callable_sink
{
  static void _S_take(_R);
};

// 实参探测形态：非引用形参用 `const Arg&` 近似 C++14 的右值 declval<Arg>()；
// 引用形参保持原引用类型（避免 add_const<T&> 后再加 & 形成引用的引用）。
template <typename _Tp>
struct _Lvalue_arg_probe
{
  typedef const _Tp &type;
};

template <typename _Tp>
struct _Lvalue_arg_probe<_Tp &>
{
  typedef _Tp &type;
};

// 调用形态：0=普通可调用体直接调用；1=成员指针经 mem_fn；
//           2=reference_wrapper 解引用后直接调用；3=reference_wrapper 包成员指针。
template <typename _F, bool _IsRefWrap = _Invoke_is_refwrap<_F>::value>
struct _Lvalue_call_form;

template <typename _F>
struct _Lvalue_call_form<_F, false>
{
  enum
  {
    value = is_member_pointer<_F>::value ? 1 : 0
  };
};

template <typename _F>
struct _Lvalue_call_form<_F, true>
{
  typedef typename _F::type _Underlying;
  enum
  {
    value = is_member_pointer<_Underlying>::value ? 3 : 2
  };
};

// 编译器门控（v7 六机可编译底线；task-214）：
// task-195/200 的成员指针精确探针把「(对象 .* 成员指针)(实参...)」放进 sizeof
// 未求值上下文做 SFINAE；该形式不可移植：
//   * g++ 4.4.7（centos6）：hard error "invalid use of non-static member function"
//   * MSVC 19.51（win11）：正例探针被判 false → C2665（构造模板被 SFINAE 掉）
// 现代编译器（GCC>=5 / clang / 其它）实测精确（A-FUNCTIONAL-W2-001/002 矩阵
// 与 std 一致；g++5.4 亦正常）。
// 故按编译器精确回退：
//   * MSVC（含 clang-cl，_MSC_VER 优先判定）
//   * 真老 GCC（__GNUC__ < 5.0 且 !__clang__；clang 伪装 __GNUC__=4.2 必须排除）
//     → 门控-only 保守探针（只做对象类别 + 元数判定，不展开成员访问表达式；
//       is_constructible 为宽松近似，B 类编译期边界，构造错误仍在库内/用户代码层）
// 其余编译器 → 精确表达式探针。
#ifndef CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
#if CXX14_COMPILER_MSVC
#define CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE 1
#elif CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION < 5000
#define CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE 1
#else
#define CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE 0
#endif
#endif

// —— 成员指针 INVOKE 探针（A-FUNCTIONAL-W2-001 / W2-002 修复）——
//
// 旧探针 `mem_fn(declval<_U&>())(args...)` 的 _Mem_fn::operator() 在 C++98 下
// 无 SFINAE 约束（错误只在函数体实例化时出现），故“未绑定对象的 PMF”也恒良构
// → 约束误报 true（A-FUNCTIONAL-W2-001）。
// 改用 `cxx14::invoke(成员指针, 形参...)` 仍不能判定：invoke 的 C++98 通用成员
// 函数指针前转重载对**任意实参个数**均声明良构（A-FUNCTIONAL-W2-002 残缺陷根因）。
// 故 form 1/3 的 n 元探针改用**直接成员访问调用表达式**（与 _Mem_fn 实际执行体
// 一致，C++98 可表达，未求值上下文）：
//     PMF: (对象表达式 .* declval<PMF&>())(declval<其余形参探测类型>()...)
//     PMD: (对象表达式 .* declval<PMD&>())            // 仅对象 1 个实参
// 对象表达式按对象类别归一：类/派生对象 → 探测引用本身；指针/智能指针 → 解引用；
// reference_wrapper → get()。对象 cv、成员指针 cv 与实参可转换性全部交给表达式
// 本身判定（不再 remove_cv 丢 cv、不再受通用前转重载干扰）。

// 成员指针类型（form 1 本身；form 3 为 reference_wrapper 的底层类型）。
template <int _Form, typename _F>
struct _Lvalue_probe_memptr;

template <typename _F>
struct _Lvalue_probe_memptr<1, _F>
{
  typedef _F type;
};

template <typename _F>
struct _Lvalue_probe_memptr<3, _F>
{
  typedef typename _F::type type;
};

template <typename _Tp>
struct _Lvalue_has_element_type
{
  template <typename _U>
  static char _S_test(char (*)[sizeof(typename _U::element_type *)]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_Tp>(0)) == 1;
};

template <typename _Class, typename _Tp>
struct _Lvalue_obj_same_or_derived
    : public integral_constant<
          bool, is_same<typename remove_cv<_Tp>::type, _Class>::value ||
                    is_base_of<_Class, typename remove_cv<_Tp>::type>::value>
{
};

// 智能指针（带 element_type）档：element_type 须为目标类/派生类。
template <typename _Class, typename _Tp,
          bool = _Lvalue_has_element_type<_Tp>::value>
struct _Lvalue_obj_elem
{
  static const bool value = false;
};

template <typename _Class, typename _Tp>
struct _Lvalue_obj_elem<_Class, _Tp, true>
    : public _Lvalue_obj_same_or_derived<_Class, typename _Tp::element_type>
{
};

template <typename _Class, typename _Tp,
          bool _IsPtr = is_pointer<_Tp>::value,
          bool _IsRefWrap = _Invoke_is_refwrap<_Tp>::value>
struct _Lvalue_obj_kind
    : public _Lvalue_obj_same_or_derived<_Class, _Tp>
{
};

template <typename _Class, typename _Tp>
struct _Lvalue_obj_kind<_Class, _Tp, true, false>
    : public _Lvalue_obj_same_or_derived<
          _Class, typename remove_pointer<_Tp>::type>
{
};

template <typename _Class, typename _Tp>
struct _Lvalue_obj_kind<_Class, _Tp, false, true>
    : public _Lvalue_obj_same_or_derived<_Class, typename _Tp::type>
{
};

// _ProbeArg 为 function 形参的探测类型（非引用形参 -> const Arg&，引用形参 -> Arg&）。
template <typename _MemPtr, typename _ProbeArg>
struct _Lvalue_obj_ok
{
  typedef typename remove_reference<_ProbeArg>::type _Obj0;
  typedef typename remove_cv<_Obj0>::type _Obj;
  typedef typename _Memobj_class<_MemPtr>::type _Class;
  static const bool value =
      _Lvalue_obj_kind<_Class, _Obj>::value ||
      _Lvalue_obj_elem<_Class, _Obj>::value;
};

// 函数实参数（_M）与成员指针元数是否匹配：PMF 需“对象 + 自身形参”个数吻合
// （变参成员函数按 <= 近似）；成员数据指针只接受对象一个实参。
// 元数直接取 _Mem_fn_traits<PMF> 的 __arity/__vararg（避免再用未约束表达式）。
template <typename _MemPtr, int _M,
          bool _IsMemFun = is_member_function_pointer<_MemPtr>::value>
struct _Lvalue_arity_ok
{
  static const bool value = (_M == 1); // 成员数据指针：仅对象实参
};

template <typename _MemPtr, int _M>
struct _Lvalue_arity_ok<_MemPtr, _M, true>
    : public integral_constant<
          bool, _Mem_fn_traits<_MemPtr>::__vararg::value
                    ? (static_cast<int>(
                           _Mem_fn_traits<_MemPtr>::__arity::value) <= _M - 1)
                    : (static_cast<int>(
                           _Mem_fn_traits<_MemPtr>::__arity::value) == _M - 1)>
{
};


#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE

// 成员指针实参的“对象表达式”探测类型：按值形参用非 const 左值近似 C++14 的右值
// declval<Arg>()（非 const 成员函数可作用于右值；const 引用形参原样保留）。
template <typename _Tp>
struct _Lvalue_mem_arg_probe
{
  typedef _Tp &type;
};

template <typename _Tp>
struct _Lvalue_mem_arg_probe<_Tp &>
{
  typedef _Tp &type;
};

template <typename _Tp>
struct _Lvalue_mem_arg_probe<const _Tp &>
{
  typedef const _Tp &type;
};

// 对象类别标签（与 _Lvalue_obj_ok 的合法类别同构）。
template <int _Kind>
struct _Lvalue_obj_expr_tag
{
};

// 成员指针形态标签（true=PMF 调用表达式；false=PMD 仅对象访问）。
template <bool _IsMemFun>
struct _Lvalue_mem_tag
{
};

// INVOKE 目标提取：form 1 = 成员指针左值本身；form 3 = reference_wrapper::get()。
// 只声明不定义（仅未求值上下文）。
template <int _Form>
struct _Lvalue_mem_target_tag
{
};

template <typename _U>
_U &
_Lvalue_mem_target(_Lvalue_mem_target_tag<1>, _U &__u);

template <typename _U>
typename _U::type &
_Lvalue_mem_target(_Lvalue_mem_target_tag<3>, _U &__u);

// 对象表达式返回类型（cv 保持：const 对象/指向 const 的指针 → 相应 const 引用）。
template <typename _ProbeArg, int _Kind>
struct _Lvalue_obj_ref_type;

template <typename _ProbeArg>
struct _Lvalue_obj_ref_type<_ProbeArg, 0>
{
  typedef _ProbeArg &type; // 类/派生对象：引用本身（cv 保持）
};

template <typename _ProbeArg>
struct _Lvalue_obj_ref_type<_ProbeArg, 1>
{
  typedef typename remove_pointer<_ProbeArg>::type &type; // *p（pointee cv 保持）
};

template <typename _ProbeArg>
struct _Lvalue_obj_ref_type<_ProbeArg, 2>
{
  typedef typename _ProbeArg::type &type; // .get()
};

template <typename _ProbeArg>
struct _Lvalue_obj_ref_type<_ProbeArg, 3>
{
  typedef typename _ProbeArg::element_type &type; // *p（智能指针）
};

// 只声明不定义：仅在未求值上下文中取对象引用。形参用 `_ProbeArg&` 推导以
// 保留 cv（按值推导会丢 const/volatile，导致 cv 兼容性误判）。
template <int _Kind, typename _ProbeArg>
typename _Lvalue_obj_ref_type<_ProbeArg, _Kind>::type
_Lvalue_obj_ref(_Lvalue_obj_expr_tag<_Kind>, _ProbeArg &__o);

// 对象类别判定（与 _Lvalue_obj_ok 的“类别 + 类匹配”门控配合；门控 false 时
// 不实例化表达式）：0=类/派生、1=指针、2=reference_wrapper、
// 3=带 element_type 的智能指针（B 类扩展）、-1=其它。
template <typename _Class, typename _Tp,
          bool = _Lvalue_has_element_type<_Tp>::value>
struct _Lvalue_obj_cat_class
{
  enum
  {
    value = _Lvalue_obj_same_or_derived<_Class, _Tp>::value ? 0 : -1
  };
};

template <typename _Class, typename _Tp>
struct _Lvalue_obj_cat_class<_Class, _Tp, true>
{
  enum
  {
    value = 3
  };
};

template <typename _Class, typename _Tp,
          bool _IsPtr = is_pointer<_Tp>::value,
          bool _IsRefWrap = _Invoke_is_refwrap<_Tp>::value>
struct _Lvalue_obj_cat_impl
    : public _Lvalue_obj_cat_class<_Class, _Tp>
{
};

template <typename _Class, typename _Tp>
struct _Lvalue_obj_cat_impl<_Class, _Tp, true, false>
{
  enum
  {
    value = 1
  };
};

template <typename _Class, typename _Tp>
struct _Lvalue_obj_cat_impl<_Class, _Tp, false, true>
{
  enum
  {
    value = 2
  };
};

template <typename _MemPtr, typename _ProbeArg>
struct _Lvalue_obj_cat
{
  typedef typename remove_cv<
      typename remove_reference<_ProbeArg>::type>::type _Tp;
  typedef typename _Memobj_class<_MemPtr>::type _Class;
  enum
  {
    value = _Lvalue_obj_cat_impl<_Class, _Tp>::value
  };
};


#endif // !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE

// —— 0 元 ——
template <int _Form, typename _F, typename _R>
struct _Lvalue_call_probe_0;

template <typename _F, typename _R>
struct _Lvalue_call_probe_0<0, _F, _R>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((declval<_U &>()(), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R>
struct _Lvalue_call_probe_0<1, _F, _R>
{
  static const bool value = false; // 无调用实参 → 成员指针无对象可 INVOKE
};

#else
template <typename _F, typename _R>
struct _Lvalue_call_probe_0<1, _F, _R>
{
  static const bool value = false; // 无调用实参 → 成员指针无对象可 INVOKE
};
#endif

template <typename _F, typename _R>
struct _Lvalue_call_probe_0<2, _F, _R>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((declval<_U &>().get()(), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R>
struct _Lvalue_call_probe_0<3, _F, _R>
{
  static const bool value = false; // 无调用实参 → 成员指针无对象可 INVOKE
};

#else
template <typename _F, typename _R>
struct _Lvalue_call_probe_0<3, _F, _R>
{
  static const bool value = false; // 无调用实参 → 成员指针无对象可 INVOKE
};
#endif

template <bool _IsVoid, int _Form, typename _F, typename _R>
struct _Lvalue_conv_probe_0
{
  static const bool value = true; // R 为 void：只要求调用良构
};

template <typename _F, typename _R>
struct _Lvalue_conv_probe_0<false, 0, _F, _R>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
                              declval<_U &>()()), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R>
struct _Lvalue_conv_probe_0<false, 1, _F, _R>
{
  static const bool value = false; // 无调用实参 → 成员指针无对象可 INVOKE
};

#else
template <typename _F, typename _R>
struct _Lvalue_conv_probe_0<false, 1, _F, _R>
{
  static const bool value = false; // 无调用实参 → 成员指针无对象可 INVOKE
};
#endif

template <typename _F, typename _R>
struct _Lvalue_conv_probe_0<false, 2, _F, _R>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
                              declval<_U &>().get()()), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R>
struct _Lvalue_conv_probe_0<false, 3, _F, _R>
{
  static const bool value = false; // 无调用实参 → 成员指针无对象可 INVOKE
};

#else
template <typename _F, typename _R>
struct _Lvalue_conv_probe_0<false, 3, _F, _R>
{
  static const bool value = false; // 无调用实参 → 成员指针无对象可 INVOKE
};
#endif

template <typename _F, typename _R>
struct __is_lvalue_callable_0
    : public integral_constant<
          bool,
          _Lvalue_call_probe_0<_Lvalue_call_form<_F>::value, _F,
                                 _R>::value &&
              _Lvalue_conv_probe_0<is_void<_R>::value,
                                     _Lvalue_call_form<_F>::value, _F,
                                     _R>::value>
{
};



#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
// —— 1 元成员指针探针（form 1：成员指针 / form 3：reference_wrapper<成员指针>）——
template <bool _ObjOk, int _Form, typename _F, typename _R, typename _A1>
struct _Lvalue_call_invoke_1
{
  static const bool value = false; // 对象类别/元数无效：不实例化成员访问表达式
};

template <int _Form, typename _F, typename _R, typename _A1>
struct _Lvalue_call_invoke_1<true, _Form, _F, _R, _A1>
{
  typedef typename _Lvalue_probe_memptr<_Form, _F>::type _MemPtr;
  enum
  {
    _IsMemFun = is_member_function_pointer<_MemPtr>::value,
    _ObjCat = _Lvalue_obj_cat<_MemPtr,
                              typename _Lvalue_mem_arg_probe<_A1>::type>::value
  };

  // PMF：直接成员调用表达式（对象 + 自身形参）
  template <typename _U>
  static char
  _S_test(char (*)[sizeof(((_Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>()))(), 0))],
          _Lvalue_mem_tag<true>);
  // PMD：仅对象访问（元数门控保证 _M == 1）
  template <typename _U>
  static char
  _S_test(char (*)[sizeof(((_Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>())), 0))],
          _Lvalue_mem_tag<false>);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value =
      sizeof(_S_test<_F>(0, _Lvalue_mem_tag<_IsMemFun>())) == 1;
};

template <bool _ObjOk, int _Form, typename _F, typename _R, typename _A1>
struct _Lvalue_conv_invoke_1
{
  static const bool value = false; // 对象类别/元数无效：不实例化成员访问表达式
};

template <int _Form, typename _F, typename _R, typename _A1>
struct _Lvalue_conv_invoke_1<true, _Form, _F, _R, _A1>
{
  typedef typename _Lvalue_probe_memptr<_Form, _F>::type _MemPtr;
  enum
  {
    _IsMemFun = is_member_function_pointer<_MemPtr>::value,
    _ObjCat = _Lvalue_obj_cat<_MemPtr,
                              typename _Lvalue_mem_arg_probe<_A1>::type>::value
  };

  // PMF：调用结果须可隐式转换到 R
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
      (_Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>()))()), 0))],
          _Lvalue_mem_tag<true>);
  // PMD：对象访问结果须可隐式转换到 R
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
      _Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>())), 0))],
          _Lvalue_mem_tag<false>);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value =
      sizeof(_S_test<_F>(0, _Lvalue_mem_tag<_IsMemFun>())) == 1;
};

// —— 2 元成员指针探针（form 1：成员指针 / form 3：reference_wrapper<成员指针>）——
template <bool _ObjOk, int _Form, typename _F, typename _R, typename _A1, typename _A2>
struct _Lvalue_call_invoke_2
{
  static const bool value = false; // 对象类别/元数无效：不实例化成员访问表达式
};

template <int _Form, typename _F, typename _R, typename _A1, typename _A2>
struct _Lvalue_call_invoke_2<true, _Form, _F, _R, _A1, _A2>
{
  typedef typename _Lvalue_probe_memptr<_Form, _F>::type _MemPtr;
  enum
  {
    _IsMemFun = is_member_function_pointer<_MemPtr>::value,
    _ObjCat = _Lvalue_obj_cat<_MemPtr,
                              typename _Lvalue_mem_arg_probe<_A1>::type>::value
  };

  // PMF：直接成员调用表达式（对象 + 自身形参）
  template <typename _U>
  static char
  _S_test(char (*)[sizeof(((_Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>()))(declval<typename _Lvalue_mem_arg_probe<_A2>::type>()), 0))],
          _Lvalue_mem_tag<true>);
  // PMD：仅对象访问（元数门控保证 _M == 1）
  template <typename _U>
  static char
  _S_test(char (*)[sizeof(((_Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>())), 0))],
          _Lvalue_mem_tag<false>);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value =
      sizeof(_S_test<_F>(0, _Lvalue_mem_tag<_IsMemFun>())) == 1;
};

template <bool _ObjOk, int _Form, typename _F, typename _R, typename _A1, typename _A2>
struct _Lvalue_conv_invoke_2
{
  static const bool value = false; // 对象类别/元数无效：不实例化成员访问表达式
};

template <int _Form, typename _F, typename _R, typename _A1, typename _A2>
struct _Lvalue_conv_invoke_2<true, _Form, _F, _R, _A1, _A2>
{
  typedef typename _Lvalue_probe_memptr<_Form, _F>::type _MemPtr;
  enum
  {
    _IsMemFun = is_member_function_pointer<_MemPtr>::value,
    _ObjCat = _Lvalue_obj_cat<_MemPtr,
                              typename _Lvalue_mem_arg_probe<_A1>::type>::value
  };

  // PMF：调用结果须可隐式转换到 R
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
      (_Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>()))(declval<typename _Lvalue_mem_arg_probe<_A2>::type>())), 0))],
          _Lvalue_mem_tag<true>);
  // PMD：对象访问结果须可隐式转换到 R
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
      _Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>())), 0))],
          _Lvalue_mem_tag<false>);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value =
      sizeof(_S_test<_F>(0, _Lvalue_mem_tag<_IsMemFun>())) == 1;
};

// —— 3 元成员指针探针（form 1：成员指针 / form 3：reference_wrapper<成员指针>）——
template <bool _ObjOk, int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3>
struct _Lvalue_call_invoke_3
{
  static const bool value = false; // 对象类别/元数无效：不实例化成员访问表达式
};

template <int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3>
struct _Lvalue_call_invoke_3<true, _Form, _F, _R, _A1, _A2, _A3>
{
  typedef typename _Lvalue_probe_memptr<_Form, _F>::type _MemPtr;
  enum
  {
    _IsMemFun = is_member_function_pointer<_MemPtr>::value,
    _ObjCat = _Lvalue_obj_cat<_MemPtr,
                              typename _Lvalue_mem_arg_probe<_A1>::type>::value
  };

  // PMF：直接成员调用表达式（对象 + 自身形参）
  template <typename _U>
  static char
  _S_test(char (*)[sizeof(((_Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>()))(declval<typename _Lvalue_mem_arg_probe<_A2>::type>(), declval<typename _Lvalue_mem_arg_probe<_A3>::type>()), 0))],
          _Lvalue_mem_tag<true>);
  // PMD：仅对象访问（元数门控保证 _M == 1）
  template <typename _U>
  static char
  _S_test(char (*)[sizeof(((_Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>())), 0))],
          _Lvalue_mem_tag<false>);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value =
      sizeof(_S_test<_F>(0, _Lvalue_mem_tag<_IsMemFun>())) == 1;
};

template <bool _ObjOk, int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3>
struct _Lvalue_conv_invoke_3
{
  static const bool value = false; // 对象类别/元数无效：不实例化成员访问表达式
};

template <int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3>
struct _Lvalue_conv_invoke_3<true, _Form, _F, _R, _A1, _A2, _A3>
{
  typedef typename _Lvalue_probe_memptr<_Form, _F>::type _MemPtr;
  enum
  {
    _IsMemFun = is_member_function_pointer<_MemPtr>::value,
    _ObjCat = _Lvalue_obj_cat<_MemPtr,
                              typename _Lvalue_mem_arg_probe<_A1>::type>::value
  };

  // PMF：调用结果须可隐式转换到 R
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
      (_Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>()))(declval<typename _Lvalue_mem_arg_probe<_A2>::type>(), declval<typename _Lvalue_mem_arg_probe<_A3>::type>())), 0))],
          _Lvalue_mem_tag<true>);
  // PMD：对象访问结果须可隐式转换到 R
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
      _Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>())), 0))],
          _Lvalue_mem_tag<false>);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value =
      sizeof(_S_test<_F>(0, _Lvalue_mem_tag<_IsMemFun>())) == 1;
};

// —— 4 元成员指针探针（form 1：成员指针 / form 3：reference_wrapper<成员指针>）——
template <bool _ObjOk, int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Lvalue_call_invoke_4
{
  static const bool value = false; // 对象类别/元数无效：不实例化成员访问表达式
};

template <int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Lvalue_call_invoke_4<true, _Form, _F, _R, _A1, _A2, _A3, _A4>
{
  typedef typename _Lvalue_probe_memptr<_Form, _F>::type _MemPtr;
  enum
  {
    _IsMemFun = is_member_function_pointer<_MemPtr>::value,
    _ObjCat = _Lvalue_obj_cat<_MemPtr,
                              typename _Lvalue_mem_arg_probe<_A1>::type>::value
  };

  // PMF：直接成员调用表达式（对象 + 自身形参）
  template <typename _U>
  static char
  _S_test(char (*)[sizeof(((_Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>()))(declval<typename _Lvalue_mem_arg_probe<_A2>::type>(), declval<typename _Lvalue_mem_arg_probe<_A3>::type>(), declval<typename _Lvalue_mem_arg_probe<_A4>::type>()), 0))],
          _Lvalue_mem_tag<true>);
  // PMD：仅对象访问（元数门控保证 _M == 1）
  template <typename _U>
  static char
  _S_test(char (*)[sizeof(((_Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>())), 0))],
          _Lvalue_mem_tag<false>);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value =
      sizeof(_S_test<_F>(0, _Lvalue_mem_tag<_IsMemFun>())) == 1;
};

template <bool _ObjOk, int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Lvalue_conv_invoke_4
{
  static const bool value = false; // 对象类别/元数无效：不实例化成员访问表达式
};

template <int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Lvalue_conv_invoke_4<true, _Form, _F, _R, _A1, _A2, _A3, _A4>
{
  typedef typename _Lvalue_probe_memptr<_Form, _F>::type _MemPtr;
  enum
  {
    _IsMemFun = is_member_function_pointer<_MemPtr>::value,
    _ObjCat = _Lvalue_obj_cat<_MemPtr,
                              typename _Lvalue_mem_arg_probe<_A1>::type>::value
  };

  // PMF：调用结果须可隐式转换到 R
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
      (_Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>()))(declval<typename _Lvalue_mem_arg_probe<_A2>::type>(), declval<typename _Lvalue_mem_arg_probe<_A3>::type>(), declval<typename _Lvalue_mem_arg_probe<_A4>::type>())), 0))],
          _Lvalue_mem_tag<true>);
  // PMD：对象访问结果须可隐式转换到 R
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
      _Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>())), 0))],
          _Lvalue_mem_tag<false>);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value =
      sizeof(_S_test<_F>(0, _Lvalue_mem_tag<_IsMemFun>())) == 1;
};

// —— 5 元成员指针探针（form 1：成员指针 / form 3：reference_wrapper<成员指针>）——
template <bool _ObjOk, int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Lvalue_call_invoke_5
{
  static const bool value = false; // 对象类别/元数无效：不实例化成员访问表达式
};

template <int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Lvalue_call_invoke_5<true, _Form, _F, _R, _A1, _A2, _A3, _A4, _A5>
{
  typedef typename _Lvalue_probe_memptr<_Form, _F>::type _MemPtr;
  enum
  {
    _IsMemFun = is_member_function_pointer<_MemPtr>::value,
    _ObjCat = _Lvalue_obj_cat<_MemPtr,
                              typename _Lvalue_mem_arg_probe<_A1>::type>::value
  };

  // PMF：直接成员调用表达式（对象 + 自身形参）
  template <typename _U>
  static char
  _S_test(char (*)[sizeof(((_Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>()))(declval<typename _Lvalue_mem_arg_probe<_A2>::type>(), declval<typename _Lvalue_mem_arg_probe<_A3>::type>(), declval<typename _Lvalue_mem_arg_probe<_A4>::type>(), declval<typename _Lvalue_mem_arg_probe<_A5>::type>()), 0))],
          _Lvalue_mem_tag<true>);
  // PMD：仅对象访问（元数门控保证 _M == 1）
  template <typename _U>
  static char
  _S_test(char (*)[sizeof(((_Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>())), 0))],
          _Lvalue_mem_tag<false>);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value =
      sizeof(_S_test<_F>(0, _Lvalue_mem_tag<_IsMemFun>())) == 1;
};

template <bool _ObjOk, int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Lvalue_conv_invoke_5
{
  static const bool value = false; // 对象类别/元数无效：不实例化成员访问表达式
};

template <int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Lvalue_conv_invoke_5<true, _Form, _F, _R, _A1, _A2, _A3, _A4, _A5>
{
  typedef typename _Lvalue_probe_memptr<_Form, _F>::type _MemPtr;
  enum
  {
    _IsMemFun = is_member_function_pointer<_MemPtr>::value,
    _ObjCat = _Lvalue_obj_cat<_MemPtr,
                              typename _Lvalue_mem_arg_probe<_A1>::type>::value
  };

  // PMF：调用结果须可隐式转换到 R
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
      (_Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>()))(declval<typename _Lvalue_mem_arg_probe<_A2>::type>(), declval<typename _Lvalue_mem_arg_probe<_A3>::type>(), declval<typename _Lvalue_mem_arg_probe<_A4>::type>(), declval<typename _Lvalue_mem_arg_probe<_A5>::type>())), 0))],
          _Lvalue_mem_tag<true>);
  // PMD：对象访问结果须可隐式转换到 R
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
      _Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>())), 0))],
          _Lvalue_mem_tag<false>);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value =
      sizeof(_S_test<_F>(0, _Lvalue_mem_tag<_IsMemFun>())) == 1;
};

// —— 6 元成员指针探针（form 1：成员指针 / form 3：reference_wrapper<成员指针>）——
template <bool _ObjOk, int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Lvalue_call_invoke_6
{
  static const bool value = false; // 对象类别/元数无效：不实例化成员访问表达式
};

template <int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Lvalue_call_invoke_6<true, _Form, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6>
{
  typedef typename _Lvalue_probe_memptr<_Form, _F>::type _MemPtr;
  enum
  {
    _IsMemFun = is_member_function_pointer<_MemPtr>::value,
    _ObjCat = _Lvalue_obj_cat<_MemPtr,
                              typename _Lvalue_mem_arg_probe<_A1>::type>::value
  };

  // PMF：直接成员调用表达式（对象 + 自身形参）
  template <typename _U>
  static char
  _S_test(char (*)[sizeof(((_Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>()))(declval<typename _Lvalue_mem_arg_probe<_A2>::type>(), declval<typename _Lvalue_mem_arg_probe<_A3>::type>(), declval<typename _Lvalue_mem_arg_probe<_A4>::type>(), declval<typename _Lvalue_mem_arg_probe<_A5>::type>(), declval<typename _Lvalue_mem_arg_probe<_A6>::type>()), 0))],
          _Lvalue_mem_tag<true>);
  // PMD：仅对象访问（元数门控保证 _M == 1）
  template <typename _U>
  static char
  _S_test(char (*)[sizeof(((_Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>())), 0))],
          _Lvalue_mem_tag<false>);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value =
      sizeof(_S_test<_F>(0, _Lvalue_mem_tag<_IsMemFun>())) == 1;
};

template <bool _ObjOk, int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Lvalue_conv_invoke_6
{
  static const bool value = false; // 对象类别/元数无效：不实例化成员访问表达式
};

template <int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Lvalue_conv_invoke_6<true, _Form, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6>
{
  typedef typename _Lvalue_probe_memptr<_Form, _F>::type _MemPtr;
  enum
  {
    _IsMemFun = is_member_function_pointer<_MemPtr>::value,
    _ObjCat = _Lvalue_obj_cat<_MemPtr,
                              typename _Lvalue_mem_arg_probe<_A1>::type>::value
  };

  // PMF：调用结果须可隐式转换到 R
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
      (_Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>()))(declval<typename _Lvalue_mem_arg_probe<_A2>::type>(), declval<typename _Lvalue_mem_arg_probe<_A3>::type>(), declval<typename _Lvalue_mem_arg_probe<_A4>::type>(), declval<typename _Lvalue_mem_arg_probe<_A5>::type>(), declval<typename _Lvalue_mem_arg_probe<_A6>::type>())), 0))],
          _Lvalue_mem_tag<true>);
  // PMD：对象访问结果须可隐式转换到 R
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
      _Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>())), 0))],
          _Lvalue_mem_tag<false>);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value =
      sizeof(_S_test<_F>(0, _Lvalue_mem_tag<_IsMemFun>())) == 1;
};

// —— 7 元成员指针探针（form 1：成员指针 / form 3：reference_wrapper<成员指针>）——
template <bool _ObjOk, int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Lvalue_call_invoke_7
{
  static const bool value = false; // 对象类别/元数无效：不实例化成员访问表达式
};

template <int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Lvalue_call_invoke_7<true, _Form, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7>
{
  typedef typename _Lvalue_probe_memptr<_Form, _F>::type _MemPtr;
  enum
  {
    _IsMemFun = is_member_function_pointer<_MemPtr>::value,
    _ObjCat = _Lvalue_obj_cat<_MemPtr,
                              typename _Lvalue_mem_arg_probe<_A1>::type>::value
  };

  // PMF：直接成员调用表达式（对象 + 自身形参）
  template <typename _U>
  static char
  _S_test(char (*)[sizeof(((_Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>()))(declval<typename _Lvalue_mem_arg_probe<_A2>::type>(), declval<typename _Lvalue_mem_arg_probe<_A3>::type>(), declval<typename _Lvalue_mem_arg_probe<_A4>::type>(), declval<typename _Lvalue_mem_arg_probe<_A5>::type>(), declval<typename _Lvalue_mem_arg_probe<_A6>::type>(), declval<typename _Lvalue_mem_arg_probe<_A7>::type>()), 0))],
          _Lvalue_mem_tag<true>);
  // PMD：仅对象访问（元数门控保证 _M == 1）
  template <typename _U>
  static char
  _S_test(char (*)[sizeof(((_Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>())), 0))],
          _Lvalue_mem_tag<false>);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value =
      sizeof(_S_test<_F>(0, _Lvalue_mem_tag<_IsMemFun>())) == 1;
};

template <bool _ObjOk, int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Lvalue_conv_invoke_7
{
  static const bool value = false; // 对象类别/元数无效：不实例化成员访问表达式
};

template <int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Lvalue_conv_invoke_7<true, _Form, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7>
{
  typedef typename _Lvalue_probe_memptr<_Form, _F>::type _MemPtr;
  enum
  {
    _IsMemFun = is_member_function_pointer<_MemPtr>::value,
    _ObjCat = _Lvalue_obj_cat<_MemPtr,
                              typename _Lvalue_mem_arg_probe<_A1>::type>::value
  };

  // PMF：调用结果须可隐式转换到 R
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
      (_Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>()))(declval<typename _Lvalue_mem_arg_probe<_A2>::type>(), declval<typename _Lvalue_mem_arg_probe<_A3>::type>(), declval<typename _Lvalue_mem_arg_probe<_A4>::type>(), declval<typename _Lvalue_mem_arg_probe<_A5>::type>(), declval<typename _Lvalue_mem_arg_probe<_A6>::type>(), declval<typename _Lvalue_mem_arg_probe<_A7>::type>())), 0))],
          _Lvalue_mem_tag<true>);
  // PMD：对象访问结果须可隐式转换到 R
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
      _Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>())), 0))],
          _Lvalue_mem_tag<false>);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value =
      sizeof(_S_test<_F>(0, _Lvalue_mem_tag<_IsMemFun>())) == 1;
};

// —— 8 元成员指针探针（form 1：成员指针 / form 3：reference_wrapper<成员指针>）——
template <bool _ObjOk, int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Lvalue_call_invoke_8
{
  static const bool value = false; // 对象类别/元数无效：不实例化成员访问表达式
};

template <int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Lvalue_call_invoke_8<true, _Form, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>
{
  typedef typename _Lvalue_probe_memptr<_Form, _F>::type _MemPtr;
  enum
  {
    _IsMemFun = is_member_function_pointer<_MemPtr>::value,
    _ObjCat = _Lvalue_obj_cat<_MemPtr,
                              typename _Lvalue_mem_arg_probe<_A1>::type>::value
  };

  // PMF：直接成员调用表达式（对象 + 自身形参）
  template <typename _U>
  static char
  _S_test(char (*)[sizeof(((_Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>()))(declval<typename _Lvalue_mem_arg_probe<_A2>::type>(), declval<typename _Lvalue_mem_arg_probe<_A3>::type>(), declval<typename _Lvalue_mem_arg_probe<_A4>::type>(), declval<typename _Lvalue_mem_arg_probe<_A5>::type>(), declval<typename _Lvalue_mem_arg_probe<_A6>::type>(), declval<typename _Lvalue_mem_arg_probe<_A7>::type>(), declval<typename _Lvalue_mem_arg_probe<_A8>::type>()), 0))],
          _Lvalue_mem_tag<true>);
  // PMD：仅对象访问（元数门控保证 _M == 1）
  template <typename _U>
  static char
  _S_test(char (*)[sizeof(((_Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>())), 0))],
          _Lvalue_mem_tag<false>);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value =
      sizeof(_S_test<_F>(0, _Lvalue_mem_tag<_IsMemFun>())) == 1;
};

template <bool _ObjOk, int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Lvalue_conv_invoke_8
{
  static const bool value = false; // 对象类别/元数无效：不实例化成员访问表达式
};

template <int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Lvalue_conv_invoke_8<true, _Form, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>
{
  typedef typename _Lvalue_probe_memptr<_Form, _F>::type _MemPtr;
  enum
  {
    _IsMemFun = is_member_function_pointer<_MemPtr>::value,
    _ObjCat = _Lvalue_obj_cat<_MemPtr,
                              typename _Lvalue_mem_arg_probe<_A1>::type>::value
  };

  // PMF：调用结果须可隐式转换到 R
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
      (_Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>()))(declval<typename _Lvalue_mem_arg_probe<_A2>::type>(), declval<typename _Lvalue_mem_arg_probe<_A3>::type>(), declval<typename _Lvalue_mem_arg_probe<_A4>::type>(), declval<typename _Lvalue_mem_arg_probe<_A5>::type>(), declval<typename _Lvalue_mem_arg_probe<_A6>::type>(), declval<typename _Lvalue_mem_arg_probe<_A7>::type>(), declval<typename _Lvalue_mem_arg_probe<_A8>::type>())), 0))],
          _Lvalue_mem_tag<true>);
  // PMD：对象访问结果须可隐式转换到 R
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
      _Lvalue_obj_ref(
          _Lvalue_obj_expr_tag<_ObjCat>(),
          declval<typename _Lvalue_mem_arg_probe<_A1>::type>()) .* _Lvalue_mem_target(_Lvalue_mem_target_tag<_Form>(), declval<_U &>())), 0))],
          _Lvalue_mem_tag<false>);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value =
      sizeof(_S_test<_F>(0, _Lvalue_mem_tag<_IsMemFun>())) == 1;
};


#endif
// —— 1 元 ——
template <int _Form, typename _F, typename _R, typename _A1>
struct _Lvalue_call_probe_1;

template <typename _F, typename _R, typename _A1>
struct _Lvalue_call_probe_1<0, _F, _R, _A1>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((declval<_U &>()(declval<typename _Lvalue_arg_probe<_A1>::type>()), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1>
struct _Lvalue_call_probe_1<1, _F, _R, _A1>
    : public _Lvalue_call_invoke_1<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 1>::value),
          1, _F, _R, _A1>
{
};

#else
template <typename _F, typename _R, typename _A1>
struct _Lvalue_call_probe_1<1, _F, _R, _A1>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 1>::value;
};
#endif

template <typename _F, typename _R, typename _A1>
struct _Lvalue_call_probe_1<2, _F, _R, _A1>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((declval<_U &>().get()(declval<typename _Lvalue_arg_probe<_A1>::type>()), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1>
struct _Lvalue_call_probe_1<3, _F, _R, _A1>
    : public _Lvalue_call_invoke_1<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 1>::value),
          3, _F, _R, _A1>
{
};

#else
template <typename _F, typename _R, typename _A1>
struct _Lvalue_call_probe_1<3, _F, _R, _A1>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 1>::value;
};
#endif

template <bool _IsVoid, int _Form, typename _F, typename _R, typename _A1>
struct _Lvalue_conv_probe_1
{
  static const bool value = true; // R 为 void：只要求调用良构
};

template <typename _F, typename _R, typename _A1>
struct _Lvalue_conv_probe_1<false, 0, _F, _R, _A1>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
                              declval<_U &>()(declval<typename _Lvalue_arg_probe<_A1>::type>())), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1>
struct _Lvalue_conv_probe_1<false, 1, _F, _R, _A1>
    : public _Lvalue_conv_invoke_1<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 1>::value),
          1, _F, _R, _A1>
{
};

#else
template <typename _F, typename _R, typename _A1>
struct _Lvalue_conv_probe_1<false, 1, _F, _R, _A1>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 1>::value;
};
#endif

template <typename _F, typename _R, typename _A1>
struct _Lvalue_conv_probe_1<false, 2, _F, _R, _A1>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
                              declval<_U &>().get()(declval<typename _Lvalue_arg_probe<_A1>::type>())), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1>
struct _Lvalue_conv_probe_1<false, 3, _F, _R, _A1>
    : public _Lvalue_conv_invoke_1<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 1>::value),
          3, _F, _R, _A1>
{
};

#else
template <typename _F, typename _R, typename _A1>
struct _Lvalue_conv_probe_1<false, 3, _F, _R, _A1>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 1>::value;
};
#endif

template <typename _F, typename _R, typename _A1>
struct __is_lvalue_callable_1
    : public integral_constant<
          bool,
          _Lvalue_call_probe_1<_Lvalue_call_form<_F>::value, _F,
                                 _R, _A1>::value &&
              _Lvalue_conv_probe_1<is_void<_R>::value,
                                     _Lvalue_call_form<_F>::value, _F,
                                     _R, _A1>::value>
{
};

// —— 2 元 ——
template <int _Form, typename _F, typename _R, typename _A1, typename _A2>
struct _Lvalue_call_probe_2;

template <typename _F, typename _R, typename _A1, typename _A2>
struct _Lvalue_call_probe_2<0, _F, _R, _A1, _A2>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((declval<_U &>()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>()), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2>
struct _Lvalue_call_probe_2<1, _F, _R, _A1, _A2>
    : public _Lvalue_call_invoke_2<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 2>::value),
          1, _F, _R, _A1, _A2>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2>
struct _Lvalue_call_probe_2<1, _F, _R, _A1, _A2>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 2>::value;
};
#endif

template <typename _F, typename _R, typename _A1, typename _A2>
struct _Lvalue_call_probe_2<2, _F, _R, _A1, _A2>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((declval<_U &>().get()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>()), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2>
struct _Lvalue_call_probe_2<3, _F, _R, _A1, _A2>
    : public _Lvalue_call_invoke_2<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 2>::value),
          3, _F, _R, _A1, _A2>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2>
struct _Lvalue_call_probe_2<3, _F, _R, _A1, _A2>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 2>::value;
};
#endif

template <bool _IsVoid, int _Form, typename _F, typename _R, typename _A1, typename _A2>
struct _Lvalue_conv_probe_2
{
  static const bool value = true; // R 为 void：只要求调用良构
};

template <typename _F, typename _R, typename _A1, typename _A2>
struct _Lvalue_conv_probe_2<false, 0, _F, _R, _A1, _A2>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
                              declval<_U &>()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>())), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2>
struct _Lvalue_conv_probe_2<false, 1, _F, _R, _A1, _A2>
    : public _Lvalue_conv_invoke_2<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 2>::value),
          1, _F, _R, _A1, _A2>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2>
struct _Lvalue_conv_probe_2<false, 1, _F, _R, _A1, _A2>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 2>::value;
};
#endif

template <typename _F, typename _R, typename _A1, typename _A2>
struct _Lvalue_conv_probe_2<false, 2, _F, _R, _A1, _A2>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
                              declval<_U &>().get()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>())), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2>
struct _Lvalue_conv_probe_2<false, 3, _F, _R, _A1, _A2>
    : public _Lvalue_conv_invoke_2<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 2>::value),
          3, _F, _R, _A1, _A2>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2>
struct _Lvalue_conv_probe_2<false, 3, _F, _R, _A1, _A2>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 2>::value;
};
#endif

template <typename _F, typename _R, typename _A1, typename _A2>
struct __is_lvalue_callable_2
    : public integral_constant<
          bool,
          _Lvalue_call_probe_2<_Lvalue_call_form<_F>::value, _F,
                                 _R, _A1, _A2>::value &&
              _Lvalue_conv_probe_2<is_void<_R>::value,
                                     _Lvalue_call_form<_F>::value, _F,
                                     _R, _A1, _A2>::value>
{
};

// —— 3 元 ——
template <int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3>
struct _Lvalue_call_probe_3;

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3>
struct _Lvalue_call_probe_3<0, _F, _R, _A1, _A2, _A3>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((declval<_U &>()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>(), declval<typename _Lvalue_arg_probe<_A3>::type>()), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3>
struct _Lvalue_call_probe_3<1, _F, _R, _A1, _A2, _A3>
    : public _Lvalue_call_invoke_3<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 3>::value),
          1, _F, _R, _A1, _A2, _A3>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3>
struct _Lvalue_call_probe_3<1, _F, _R, _A1, _A2, _A3>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 3>::value;
};
#endif

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3>
struct _Lvalue_call_probe_3<2, _F, _R, _A1, _A2, _A3>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((declval<_U &>().get()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>(), declval<typename _Lvalue_arg_probe<_A3>::type>()), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3>
struct _Lvalue_call_probe_3<3, _F, _R, _A1, _A2, _A3>
    : public _Lvalue_call_invoke_3<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 3>::value),
          3, _F, _R, _A1, _A2, _A3>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3>
struct _Lvalue_call_probe_3<3, _F, _R, _A1, _A2, _A3>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 3>::value;
};
#endif

template <bool _IsVoid, int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3>
struct _Lvalue_conv_probe_3
{
  static const bool value = true; // R 为 void：只要求调用良构
};

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3>
struct _Lvalue_conv_probe_3<false, 0, _F, _R, _A1, _A2, _A3>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
                              declval<_U &>()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>(), declval<typename _Lvalue_arg_probe<_A3>::type>())), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3>
struct _Lvalue_conv_probe_3<false, 1, _F, _R, _A1, _A2, _A3>
    : public _Lvalue_conv_invoke_3<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 3>::value),
          1, _F, _R, _A1, _A2, _A3>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3>
struct _Lvalue_conv_probe_3<false, 1, _F, _R, _A1, _A2, _A3>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 3>::value;
};
#endif

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3>
struct _Lvalue_conv_probe_3<false, 2, _F, _R, _A1, _A2, _A3>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
                              declval<_U &>().get()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>(), declval<typename _Lvalue_arg_probe<_A3>::type>())), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3>
struct _Lvalue_conv_probe_3<false, 3, _F, _R, _A1, _A2, _A3>
    : public _Lvalue_conv_invoke_3<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 3>::value),
          3, _F, _R, _A1, _A2, _A3>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3>
struct _Lvalue_conv_probe_3<false, 3, _F, _R, _A1, _A2, _A3>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 3>::value;
};
#endif

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3>
struct __is_lvalue_callable_3
    : public integral_constant<
          bool,
          _Lvalue_call_probe_3<_Lvalue_call_form<_F>::value, _F,
                                 _R, _A1, _A2, _A3>::value &&
              _Lvalue_conv_probe_3<is_void<_R>::value,
                                     _Lvalue_call_form<_F>::value, _F,
                                     _R, _A1, _A2, _A3>::value>
{
};

// —— 4 元 ——
template <int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Lvalue_call_probe_4;

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Lvalue_call_probe_4<0, _F, _R, _A1, _A2, _A3, _A4>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((declval<_U &>()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>(), declval<typename _Lvalue_arg_probe<_A3>::type>(), declval<typename _Lvalue_arg_probe<_A4>::type>()), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Lvalue_call_probe_4<1, _F, _R, _A1, _A2, _A3, _A4>
    : public _Lvalue_call_invoke_4<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 4>::value),
          1, _F, _R, _A1, _A2, _A3, _A4>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Lvalue_call_probe_4<1, _F, _R, _A1, _A2, _A3, _A4>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 4>::value;
};
#endif

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Lvalue_call_probe_4<2, _F, _R, _A1, _A2, _A3, _A4>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((declval<_U &>().get()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>(), declval<typename _Lvalue_arg_probe<_A3>::type>(), declval<typename _Lvalue_arg_probe<_A4>::type>()), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Lvalue_call_probe_4<3, _F, _R, _A1, _A2, _A3, _A4>
    : public _Lvalue_call_invoke_4<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 4>::value),
          3, _F, _R, _A1, _A2, _A3, _A4>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Lvalue_call_probe_4<3, _F, _R, _A1, _A2, _A3, _A4>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 4>::value;
};
#endif

template <bool _IsVoid, int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Lvalue_conv_probe_4
{
  static const bool value = true; // R 为 void：只要求调用良构
};

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Lvalue_conv_probe_4<false, 0, _F, _R, _A1, _A2, _A3, _A4>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
                              declval<_U &>()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>(), declval<typename _Lvalue_arg_probe<_A3>::type>(), declval<typename _Lvalue_arg_probe<_A4>::type>())), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Lvalue_conv_probe_4<false, 1, _F, _R, _A1, _A2, _A3, _A4>
    : public _Lvalue_conv_invoke_4<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 4>::value),
          1, _F, _R, _A1, _A2, _A3, _A4>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Lvalue_conv_probe_4<false, 1, _F, _R, _A1, _A2, _A3, _A4>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 4>::value;
};
#endif

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Lvalue_conv_probe_4<false, 2, _F, _R, _A1, _A2, _A3, _A4>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
                              declval<_U &>().get()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>(), declval<typename _Lvalue_arg_probe<_A3>::type>(), declval<typename _Lvalue_arg_probe<_A4>::type>())), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Lvalue_conv_probe_4<false, 3, _F, _R, _A1, _A2, _A3, _A4>
    : public _Lvalue_conv_invoke_4<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 4>::value),
          3, _F, _R, _A1, _A2, _A3, _A4>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Lvalue_conv_probe_4<false, 3, _F, _R, _A1, _A2, _A3, _A4>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 4>::value;
};
#endif

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4>
struct __is_lvalue_callable_4
    : public integral_constant<
          bool,
          _Lvalue_call_probe_4<_Lvalue_call_form<_F>::value, _F,
                                 _R, _A1, _A2, _A3, _A4>::value &&
              _Lvalue_conv_probe_4<is_void<_R>::value,
                                     _Lvalue_call_form<_F>::value, _F,
                                     _R, _A1, _A2, _A3, _A4>::value>
{
};

// —— 5 元 ——
template <int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Lvalue_call_probe_5;

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Lvalue_call_probe_5<0, _F, _R, _A1, _A2, _A3, _A4, _A5>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((declval<_U &>()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>(), declval<typename _Lvalue_arg_probe<_A3>::type>(), declval<typename _Lvalue_arg_probe<_A4>::type>(), declval<typename _Lvalue_arg_probe<_A5>::type>()), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Lvalue_call_probe_5<1, _F, _R, _A1, _A2, _A3, _A4, _A5>
    : public _Lvalue_call_invoke_5<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 5>::value),
          1, _F, _R, _A1, _A2, _A3, _A4, _A5>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Lvalue_call_probe_5<1, _F, _R, _A1, _A2, _A3, _A4, _A5>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 5>::value;
};
#endif

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Lvalue_call_probe_5<2, _F, _R, _A1, _A2, _A3, _A4, _A5>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((declval<_U &>().get()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>(), declval<typename _Lvalue_arg_probe<_A3>::type>(), declval<typename _Lvalue_arg_probe<_A4>::type>(), declval<typename _Lvalue_arg_probe<_A5>::type>()), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Lvalue_call_probe_5<3, _F, _R, _A1, _A2, _A3, _A4, _A5>
    : public _Lvalue_call_invoke_5<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 5>::value),
          3, _F, _R, _A1, _A2, _A3, _A4, _A5>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Lvalue_call_probe_5<3, _F, _R, _A1, _A2, _A3, _A4, _A5>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 5>::value;
};
#endif

template <bool _IsVoid, int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Lvalue_conv_probe_5
{
  static const bool value = true; // R 为 void：只要求调用良构
};

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Lvalue_conv_probe_5<false, 0, _F, _R, _A1, _A2, _A3, _A4, _A5>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
                              declval<_U &>()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>(), declval<typename _Lvalue_arg_probe<_A3>::type>(), declval<typename _Lvalue_arg_probe<_A4>::type>(), declval<typename _Lvalue_arg_probe<_A5>::type>())), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Lvalue_conv_probe_5<false, 1, _F, _R, _A1, _A2, _A3, _A4, _A5>
    : public _Lvalue_conv_invoke_5<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 5>::value),
          1, _F, _R, _A1, _A2, _A3, _A4, _A5>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Lvalue_conv_probe_5<false, 1, _F, _R, _A1, _A2, _A3, _A4, _A5>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 5>::value;
};
#endif

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Lvalue_conv_probe_5<false, 2, _F, _R, _A1, _A2, _A3, _A4, _A5>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
                              declval<_U &>().get()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>(), declval<typename _Lvalue_arg_probe<_A3>::type>(), declval<typename _Lvalue_arg_probe<_A4>::type>(), declval<typename _Lvalue_arg_probe<_A5>::type>())), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Lvalue_conv_probe_5<false, 3, _F, _R, _A1, _A2, _A3, _A4, _A5>
    : public _Lvalue_conv_invoke_5<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 5>::value),
          3, _F, _R, _A1, _A2, _A3, _A4, _A5>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Lvalue_conv_probe_5<false, 3, _F, _R, _A1, _A2, _A3, _A4, _A5>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 5>::value;
};
#endif

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct __is_lvalue_callable_5
    : public integral_constant<
          bool,
          _Lvalue_call_probe_5<_Lvalue_call_form<_F>::value, _F,
                                 _R, _A1, _A2, _A3, _A4, _A5>::value &&
              _Lvalue_conv_probe_5<is_void<_R>::value,
                                     _Lvalue_call_form<_F>::value, _F,
                                     _R, _A1, _A2, _A3, _A4, _A5>::value>
{
};

// —— 6 元 ——
template <int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Lvalue_call_probe_6;

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Lvalue_call_probe_6<0, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((declval<_U &>()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>(), declval<typename _Lvalue_arg_probe<_A3>::type>(), declval<typename _Lvalue_arg_probe<_A4>::type>(), declval<typename _Lvalue_arg_probe<_A5>::type>(), declval<typename _Lvalue_arg_probe<_A6>::type>()), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Lvalue_call_probe_6<1, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6>
    : public _Lvalue_call_invoke_6<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 6>::value),
          1, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Lvalue_call_probe_6<1, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 6>::value;
};
#endif

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Lvalue_call_probe_6<2, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((declval<_U &>().get()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>(), declval<typename _Lvalue_arg_probe<_A3>::type>(), declval<typename _Lvalue_arg_probe<_A4>::type>(), declval<typename _Lvalue_arg_probe<_A5>::type>(), declval<typename _Lvalue_arg_probe<_A6>::type>()), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Lvalue_call_probe_6<3, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6>
    : public _Lvalue_call_invoke_6<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 6>::value),
          3, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Lvalue_call_probe_6<3, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 6>::value;
};
#endif

template <bool _IsVoid, int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Lvalue_conv_probe_6
{
  static const bool value = true; // R 为 void：只要求调用良构
};

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Lvalue_conv_probe_6<false, 0, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
                              declval<_U &>()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>(), declval<typename _Lvalue_arg_probe<_A3>::type>(), declval<typename _Lvalue_arg_probe<_A4>::type>(), declval<typename _Lvalue_arg_probe<_A5>::type>(), declval<typename _Lvalue_arg_probe<_A6>::type>())), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Lvalue_conv_probe_6<false, 1, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6>
    : public _Lvalue_conv_invoke_6<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 6>::value),
          1, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Lvalue_conv_probe_6<false, 1, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 6>::value;
};
#endif

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Lvalue_conv_probe_6<false, 2, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
                              declval<_U &>().get()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>(), declval<typename _Lvalue_arg_probe<_A3>::type>(), declval<typename _Lvalue_arg_probe<_A4>::type>(), declval<typename _Lvalue_arg_probe<_A5>::type>(), declval<typename _Lvalue_arg_probe<_A6>::type>())), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Lvalue_conv_probe_6<false, 3, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6>
    : public _Lvalue_conv_invoke_6<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 6>::value),
          3, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Lvalue_conv_probe_6<false, 3, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 6>::value;
};
#endif

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct __is_lvalue_callable_6
    : public integral_constant<
          bool,
          _Lvalue_call_probe_6<_Lvalue_call_form<_F>::value, _F,
                                 _R, _A1, _A2, _A3, _A4, _A5, _A6>::value &&
              _Lvalue_conv_probe_6<is_void<_R>::value,
                                     _Lvalue_call_form<_F>::value, _F,
                                     _R, _A1, _A2, _A3, _A4, _A5, _A6>::value>
{
};

// —— 7 元 ——
template <int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Lvalue_call_probe_7;

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Lvalue_call_probe_7<0, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((declval<_U &>()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>(), declval<typename _Lvalue_arg_probe<_A3>::type>(), declval<typename _Lvalue_arg_probe<_A4>::type>(), declval<typename _Lvalue_arg_probe<_A5>::type>(), declval<typename _Lvalue_arg_probe<_A6>::type>(), declval<typename _Lvalue_arg_probe<_A7>::type>()), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Lvalue_call_probe_7<1, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7>
    : public _Lvalue_call_invoke_7<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 7>::value),
          1, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Lvalue_call_probe_7<1, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 7>::value;
};
#endif

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Lvalue_call_probe_7<2, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((declval<_U &>().get()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>(), declval<typename _Lvalue_arg_probe<_A3>::type>(), declval<typename _Lvalue_arg_probe<_A4>::type>(), declval<typename _Lvalue_arg_probe<_A5>::type>(), declval<typename _Lvalue_arg_probe<_A6>::type>(), declval<typename _Lvalue_arg_probe<_A7>::type>()), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Lvalue_call_probe_7<3, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7>
    : public _Lvalue_call_invoke_7<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 7>::value),
          3, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Lvalue_call_probe_7<3, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 7>::value;
};
#endif

template <bool _IsVoid, int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Lvalue_conv_probe_7
{
  static const bool value = true; // R 为 void：只要求调用良构
};

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Lvalue_conv_probe_7<false, 0, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
                              declval<_U &>()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>(), declval<typename _Lvalue_arg_probe<_A3>::type>(), declval<typename _Lvalue_arg_probe<_A4>::type>(), declval<typename _Lvalue_arg_probe<_A5>::type>(), declval<typename _Lvalue_arg_probe<_A6>::type>(), declval<typename _Lvalue_arg_probe<_A7>::type>())), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Lvalue_conv_probe_7<false, 1, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7>
    : public _Lvalue_conv_invoke_7<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 7>::value),
          1, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Lvalue_conv_probe_7<false, 1, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 7>::value;
};
#endif

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Lvalue_conv_probe_7<false, 2, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
                              declval<_U &>().get()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>(), declval<typename _Lvalue_arg_probe<_A3>::type>(), declval<typename _Lvalue_arg_probe<_A4>::type>(), declval<typename _Lvalue_arg_probe<_A5>::type>(), declval<typename _Lvalue_arg_probe<_A6>::type>(), declval<typename _Lvalue_arg_probe<_A7>::type>())), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Lvalue_conv_probe_7<false, 3, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7>
    : public _Lvalue_conv_invoke_7<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 7>::value),
          3, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Lvalue_conv_probe_7<false, 3, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 7>::value;
};
#endif

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct __is_lvalue_callable_7
    : public integral_constant<
          bool,
          _Lvalue_call_probe_7<_Lvalue_call_form<_F>::value, _F,
                                 _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7>::value &&
              _Lvalue_conv_probe_7<is_void<_R>::value,
                                     _Lvalue_call_form<_F>::value, _F,
                                     _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7>::value>
{
};

// —— 8 元 ——
template <int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Lvalue_call_probe_8;

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Lvalue_call_probe_8<0, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((declval<_U &>()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>(), declval<typename _Lvalue_arg_probe<_A3>::type>(), declval<typename _Lvalue_arg_probe<_A4>::type>(), declval<typename _Lvalue_arg_probe<_A5>::type>(), declval<typename _Lvalue_arg_probe<_A6>::type>(), declval<typename _Lvalue_arg_probe<_A7>::type>(), declval<typename _Lvalue_arg_probe<_A8>::type>()), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Lvalue_call_probe_8<1, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>
    : public _Lvalue_call_invoke_8<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 8>::value),
          1, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Lvalue_call_probe_8<1, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 8>::value;
};
#endif

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Lvalue_call_probe_8<2, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((declval<_U &>().get()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>(), declval<typename _Lvalue_arg_probe<_A3>::type>(), declval<typename _Lvalue_arg_probe<_A4>::type>(), declval<typename _Lvalue_arg_probe<_A5>::type>(), declval<typename _Lvalue_arg_probe<_A6>::type>(), declval<typename _Lvalue_arg_probe<_A7>::type>(), declval<typename _Lvalue_arg_probe<_A8>::type>()), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Lvalue_call_probe_8<3, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>
    : public _Lvalue_call_invoke_8<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 8>::value),
          3, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Lvalue_call_probe_8<3, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 8>::value;
};
#endif

template <bool _IsVoid, int _Form, typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Lvalue_conv_probe_8
{
  static const bool value = true; // R 为 void：只要求调用良构
};

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Lvalue_conv_probe_8<false, 0, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
                              declval<_U &>()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>(), declval<typename _Lvalue_arg_probe<_A3>::type>(), declval<typename _Lvalue_arg_probe<_A4>::type>(), declval<typename _Lvalue_arg_probe<_A5>::type>(), declval<typename _Lvalue_arg_probe<_A6>::type>(), declval<typename _Lvalue_arg_probe<_A7>::type>(), declval<typename _Lvalue_arg_probe<_A8>::type>())), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Lvalue_conv_probe_8<false, 1, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>
    : public _Lvalue_conv_invoke_8<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 8>::value),
          1, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Lvalue_conv_probe_8<false, 1, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<1, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<1, _F>::type, 8>::value;
};
#endif

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Lvalue_conv_probe_8<false, 2, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>
{
  template <typename _U>
  static char
  _S_test(char (*)[sizeof((_Lvalue_callable_sink<_R>::_S_take(
                              declval<_U &>().get()(declval<typename _Lvalue_arg_probe<_A1>::type>(), declval<typename _Lvalue_arg_probe<_A2>::type>(), declval<typename _Lvalue_arg_probe<_A3>::type>(), declval<typename _Lvalue_arg_probe<_A4>::type>(), declval<typename _Lvalue_arg_probe<_A5>::type>(), declval<typename _Lvalue_arg_probe<_A6>::type>(), declval<typename _Lvalue_arg_probe<_A7>::type>(), declval<typename _Lvalue_arg_probe<_A8>::type>())), 0))]);
  template <typename _U>
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test<_F>(0)) == 1;
};

#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Lvalue_conv_probe_8<false, 3, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>
    : public _Lvalue_conv_invoke_8<
          (_Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 8>::value),
          3, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>
{
};

#else
template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Lvalue_conv_probe_8<false, 3, _F, _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>
{
  static const bool value = _Lvalue_obj_ok<typename _Lvalue_probe_memptr<3, _F>::type, typename _Lvalue_arg_probe<_A1>::type>::value && _Lvalue_arity_ok<typename _Lvalue_probe_memptr<3, _F>::type, 8>::value;
};
#endif

template <typename _F, typename _R, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct __is_lvalue_callable_8
    : public integral_constant<
          bool,
          _Lvalue_call_probe_8<_Lvalue_call_form<_F>::value, _F,
                                 _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>::value &&
              _Lvalue_conv_probe_8<is_void<_R>::value,
                                     _Lvalue_call_form<_F>::value, _F,
                                     _R, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>::value>
{
};

} // namespace functional
} // namespace detail

// GCC functional 第 1525 行：function 前置声明（_Function_base::_M_not_empty_function
// 的形参需要完整声明）。
template <typename _Signature>
class function;

/*
 * _Function_base：GCC functional 第 1529-1697 行的结构保留。
 * C++98 差异：__stored_locally 恒 false（无 is_trivially_copyable），
 * 因此 _M_clone/_M_destroy/_M_init_functor 恒走堆路径；_Manager_type /
 * _M_manager / _Any_data / _M_functor 成员与管理器语义保持不变。
 */
class _Function_base
{
public:
  static const ::std::size_t _M_max_size = sizeof(_Nocopy_types);
  static const ::std::size_t _M_max_align = CXX14_ALIGNOF(_Nocopy_types);

  template <typename _Functor>
  class _Base_manager
  {
  protected:
    typedef false_type _Local_storage;

    static _Functor*
    _M_get_pointer(const _Any_data& __source)
    {
      return const_cast<_Functor*>(__source._M_access<_Functor*>());
    }

    static void
    _M_clone(_Any_data& __dest, const _Any_data& __source, true_type)
    {
      ::new (__dest._M_access()) _Functor(__source._M_access<_Functor>());
    }

    static void
    _M_clone(_Any_data& __dest, const _Any_data& __source, false_type)
    {
      __dest._M_access<_Functor*>() =
          new _Functor(*__source._M_access<_Functor*>());
    }

    static void
    _M_destroy(_Any_data& __victim, true_type)
    {
      __victim._M_access<_Functor>().~_Functor();
    }

    static void
    _M_destroy(_Any_data& __victim, false_type)
    {
      delete __victim._M_access<_Functor*>();
    }

  public:
    static bool
    _M_manager(_Any_data& __dest, const _Any_data& __source,
               _Manager_operation __op)
    {
      switch (__op)
        {
#if CXX14_COMPILER_HAS_RTTI
        case __get_type_info:
          __dest._M_access<const ::std::type_info*>() = &typeid(_Functor);
          break;
#endif
        case __get_functor_ptr:
          __dest._M_access<_Functor*>() = _M_get_pointer(__source);
          break;

        case __clone_functor:
          _M_clone(__dest, __source, _Local_storage());
          break;

        case __destroy_functor:
          _M_destroy(__dest, _Local_storage());
          break;

        // BUG-FUNCTIONAL-012（基线 R8）：-fno-rtti 时 __get_type_info 分支被
        // 条件编译剔除，若 switch 无 default 则 -Wall/-Wextra 报
        // “enumeration value '__get_type_info' not handled in switch”。
        // GCC 6.4 该 switch 位于系统头、告警被屏蔽；本库是用户头，故显式
        // 兜底（同时防御未来新增操作码）。
        default:
          break;
        }
      return false;
    }

    static void
    _M_init_functor(_Any_data& __functor, const _Functor& __f)
    {
      _M_init_functor(__functor, __f, _Local_storage());
    }

    template <typename _Signature>
    static bool
    _M_not_empty_function(const function<_Signature>& __f)
    {
      return static_cast<bool>(__f);
    }

    template <typename _Tp>
    static bool
    _M_not_empty_function(_Tp* __fp)
    {
      return __fp != 0;
    }

    template <typename _Class, typename _Tp>
    static bool
    _M_not_empty_function(_Tp _Class::*__mp)
    {
      return __mp != 0;
    }

    template <typename _Tp>
    static bool
    _M_not_empty_function(const _Tp&)
    {
      return true;
    }

  private:
    static void
    _M_init_functor(_Any_data& __functor, const _Functor& __f, true_type)
    {
      ::new (__functor._M_access()) _Functor(__f);
    }

    static void
    _M_init_functor(_Any_data& __functor, const _Functor& __f, false_type)
    {
      __functor._M_access<_Functor*>() = new _Functor(__f);
    }
  };

  template <typename _Functor>
  class _Ref_manager : public _Base_manager<_Functor*>
  {
    typedef _Function_base::_Base_manager<_Functor*> _Base;

  public:
    static bool
    _M_manager(_Any_data& __dest, const _Any_data& __source,
               _Manager_operation __op)
    {
      switch (__op)
        {
#if CXX14_COMPILER_HAS_RTTI
        case __get_type_info:
          __dest._M_access<const ::std::type_info*>() = &typeid(_Functor);
          break;
#endif
        case __get_functor_ptr:
          __dest._M_access<_Functor*>() = *_Base::_M_get_pointer(__source);
          return is_const<_Functor>::value;

        default:
          _Base::_M_manager(__dest, __source, __op);
        }
      return false;
    }

    static void
    _M_init_functor(_Any_data& __functor, reference_wrapper<_Functor> __f)
    {
      _Base::_M_init_functor(__functor, &__f.get());
    }
  };

  // 空 function 的 _M_functor 未存可调用体；仍显式值初始化，避免 swap/赋值读取
  // 未初始化 union 字节（gtest 的 TEST 内联会以 -Wmaybe-uninitialized 暴露）。
  _Function_base() : _M_functor(), _M_manager(0) { }

  ~_Function_base()
  {
    if (_M_manager)
      _M_manager(_M_functor, _M_functor, __destroy_functor);
  }

  bool _M_empty() const { return !_M_manager; }

  typedef bool (*_Manager_type)(_Any_data&, const _Any_data&,
                                _Manager_operation);

  _Any_data _M_functor;
  _Manager_type _M_manager;
};

template <typename _Signature, typename _Functor>
class _Function_handler;

// GCC functional 第 1703-1800 行 _Function_handler<_Res(), _Functor>
template <typename _Res, typename _Functor>
class _Function_handler<_Res(), _Functor>
    : public _Function_base::_Base_manager<_Functor>
{
  typedef _Function_base::_Base_manager<_Functor> _Base;

public:
  static _Res
  _M_invoke(const _Any_data& __functor)
  {
    return (*_Base::_M_get_pointer(__functor))();
  }

  static bool
  _M_manager(_Any_data& __dest, const _Any_data& __source,
             _Manager_operation __op)
  {
    return _Base::_M_manager(__dest, __source, __op);
  }

  static void
  _M_create(_Any_data& __functor, const _Functor& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

// GCC functional 第 1833-2083 行 function<_Res()>
template <typename _Res>
class function<_Res()>
    : private _Function_base
{
  typedef _Function_base::_Base_manager<_Res (*)()> _Ptr_manager;

  template <typename _Functor>
  void
  _M_init_functor(const _Functor& __f)
  {
    // BUG-FUNCTIONAL-003：GCC 6.4 functional:2112 在模板构造/赋值路径先做
    // _M_not_empty_function 判空（空函数指针/空成员指针 -> 空 function，
    // 调用才抛 bad_function_call，而不是把空指针当可调用体调用 SEGV）。
    // A-R4-FUNCTIONAL-001：_Functor 可能是函数类型（int(int)），std::function
    // 模板构造按值接收后 decay 为函数指针；这里在落点归一存储类型。
    typedef typename decay<_Functor>::type _StoredFunctor;
    typedef _Function_handler<_Res(), _StoredFunctor> _My_handler;
    if (_My_handler::_M_not_empty_function(__f))
      {
        _My_handler::_M_create(this->_M_functor, __f);
        this->_M_manager = &_My_handler::_M_manager;
        _M_invoker = &_My_handler::_M_invoke;
      }
  }

public:
  typedef _Res result_type;

  function() : _Function_base(), _M_invoker(0) { }

  function(const function& __f)
      : _Function_base(), _M_invoker(__f._M_invoker)
  {
    if (__f._M_manager)
      __f._M_manager(this->_M_functor, __f._M_functor, __clone_functor);
    this->_M_manager = __f._M_manager;
  }

  function(const cxx14::tag<function>& __f)
      : _Function_base(), _M_invoker(__f.get()._M_invoker)
  {
    this->_M_functor = __f.get()._M_functor;
    this->_M_manager = __f.get()._M_manager;
    __f.get()._M_manager = 0;
    __f.get()._M_invoker = 0;
  }

  template <typename _Functor>
  function(const _Functor& __f,
           typename enable_if<
               detail::functional::__is_lvalue_callable_0<
                   _Functor, _Res>::value,
               int>::type = 0)
      : _Function_base(), _M_invoker(0)
  {
    _M_init_functor(__f);
  }

  function(_Res (*__f)())
      : _Function_base(), _M_invoker(0)
  {
    if (__f)
      _M_init_functor(__f);
  }

  ~function()
  {
  }

  function&
  operator=(const function& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  function&
  operator=(const cxx14::tag<function>& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  template <typename _Functor>
  typename enable_if<
      detail::functional::__is_lvalue_callable_0<
          _Functor, _Res>::value,
      function&>::type
  operator=(const _Functor& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  void
  swap(function& __f)
  {
    _Any_data __tmp_functor = this->_M_functor;
    _Manager_type __tmp_manager = this->_M_manager;
    _Invoker_type __tmp_invoker = _M_invoker;
    this->_M_functor = __f._M_functor;
    this->_M_manager = __f._M_manager;
    _M_invoker = __f._M_invoker;
    __f._M_functor = __tmp_functor;
    __f._M_manager = __tmp_manager;
    __f._M_invoker = __tmp_invoker;
  }

  operator bool() const { return !this->_M_empty(); }

  _Res
  operator()() const
  {
    if (this->_M_empty())
      throw bad_function_call();
    return _M_invoker(this->_M_functor);
  }

#if CXX14_COMPILER_HAS_RTTI
  const ::std::type_info&
  target_type() const
  {
    if (this->_M_empty())
      return typeid(void);
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_type_info);
    return *__dest._M_access<const ::std::type_info*>();
  }

  template <typename _Tp>
  _Tp*
  target()
  {
    if (this->_M_empty() || target_type() != typeid(_Tp))
      return 0;
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_functor_ptr);
    return __dest._M_access<_Tp*>();
  }

  template <typename _Tp>
  const _Tp*
  target() const
  {
    if (this->_M_empty() || target_type() != typeid(_Tp))
      return 0;
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_functor_ptr);
    return __dest._M_access<const _Tp*>();
  }

#endif
private:
  typedef _Res (*_Invoker_type)(const _Any_data&);
  _Invoker_type _M_invoker;
};

// GCC functional 第 1703-1800 行 _Function_handler<_Res(_A1), _Functor>
template <typename _Res, typename _Functor, typename _A1>
class _Function_handler<_Res(_A1), _Functor>
    : public _Function_base::_Base_manager<_Functor>
{
  typedef _Function_base::_Base_manager<_Functor> _Base;

public:
  static _Res
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1)
  {
    return (*_Base::_M_get_pointer(__functor))(__a1);
  }

  static bool
  _M_manager(_Any_data& __dest, const _Any_data& __source,
             _Manager_operation __op)
  {
    return _Base::_M_manager(__dest, __source, __op);
  }

  static void
  _M_create(_Any_data& __functor, const _Functor& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

// GCC functional 第 1833-2083 行 function<_Res(_A1)>
template <typename _Res, typename _A1>
class function<_Res(_A1)>
    : private _Function_base
{
  typedef _Function_base::_Base_manager<_Res (*)(_A1)> _Ptr_manager;

  template <typename _Functor>
  void
  _M_init_functor(const _Functor& __f)
  {
    // BUG-FUNCTIONAL-003：GCC 6.4 functional:2112 在模板构造/赋值路径先做
    // _M_not_empty_function 判空（空函数指针/空成员指针 -> 空 function，
    // 调用才抛 bad_function_call，而不是把空指针当可调用体调用 SEGV）。
    // A-R4-FUNCTIONAL-001：_Functor 可能是函数类型（int(int)），std::function
    // 模板构造按值接收后 decay 为函数指针；这里在落点归一存储类型。
    typedef typename decay<_Functor>::type _StoredFunctor;
    typedef _Function_handler<_Res(_A1), _StoredFunctor> _My_handler;
    if (_My_handler::_M_not_empty_function(__f))
      {
        _My_handler::_M_create(this->_M_functor, __f);
        this->_M_manager = &_My_handler::_M_manager;
        _M_invoker = &_My_handler::_M_invoke;
      }
  }

public:
  typedef _Res result_type;

  function() : _Function_base(), _M_invoker(0) { }

  function(const function& __f)
      : _Function_base(), _M_invoker(__f._M_invoker)
  {
    if (__f._M_manager)
      __f._M_manager(this->_M_functor, __f._M_functor, __clone_functor);
    this->_M_manager = __f._M_manager;
  }

  function(const cxx14::tag<function>& __f)
      : _Function_base(), _M_invoker(__f.get()._M_invoker)
  {
    this->_M_functor = __f.get()._M_functor;
    this->_M_manager = __f.get()._M_manager;
    __f.get()._M_manager = 0;
    __f.get()._M_invoker = 0;
  }

  template <typename _Functor>
  function(const _Functor& __f,
           typename enable_if<
               detail::functional::__is_lvalue_callable_1<
                   _Functor, _Res, _A1>::value,
               int>::type = 0)
      : _Function_base(), _M_invoker(0)
  {
    _M_init_functor(__f);
  }

  function(_Res (*__f)(_A1))
      : _Function_base(), _M_invoker(0)
  {
    if (__f)
      _M_init_functor(__f);
  }

  ~function()
  {
  }

  function&
  operator=(const function& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  function&
  operator=(const cxx14::tag<function>& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  template <typename _Functor>
  typename enable_if<
      detail::functional::__is_lvalue_callable_1<
          _Functor, _Res, _A1>::value,
      function&>::type
  operator=(const _Functor& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  void
  swap(function& __f)
  {
    _Any_data __tmp_functor = this->_M_functor;
    _Manager_type __tmp_manager = this->_M_manager;
    _Invoker_type __tmp_invoker = _M_invoker;
    this->_M_functor = __f._M_functor;
    this->_M_manager = __f._M_manager;
    _M_invoker = __f._M_invoker;
    __f._M_functor = __tmp_functor;
    __f._M_manager = __tmp_manager;
    __f._M_invoker = __tmp_invoker;
  }

  operator bool() const { return !this->_M_empty(); }

  _Res
  operator()(typename detail::functional::_Fn_arg<_A1>::type __a1) const
  {
    if (this->_M_empty())
      throw bad_function_call();
    return _M_invoker(this->_M_functor, __a1);
  }

#if CXX14_COMPILER_HAS_RTTI
  const ::std::type_info&
  target_type() const
  {
    if (this->_M_empty())
      return typeid(void);
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_type_info);
    return *__dest._M_access<const ::std::type_info*>();
  }

  template <typename _Tp>
  _Tp*
  target()
  {
    if (this->_M_empty() || target_type() != typeid(_Tp))
      return 0;
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_functor_ptr);
    return __dest._M_access<_Tp*>();
  }

  template <typename _Tp>
  const _Tp*
  target() const
  {
    if (this->_M_empty() || target_type() != typeid(_Tp))
      return 0;
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_functor_ptr);
    return __dest._M_access<const _Tp*>();
  }

#endif
private:
  typedef _Res (*_Invoker_type)(const _Any_data&, typename detail::functional::_Fn_arg<_A1>::type __a1);
  _Invoker_type _M_invoker;
};

// GCC functional 第 1703-1800 行 _Function_handler<_Res(_A1, _A2), _Functor>
template <typename _Res, typename _Functor, typename _A1, typename _A2>
class _Function_handler<_Res(_A1, _A2), _Functor>
    : public _Function_base::_Base_manager<_Functor>
{
  typedef _Function_base::_Base_manager<_Functor> _Base;

public:
  static _Res
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2)
  {
    return (*_Base::_M_get_pointer(__functor))(__a1, __a2);
  }

  static bool
  _M_manager(_Any_data& __dest, const _Any_data& __source,
             _Manager_operation __op)
  {
    return _Base::_M_manager(__dest, __source, __op);
  }

  static void
  _M_create(_Any_data& __functor, const _Functor& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

// GCC functional 第 1833-2083 行 function<_Res(_A1, _A2)>
template <typename _Res, typename _A1, typename _A2>
class function<_Res(_A1, _A2)>
    : private _Function_base
{
  typedef _Function_base::_Base_manager<_Res (*)(_A1, _A2)> _Ptr_manager;

  template <typename _Functor>
  void
  _M_init_functor(const _Functor& __f)
  {
    // BUG-FUNCTIONAL-003：GCC 6.4 functional:2112 在模板构造/赋值路径先做
    // _M_not_empty_function 判空（空函数指针/空成员指针 -> 空 function，
    // 调用才抛 bad_function_call，而不是把空指针当可调用体调用 SEGV）。
    // A-R4-FUNCTIONAL-001：_Functor 可能是函数类型（int(int)），std::function
    // 模板构造按值接收后 decay 为函数指针；这里在落点归一存储类型。
    typedef typename decay<_Functor>::type _StoredFunctor;
    typedef _Function_handler<_Res(_A1, _A2), _StoredFunctor> _My_handler;
    if (_My_handler::_M_not_empty_function(__f))
      {
        _My_handler::_M_create(this->_M_functor, __f);
        this->_M_manager = &_My_handler::_M_manager;
        _M_invoker = &_My_handler::_M_invoke;
      }
  }

public:
  typedef _Res result_type;

  function() : _Function_base(), _M_invoker(0) { }

  function(const function& __f)
      : _Function_base(), _M_invoker(__f._M_invoker)
  {
    if (__f._M_manager)
      __f._M_manager(this->_M_functor, __f._M_functor, __clone_functor);
    this->_M_manager = __f._M_manager;
  }

  function(const cxx14::tag<function>& __f)
      : _Function_base(), _M_invoker(__f.get()._M_invoker)
  {
    this->_M_functor = __f.get()._M_functor;
    this->_M_manager = __f.get()._M_manager;
    __f.get()._M_manager = 0;
    __f.get()._M_invoker = 0;
  }

  template <typename _Functor>
  function(const _Functor& __f,
           typename enable_if<
               detail::functional::__is_lvalue_callable_2<
                   _Functor, _Res, _A1, _A2>::value,
               int>::type = 0)
      : _Function_base(), _M_invoker(0)
  {
    _M_init_functor(__f);
  }

  function(_Res (*__f)(_A1, _A2))
      : _Function_base(), _M_invoker(0)
  {
    if (__f)
      _M_init_functor(__f);
  }

  ~function()
  {
  }

  function&
  operator=(const function& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  function&
  operator=(const cxx14::tag<function>& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  template <typename _Functor>
  typename enable_if<
      detail::functional::__is_lvalue_callable_2<
          _Functor, _Res, _A1, _A2>::value,
      function&>::type
  operator=(const _Functor& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  void
  swap(function& __f)
  {
    _Any_data __tmp_functor = this->_M_functor;
    _Manager_type __tmp_manager = this->_M_manager;
    _Invoker_type __tmp_invoker = _M_invoker;
    this->_M_functor = __f._M_functor;
    this->_M_manager = __f._M_manager;
    _M_invoker = __f._M_invoker;
    __f._M_functor = __tmp_functor;
    __f._M_manager = __tmp_manager;
    __f._M_invoker = __tmp_invoker;
  }

  operator bool() const { return !this->_M_empty(); }

  _Res
  operator()(typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2) const
  {
    if (this->_M_empty())
      throw bad_function_call();
    return _M_invoker(this->_M_functor, __a1, __a2);
  }

#if CXX14_COMPILER_HAS_RTTI
  const ::std::type_info&
  target_type() const
  {
    if (this->_M_empty())
      return typeid(void);
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_type_info);
    return *__dest._M_access<const ::std::type_info*>();
  }

  template <typename _Tp>
  _Tp*
  target()
  {
    if (this->_M_empty() || target_type() != typeid(_Tp))
      return 0;
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_functor_ptr);
    return __dest._M_access<_Tp*>();
  }

  template <typename _Tp>
  const _Tp*
  target() const
  {
    if (this->_M_empty() || target_type() != typeid(_Tp))
      return 0;
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_functor_ptr);
    return __dest._M_access<const _Tp*>();
  }

#endif
private:
  typedef _Res (*_Invoker_type)(const _Any_data&, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2);
  _Invoker_type _M_invoker;
};

// GCC functional 第 1703-1800 行 _Function_handler<_Res(_A1, _A2, _A3), _Functor>
template <typename _Res, typename _Functor, typename _A1, typename _A2, typename _A3>
class _Function_handler<_Res(_A1, _A2, _A3), _Functor>
    : public _Function_base::_Base_manager<_Functor>
{
  typedef _Function_base::_Base_manager<_Functor> _Base;

public:
  static _Res
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3)
  {
    return (*_Base::_M_get_pointer(__functor))(__a1, __a2, __a3);
  }

  static bool
  _M_manager(_Any_data& __dest, const _Any_data& __source,
             _Manager_operation __op)
  {
    return _Base::_M_manager(__dest, __source, __op);
  }

  static void
  _M_create(_Any_data& __functor, const _Functor& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

// GCC functional 第 1833-2083 行 function<_Res(_A1, _A2, _A3)>
template <typename _Res, typename _A1, typename _A2, typename _A3>
class function<_Res(_A1, _A2, _A3)>
    : private _Function_base
{
  typedef _Function_base::_Base_manager<_Res (*)(_A1, _A2, _A3)> _Ptr_manager;

  template <typename _Functor>
  void
  _M_init_functor(const _Functor& __f)
  {
    // BUG-FUNCTIONAL-003：GCC 6.4 functional:2112 在模板构造/赋值路径先做
    // _M_not_empty_function 判空（空函数指针/空成员指针 -> 空 function，
    // 调用才抛 bad_function_call，而不是把空指针当可调用体调用 SEGV）。
    // A-R4-FUNCTIONAL-001：_Functor 可能是函数类型（int(int)），std::function
    // 模板构造按值接收后 decay 为函数指针；这里在落点归一存储类型。
    typedef typename decay<_Functor>::type _StoredFunctor;
    typedef _Function_handler<_Res(_A1, _A2, _A3), _StoredFunctor> _My_handler;
    if (_My_handler::_M_not_empty_function(__f))
      {
        _My_handler::_M_create(this->_M_functor, __f);
        this->_M_manager = &_My_handler::_M_manager;
        _M_invoker = &_My_handler::_M_invoke;
      }
  }

public:
  typedef _Res result_type;

  function() : _Function_base(), _M_invoker(0) { }

  function(const function& __f)
      : _Function_base(), _M_invoker(__f._M_invoker)
  {
    if (__f._M_manager)
      __f._M_manager(this->_M_functor, __f._M_functor, __clone_functor);
    this->_M_manager = __f._M_manager;
  }

  function(const cxx14::tag<function>& __f)
      : _Function_base(), _M_invoker(__f.get()._M_invoker)
  {
    this->_M_functor = __f.get()._M_functor;
    this->_M_manager = __f.get()._M_manager;
    __f.get()._M_manager = 0;
    __f.get()._M_invoker = 0;
  }

  template <typename _Functor>
  function(const _Functor& __f,
           typename enable_if<
               detail::functional::__is_lvalue_callable_3<
                   _Functor, _Res, _A1, _A2, _A3>::value,
               int>::type = 0)
      : _Function_base(), _M_invoker(0)
  {
    _M_init_functor(__f);
  }

  function(_Res (*__f)(_A1, _A2, _A3))
      : _Function_base(), _M_invoker(0)
  {
    if (__f)
      _M_init_functor(__f);
  }

  ~function()
  {
  }

  function&
  operator=(const function& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  function&
  operator=(const cxx14::tag<function>& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  template <typename _Functor>
  typename enable_if<
      detail::functional::__is_lvalue_callable_3<
          _Functor, _Res, _A1, _A2, _A3>::value,
      function&>::type
  operator=(const _Functor& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  void
  swap(function& __f)
  {
    _Any_data __tmp_functor = this->_M_functor;
    _Manager_type __tmp_manager = this->_M_manager;
    _Invoker_type __tmp_invoker = _M_invoker;
    this->_M_functor = __f._M_functor;
    this->_M_manager = __f._M_manager;
    _M_invoker = __f._M_invoker;
    __f._M_functor = __tmp_functor;
    __f._M_manager = __tmp_manager;
    __f._M_invoker = __tmp_invoker;
  }

  operator bool() const { return !this->_M_empty(); }

  _Res
  operator()(typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3) const
  {
    if (this->_M_empty())
      throw bad_function_call();
    return _M_invoker(this->_M_functor, __a1, __a2, __a3);
  }

#if CXX14_COMPILER_HAS_RTTI
  const ::std::type_info&
  target_type() const
  {
    if (this->_M_empty())
      return typeid(void);
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_type_info);
    return *__dest._M_access<const ::std::type_info*>();
  }

  template <typename _Tp>
  _Tp*
  target()
  {
    if (this->_M_empty() || target_type() != typeid(_Tp))
      return 0;
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_functor_ptr);
    return __dest._M_access<_Tp*>();
  }

  template <typename _Tp>
  const _Tp*
  target() const
  {
    if (this->_M_empty() || target_type() != typeid(_Tp))
      return 0;
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_functor_ptr);
    return __dest._M_access<const _Tp*>();
  }

#endif
private:
  typedef _Res (*_Invoker_type)(const _Any_data&, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3);
  _Invoker_type _M_invoker;
};

// GCC functional 第 1703-1800 行 _Function_handler<_Res(_A1, _A2, _A3, _A4), _Functor>
template <typename _Res, typename _Functor, typename _A1, typename _A2, typename _A3, typename _A4>
class _Function_handler<_Res(_A1, _A2, _A3, _A4), _Functor>
    : public _Function_base::_Base_manager<_Functor>
{
  typedef _Function_base::_Base_manager<_Functor> _Base;

public:
  static _Res
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4)
  {
    return (*_Base::_M_get_pointer(__functor))(__a1, __a2, __a3, __a4);
  }

  static bool
  _M_manager(_Any_data& __dest, const _Any_data& __source,
             _Manager_operation __op)
  {
    return _Base::_M_manager(__dest, __source, __op);
  }

  static void
  _M_create(_Any_data& __functor, const _Functor& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

// GCC functional 第 1833-2083 行 function<_Res(_A1, _A2, _A3, _A4)>
template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4>
class function<_Res(_A1, _A2, _A3, _A4)>
    : private _Function_base
{
  typedef _Function_base::_Base_manager<_Res (*)(_A1, _A2, _A3, _A4)> _Ptr_manager;

  template <typename _Functor>
  void
  _M_init_functor(const _Functor& __f)
  {
    // BUG-FUNCTIONAL-003：GCC 6.4 functional:2112 在模板构造/赋值路径先做
    // _M_not_empty_function 判空（空函数指针/空成员指针 -> 空 function，
    // 调用才抛 bad_function_call，而不是把空指针当可调用体调用 SEGV）。
    // A-R4-FUNCTIONAL-001：_Functor 可能是函数类型（int(int)），std::function
    // 模板构造按值接收后 decay 为函数指针；这里在落点归一存储类型。
    typedef typename decay<_Functor>::type _StoredFunctor;
    typedef _Function_handler<_Res(_A1, _A2, _A3, _A4), _StoredFunctor> _My_handler;
    if (_My_handler::_M_not_empty_function(__f))
      {
        _My_handler::_M_create(this->_M_functor, __f);
        this->_M_manager = &_My_handler::_M_manager;
        _M_invoker = &_My_handler::_M_invoke;
      }
  }

public:
  typedef _Res result_type;

  function() : _Function_base(), _M_invoker(0) { }

  function(const function& __f)
      : _Function_base(), _M_invoker(__f._M_invoker)
  {
    if (__f._M_manager)
      __f._M_manager(this->_M_functor, __f._M_functor, __clone_functor);
    this->_M_manager = __f._M_manager;
  }

  function(const cxx14::tag<function>& __f)
      : _Function_base(), _M_invoker(__f.get()._M_invoker)
  {
    this->_M_functor = __f.get()._M_functor;
    this->_M_manager = __f.get()._M_manager;
    __f.get()._M_manager = 0;
    __f.get()._M_invoker = 0;
  }

  template <typename _Functor>
  function(const _Functor& __f,
           typename enable_if<
               detail::functional::__is_lvalue_callable_4<
                   _Functor, _Res, _A1, _A2, _A3, _A4>::value,
               int>::type = 0)
      : _Function_base(), _M_invoker(0)
  {
    _M_init_functor(__f);
  }

  function(_Res (*__f)(_A1, _A2, _A3, _A4))
      : _Function_base(), _M_invoker(0)
  {
    if (__f)
      _M_init_functor(__f);
  }

  ~function()
  {
  }

  function&
  operator=(const function& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  function&
  operator=(const cxx14::tag<function>& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  template <typename _Functor>
  typename enable_if<
      detail::functional::__is_lvalue_callable_4<
          _Functor, _Res, _A1, _A2, _A3, _A4>::value,
      function&>::type
  operator=(const _Functor& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  void
  swap(function& __f)
  {
    _Any_data __tmp_functor = this->_M_functor;
    _Manager_type __tmp_manager = this->_M_manager;
    _Invoker_type __tmp_invoker = _M_invoker;
    this->_M_functor = __f._M_functor;
    this->_M_manager = __f._M_manager;
    _M_invoker = __f._M_invoker;
    __f._M_functor = __tmp_functor;
    __f._M_manager = __tmp_manager;
    __f._M_invoker = __tmp_invoker;
  }

  operator bool() const { return !this->_M_empty(); }

  _Res
  operator()(typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4) const
  {
    if (this->_M_empty())
      throw bad_function_call();
    return _M_invoker(this->_M_functor, __a1, __a2, __a3, __a4);
  }

#if CXX14_COMPILER_HAS_RTTI
  const ::std::type_info&
  target_type() const
  {
    if (this->_M_empty())
      return typeid(void);
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_type_info);
    return *__dest._M_access<const ::std::type_info*>();
  }

  template <typename _Tp>
  _Tp*
  target()
  {
    if (this->_M_empty() || target_type() != typeid(_Tp))
      return 0;
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_functor_ptr);
    return __dest._M_access<_Tp*>();
  }

  template <typename _Tp>
  const _Tp*
  target() const
  {
    if (this->_M_empty() || target_type() != typeid(_Tp))
      return 0;
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_functor_ptr);
    return __dest._M_access<const _Tp*>();
  }

#endif
private:
  typedef _Res (*_Invoker_type)(const _Any_data&, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4);
  _Invoker_type _M_invoker;
};

// GCC functional 第 1703-1800 行 _Function_handler<_Res(_A1, _A2, _A3, _A4, _A5), _Functor>
template <typename _Res, typename _Functor, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
class _Function_handler<_Res(_A1, _A2, _A3, _A4, _A5), _Functor>
    : public _Function_base::_Base_manager<_Functor>
{
  typedef _Function_base::_Base_manager<_Functor> _Base;

public:
  static _Res
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5)
  {
    return (*_Base::_M_get_pointer(__functor))(__a1, __a2, __a3, __a4, __a5);
  }

  static bool
  _M_manager(_Any_data& __dest, const _Any_data& __source,
             _Manager_operation __op)
  {
    return _Base::_M_manager(__dest, __source, __op);
  }

  static void
  _M_create(_Any_data& __functor, const _Functor& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

// GCC functional 第 1833-2083 行 function<_Res(_A1, _A2, _A3, _A4, _A5)>
template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
class function<_Res(_A1, _A2, _A3, _A4, _A5)>
    : private _Function_base
{
  typedef _Function_base::_Base_manager<_Res (*)(_A1, _A2, _A3, _A4, _A5)> _Ptr_manager;

  template <typename _Functor>
  void
  _M_init_functor(const _Functor& __f)
  {
    // BUG-FUNCTIONAL-003：GCC 6.4 functional:2112 在模板构造/赋值路径先做
    // _M_not_empty_function 判空（空函数指针/空成员指针 -> 空 function，
    // 调用才抛 bad_function_call，而不是把空指针当可调用体调用 SEGV）。
    // A-R4-FUNCTIONAL-001：_Functor 可能是函数类型（int(int)），std::function
    // 模板构造按值接收后 decay 为函数指针；这里在落点归一存储类型。
    typedef typename decay<_Functor>::type _StoredFunctor;
    typedef _Function_handler<_Res(_A1, _A2, _A3, _A4, _A5), _StoredFunctor> _My_handler;
    if (_My_handler::_M_not_empty_function(__f))
      {
        _My_handler::_M_create(this->_M_functor, __f);
        this->_M_manager = &_My_handler::_M_manager;
        _M_invoker = &_My_handler::_M_invoke;
      }
  }

public:
  typedef _Res result_type;

  function() : _Function_base(), _M_invoker(0) { }

  function(const function& __f)
      : _Function_base(), _M_invoker(__f._M_invoker)
  {
    if (__f._M_manager)
      __f._M_manager(this->_M_functor, __f._M_functor, __clone_functor);
    this->_M_manager = __f._M_manager;
  }

  function(const cxx14::tag<function>& __f)
      : _Function_base(), _M_invoker(__f.get()._M_invoker)
  {
    this->_M_functor = __f.get()._M_functor;
    this->_M_manager = __f.get()._M_manager;
    __f.get()._M_manager = 0;
    __f.get()._M_invoker = 0;
  }

  template <typename _Functor>
  function(const _Functor& __f,
           typename enable_if<
               detail::functional::__is_lvalue_callable_5<
                   _Functor, _Res, _A1, _A2, _A3, _A4, _A5>::value,
               int>::type = 0)
      : _Function_base(), _M_invoker(0)
  {
    _M_init_functor(__f);
  }

  function(_Res (*__f)(_A1, _A2, _A3, _A4, _A5))
      : _Function_base(), _M_invoker(0)
  {
    if (__f)
      _M_init_functor(__f);
  }

  ~function()
  {
  }

  function&
  operator=(const function& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  function&
  operator=(const cxx14::tag<function>& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  template <typename _Functor>
  typename enable_if<
      detail::functional::__is_lvalue_callable_5<
          _Functor, _Res, _A1, _A2, _A3, _A4, _A5>::value,
      function&>::type
  operator=(const _Functor& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  void
  swap(function& __f)
  {
    _Any_data __tmp_functor = this->_M_functor;
    _Manager_type __tmp_manager = this->_M_manager;
    _Invoker_type __tmp_invoker = _M_invoker;
    this->_M_functor = __f._M_functor;
    this->_M_manager = __f._M_manager;
    _M_invoker = __f._M_invoker;
    __f._M_functor = __tmp_functor;
    __f._M_manager = __tmp_manager;
    __f._M_invoker = __tmp_invoker;
  }

  operator bool() const { return !this->_M_empty(); }

  _Res
  operator()(typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5) const
  {
    if (this->_M_empty())
      throw bad_function_call();
    return _M_invoker(this->_M_functor, __a1, __a2, __a3, __a4, __a5);
  }

#if CXX14_COMPILER_HAS_RTTI
  const ::std::type_info&
  target_type() const
  {
    if (this->_M_empty())
      return typeid(void);
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_type_info);
    return *__dest._M_access<const ::std::type_info*>();
  }

  template <typename _Tp>
  _Tp*
  target()
  {
    if (this->_M_empty() || target_type() != typeid(_Tp))
      return 0;
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_functor_ptr);
    return __dest._M_access<_Tp*>();
  }

  template <typename _Tp>
  const _Tp*
  target() const
  {
    if (this->_M_empty() || target_type() != typeid(_Tp))
      return 0;
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_functor_ptr);
    return __dest._M_access<const _Tp*>();
  }

#endif
private:
  typedef _Res (*_Invoker_type)(const _Any_data&, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5);
  _Invoker_type _M_invoker;
};

// GCC functional 第 1703-1800 行 _Function_handler<_Res(_A1, _A2, _A3, _A4, _A5, _A6), _Functor>
template <typename _Res, typename _Functor, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
class _Function_handler<_Res(_A1, _A2, _A3, _A4, _A5, _A6), _Functor>
    : public _Function_base::_Base_manager<_Functor>
{
  typedef _Function_base::_Base_manager<_Functor> _Base;

public:
  static _Res
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5, typename detail::functional::_Fn_arg<_A6>::type __a6)
  {
    return (*_Base::_M_get_pointer(__functor))(__a1, __a2, __a3, __a4, __a5, __a6);
  }

  static bool
  _M_manager(_Any_data& __dest, const _Any_data& __source,
             _Manager_operation __op)
  {
    return _Base::_M_manager(__dest, __source, __op);
  }

  static void
  _M_create(_Any_data& __functor, const _Functor& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

// GCC functional 第 1833-2083 行 function<_Res(_A1, _A2, _A3, _A4, _A5, _A6)>
template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
class function<_Res(_A1, _A2, _A3, _A4, _A5, _A6)>
    : private _Function_base
{
  typedef _Function_base::_Base_manager<_Res (*)(_A1, _A2, _A3, _A4, _A5, _A6)> _Ptr_manager;

  template <typename _Functor>
  void
  _M_init_functor(const _Functor& __f)
  {
    // BUG-FUNCTIONAL-003：GCC 6.4 functional:2112 在模板构造/赋值路径先做
    // _M_not_empty_function 判空（空函数指针/空成员指针 -> 空 function，
    // 调用才抛 bad_function_call，而不是把空指针当可调用体调用 SEGV）。
    // A-R4-FUNCTIONAL-001：_Functor 可能是函数类型（int(int)），std::function
    // 模板构造按值接收后 decay 为函数指针；这里在落点归一存储类型。
    typedef typename decay<_Functor>::type _StoredFunctor;
    typedef _Function_handler<_Res(_A1, _A2, _A3, _A4, _A5, _A6), _StoredFunctor> _My_handler;
    if (_My_handler::_M_not_empty_function(__f))
      {
        _My_handler::_M_create(this->_M_functor, __f);
        this->_M_manager = &_My_handler::_M_manager;
        _M_invoker = &_My_handler::_M_invoke;
      }
  }

public:
  typedef _Res result_type;

  function() : _Function_base(), _M_invoker(0) { }

  function(const function& __f)
      : _Function_base(), _M_invoker(__f._M_invoker)
  {
    if (__f._M_manager)
      __f._M_manager(this->_M_functor, __f._M_functor, __clone_functor);
    this->_M_manager = __f._M_manager;
  }

  function(const cxx14::tag<function>& __f)
      : _Function_base(), _M_invoker(__f.get()._M_invoker)
  {
    this->_M_functor = __f.get()._M_functor;
    this->_M_manager = __f.get()._M_manager;
    __f.get()._M_manager = 0;
    __f.get()._M_invoker = 0;
  }

  template <typename _Functor>
  function(const _Functor& __f,
           typename enable_if<
               detail::functional::__is_lvalue_callable_6<
                   _Functor, _Res, _A1, _A2, _A3, _A4, _A5, _A6>::value,
               int>::type = 0)
      : _Function_base(), _M_invoker(0)
  {
    _M_init_functor(__f);
  }

  function(_Res (*__f)(_A1, _A2, _A3, _A4, _A5, _A6))
      : _Function_base(), _M_invoker(0)
  {
    if (__f)
      _M_init_functor(__f);
  }

  ~function()
  {
  }

  function&
  operator=(const function& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  function&
  operator=(const cxx14::tag<function>& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  template <typename _Functor>
  typename enable_if<
      detail::functional::__is_lvalue_callable_6<
          _Functor, _Res, _A1, _A2, _A3, _A4, _A5, _A6>::value,
      function&>::type
  operator=(const _Functor& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  void
  swap(function& __f)
  {
    _Any_data __tmp_functor = this->_M_functor;
    _Manager_type __tmp_manager = this->_M_manager;
    _Invoker_type __tmp_invoker = _M_invoker;
    this->_M_functor = __f._M_functor;
    this->_M_manager = __f._M_manager;
    _M_invoker = __f._M_invoker;
    __f._M_functor = __tmp_functor;
    __f._M_manager = __tmp_manager;
    __f._M_invoker = __tmp_invoker;
  }

  operator bool() const { return !this->_M_empty(); }

  _Res
  operator()(typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5, typename detail::functional::_Fn_arg<_A6>::type __a6) const
  {
    if (this->_M_empty())
      throw bad_function_call();
    return _M_invoker(this->_M_functor, __a1, __a2, __a3, __a4, __a5, __a6);
  }

#if CXX14_COMPILER_HAS_RTTI
  const ::std::type_info&
  target_type() const
  {
    if (this->_M_empty())
      return typeid(void);
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_type_info);
    return *__dest._M_access<const ::std::type_info*>();
  }

  template <typename _Tp>
  _Tp*
  target()
  {
    if (this->_M_empty() || target_type() != typeid(_Tp))
      return 0;
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_functor_ptr);
    return __dest._M_access<_Tp*>();
  }

  template <typename _Tp>
  const _Tp*
  target() const
  {
    if (this->_M_empty() || target_type() != typeid(_Tp))
      return 0;
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_functor_ptr);
    return __dest._M_access<const _Tp*>();
  }

#endif
private:
  typedef _Res (*_Invoker_type)(const _Any_data&, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5, typename detail::functional::_Fn_arg<_A6>::type __a6);
  _Invoker_type _M_invoker;
};

// GCC functional 第 1703-1800 行 _Function_handler<_Res(_A1, _A2, _A3, _A4, _A5, _A6, _A7), _Functor>
template <typename _Res, typename _Functor, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
class _Function_handler<_Res(_A1, _A2, _A3, _A4, _A5, _A6, _A7), _Functor>
    : public _Function_base::_Base_manager<_Functor>
{
  typedef _Function_base::_Base_manager<_Functor> _Base;

public:
  static _Res
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5, typename detail::functional::_Fn_arg<_A6>::type __a6, typename detail::functional::_Fn_arg<_A7>::type __a7)
  {
    return (*_Base::_M_get_pointer(__functor))(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }

  static bool
  _M_manager(_Any_data& __dest, const _Any_data& __source,
             _Manager_operation __op)
  {
    return _Base::_M_manager(__dest, __source, __op);
  }

  static void
  _M_create(_Any_data& __functor, const _Functor& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

// GCC functional 第 1833-2083 行 function<_Res(_A1, _A2, _A3, _A4, _A5, _A6, _A7)>
template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
class function<_Res(_A1, _A2, _A3, _A4, _A5, _A6, _A7)>
    : private _Function_base
{
  typedef _Function_base::_Base_manager<_Res (*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7)> _Ptr_manager;

  template <typename _Functor>
  void
  _M_init_functor(const _Functor& __f)
  {
    // BUG-FUNCTIONAL-003：GCC 6.4 functional:2112 在模板构造/赋值路径先做
    // _M_not_empty_function 判空（空函数指针/空成员指针 -> 空 function，
    // 调用才抛 bad_function_call，而不是把空指针当可调用体调用 SEGV）。
    // A-R4-FUNCTIONAL-001：_Functor 可能是函数类型（int(int)），std::function
    // 模板构造按值接收后 decay 为函数指针；这里在落点归一存储类型。
    typedef typename decay<_Functor>::type _StoredFunctor;
    typedef _Function_handler<_Res(_A1, _A2, _A3, _A4, _A5, _A6, _A7), _StoredFunctor> _My_handler;
    if (_My_handler::_M_not_empty_function(__f))
      {
        _My_handler::_M_create(this->_M_functor, __f);
        this->_M_manager = &_My_handler::_M_manager;
        _M_invoker = &_My_handler::_M_invoke;
      }
  }

public:
  typedef _Res result_type;

  function() : _Function_base(), _M_invoker(0) { }

  function(const function& __f)
      : _Function_base(), _M_invoker(__f._M_invoker)
  {
    if (__f._M_manager)
      __f._M_manager(this->_M_functor, __f._M_functor, __clone_functor);
    this->_M_manager = __f._M_manager;
  }

  function(const cxx14::tag<function>& __f)
      : _Function_base(), _M_invoker(__f.get()._M_invoker)
  {
    this->_M_functor = __f.get()._M_functor;
    this->_M_manager = __f.get()._M_manager;
    __f.get()._M_manager = 0;
    __f.get()._M_invoker = 0;
  }

  template <typename _Functor>
  function(const _Functor& __f,
           typename enable_if<
               detail::functional::__is_lvalue_callable_7<
                   _Functor, _Res, _A1, _A2, _A3, _A4, _A5, _A6, _A7>::value,
               int>::type = 0)
      : _Function_base(), _M_invoker(0)
  {
    _M_init_functor(__f);
  }

  function(_Res (*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7))
      : _Function_base(), _M_invoker(0)
  {
    if (__f)
      _M_init_functor(__f);
  }

  ~function()
  {
  }

  function&
  operator=(const function& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  function&
  operator=(const cxx14::tag<function>& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  template <typename _Functor>
  typename enable_if<
      detail::functional::__is_lvalue_callable_7<
          _Functor, _Res, _A1, _A2, _A3, _A4, _A5, _A6, _A7>::value,
      function&>::type
  operator=(const _Functor& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  void
  swap(function& __f)
  {
    _Any_data __tmp_functor = this->_M_functor;
    _Manager_type __tmp_manager = this->_M_manager;
    _Invoker_type __tmp_invoker = _M_invoker;
    this->_M_functor = __f._M_functor;
    this->_M_manager = __f._M_manager;
    _M_invoker = __f._M_invoker;
    __f._M_functor = __tmp_functor;
    __f._M_manager = __tmp_manager;
    __f._M_invoker = __tmp_invoker;
  }

  operator bool() const { return !this->_M_empty(); }

  _Res
  operator()(typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5, typename detail::functional::_Fn_arg<_A6>::type __a6, typename detail::functional::_Fn_arg<_A7>::type __a7) const
  {
    if (this->_M_empty())
      throw bad_function_call();
    return _M_invoker(this->_M_functor, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }

#if CXX14_COMPILER_HAS_RTTI
  const ::std::type_info&
  target_type() const
  {
    if (this->_M_empty())
      return typeid(void);
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_type_info);
    return *__dest._M_access<const ::std::type_info*>();
  }

  template <typename _Tp>
  _Tp*
  target()
  {
    if (this->_M_empty() || target_type() != typeid(_Tp))
      return 0;
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_functor_ptr);
    return __dest._M_access<_Tp*>();
  }

  template <typename _Tp>
  const _Tp*
  target() const
  {
    if (this->_M_empty() || target_type() != typeid(_Tp))
      return 0;
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_functor_ptr);
    return __dest._M_access<const _Tp*>();
  }

#endif
private:
  typedef _Res (*_Invoker_type)(const _Any_data&, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5, typename detail::functional::_Fn_arg<_A6>::type __a6, typename detail::functional::_Fn_arg<_A7>::type __a7);
  _Invoker_type _M_invoker;
};

// GCC functional 第 1703-1800 行 _Function_handler<_Res(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8), _Functor>
template <typename _Res, typename _Functor, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
class _Function_handler<_Res(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8), _Functor>
    : public _Function_base::_Base_manager<_Functor>
{
  typedef _Function_base::_Base_manager<_Functor> _Base;

public:
  static _Res
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5, typename detail::functional::_Fn_arg<_A6>::type __a6, typename detail::functional::_Fn_arg<_A7>::type __a7, typename detail::functional::_Fn_arg<_A8>::type __a8)
  {
    return (*_Base::_M_get_pointer(__functor))(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
  }

  static bool
  _M_manager(_Any_data& __dest, const _Any_data& __source,
             _Manager_operation __op)
  {
    return _Base::_M_manager(__dest, __source, __op);
  }

  static void
  _M_create(_Any_data& __functor, const _Functor& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

// GCC functional 第 1833-2083 行 function<_Res(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)>
template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
class function<_Res(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)>
    : private _Function_base
{
  typedef _Function_base::_Base_manager<_Res (*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)> _Ptr_manager;

  template <typename _Functor>
  void
  _M_init_functor(const _Functor& __f)
  {
    // BUG-FUNCTIONAL-003：GCC 6.4 functional:2112 在模板构造/赋值路径先做
    // _M_not_empty_function 判空（空函数指针/空成员指针 -> 空 function，
    // 调用才抛 bad_function_call，而不是把空指针当可调用体调用 SEGV）。
    // A-R4-FUNCTIONAL-001：_Functor 可能是函数类型（int(int)），std::function
    // 模板构造按值接收后 decay 为函数指针；这里在落点归一存储类型。
    typedef typename decay<_Functor>::type _StoredFunctor;
    typedef _Function_handler<_Res(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8), _StoredFunctor> _My_handler;
    if (_My_handler::_M_not_empty_function(__f))
      {
        _My_handler::_M_create(this->_M_functor, __f);
        this->_M_manager = &_My_handler::_M_manager;
        _M_invoker = &_My_handler::_M_invoke;
      }
  }

public:
  typedef _Res result_type;

  function() : _Function_base(), _M_invoker(0) { }

  function(const function& __f)
      : _Function_base(), _M_invoker(__f._M_invoker)
  {
    if (__f._M_manager)
      __f._M_manager(this->_M_functor, __f._M_functor, __clone_functor);
    this->_M_manager = __f._M_manager;
  }

  function(const cxx14::tag<function>& __f)
      : _Function_base(), _M_invoker(__f.get()._M_invoker)
  {
    this->_M_functor = __f.get()._M_functor;
    this->_M_manager = __f.get()._M_manager;
    __f.get()._M_manager = 0;
    __f.get()._M_invoker = 0;
  }

  template <typename _Functor>
  function(const _Functor& __f,
           typename enable_if<
               detail::functional::__is_lvalue_callable_8<
                   _Functor, _Res, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>::value,
               int>::type = 0)
      : _Function_base(), _M_invoker(0)
  {
    _M_init_functor(__f);
  }

  function(_Res (*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8))
      : _Function_base(), _M_invoker(0)
  {
    if (__f)
      _M_init_functor(__f);
  }

  ~function()
  {
  }

  function&
  operator=(const function& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  function&
  operator=(const cxx14::tag<function>& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  template <typename _Functor>
  typename enable_if<
      detail::functional::__is_lvalue_callable_8<
          _Functor, _Res, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>::value,
      function&>::type
  operator=(const _Functor& __f)
  {
    function __tmp(__f);
    this->swap(__tmp);
    return *this;
  }

  void
  swap(function& __f)
  {
    _Any_data __tmp_functor = this->_M_functor;
    _Manager_type __tmp_manager = this->_M_manager;
    _Invoker_type __tmp_invoker = _M_invoker;
    this->_M_functor = __f._M_functor;
    this->_M_manager = __f._M_manager;
    _M_invoker = __f._M_invoker;
    __f._M_functor = __tmp_functor;
    __f._M_manager = __tmp_manager;
    __f._M_invoker = __tmp_invoker;
  }

  operator bool() const { return !this->_M_empty(); }

  _Res
  operator()(typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5, typename detail::functional::_Fn_arg<_A6>::type __a6, typename detail::functional::_Fn_arg<_A7>::type __a7, typename detail::functional::_Fn_arg<_A8>::type __a8) const
  {
    if (this->_M_empty())
      throw bad_function_call();
    return _M_invoker(this->_M_functor, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
  }

#if CXX14_COMPILER_HAS_RTTI
  const ::std::type_info&
  target_type() const
  {
    if (this->_M_empty())
      return typeid(void);
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_type_info);
    return *__dest._M_access<const ::std::type_info*>();
  }

  template <typename _Tp>
  _Tp*
  target()
  {
    if (this->_M_empty() || target_type() != typeid(_Tp))
      return 0;
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_functor_ptr);
    return __dest._M_access<_Tp*>();
  }

  template <typename _Tp>
  const _Tp*
  target() const
  {
    if (this->_M_empty() || target_type() != typeid(_Tp))
      return 0;
    _Any_data __dest;
    this->_M_manager(__dest, this->_M_functor, __get_functor_ptr);
    return __dest._M_access<const _Tp*>();
  }

#endif
private:
  typedef _Res (*_Invoker_type)(const _Any_data&, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5, typename detail::functional::_Fn_arg<_A6>::type __a6, typename detail::functional::_Fn_arg<_A7>::type __a7, typename detail::functional::_Fn_arg<_A8>::type __a8);
  _Invoker_type _M_invoker;
};


// ===========================================================================
// BUG-FUNCTIONAL-001 / 002：补齐 GCC 6.4 functional:1738-1832 的
// _Function_handler 专用化（C++98 定长 0~8 元，逐元数显式展开）：
//   1) void 结果族：返回值可转换为 void 的任意可调用体（返回值丢弃）；
//   2) reference_wrapper 族：解包后直接调用被包裹对象（GCC 的
//      __callable_functor 语义），修复“无 result_type 函数对象经 ref 构造
//      function 硬错”；按 oracle 口径按值存 wrapper（target_type 仍报告
//      typeid(reference_wrapper<F>)，与 g++11/15 std 一致）。
//   3) 成员指针族：_Member _Class::* 经 _Simple_type_wrapper 存储 + mem_fn
//      调用（GCC 6.4 functional:1783-1832）；target_type 报告成员指针类型。
// 每个 handler 同时提供 _M_create/_M_manager/_M_invoke，供 function 的
// _M_init_functor 使用；_M_not_empty_function 由各自 manager 基类继承
// （空函数指针/空成员指针 -> 空 function，见 BUG-FUNCTIONAL-003）。
// ===========================================================================
namespace detail
{
namespace functional
{

// 成员指针 handler 的公共存储/管理器（GCC 6.4 functional:1783-1816 的
// _Simple_type_wrapper 存储 + __get_type_info/__get_functor_ptr 语义）。
template <typename _MemPtr>
class _Function_memfun_storage
    : public _Function_base::_Base_manager<_Simple_type_wrapper<_MemPtr> >
{
  typedef _MemPtr _Functor;
  typedef _Simple_type_wrapper<_Functor> _Wrapper;
  typedef _Function_base::_Base_manager<_Wrapper> _Base;

public:
  static bool
  _M_manager(_Any_data& __dest, const _Any_data& __source,
             _Manager_operation __op)
  {
    switch (__op)
      {
#if CXX14_COMPILER_HAS_RTTI
      case __get_type_info:
        // 与 GCC 原文一致：目标类型报告为成员指针本身（便于 target<MP>()）。
        __dest._M_access<const ::std::type_info*>() = &typeid(_Functor);
        break;
#endif
      case __get_functor_ptr:
        __dest._M_access<_Functor*>() = _M_get_pmf(__source);
        break;

      default:
        _Base::_M_manager(__dest, __source, __op);
      }
    return false;
  }

  static void
  _M_create(_Any_data& __functor, const _Functor& __f)
  {
    _Base::_M_init_functor(__functor, _Wrapper(__f));
  }

  static _Functor*
  _M_get_pmf(const _Any_data& __functor)
  {
    return &_Base::_M_get_pointer(__functor)->__value;
  }

  static _Functor
  _M_get_pm(const _Any_data& __functor)
  {
    return _Base::_M_get_pointer(__functor)->__value;
  }
};

} // namespace functional
} // namespace detail

// --- void 结果族：丢弃返回值（GCC 6.4 functional:1738-1756）---
template <typename _Functor>
class _Function_handler<void(), _Functor>
    : public _Function_base::_Base_manager<_Functor>
{
  typedef _Function_base::_Base_manager<_Functor> _Base;

public:
  static void
  _M_invoke(const _Any_data& __functor)
  {
    (*_Base::_M_get_pointer(__functor))();
  }

  static bool
  _M_manager(_Any_data& __dest, const _Any_data& __source,
             _Manager_operation __op)
  {
    return _Base::_M_manager(__dest, __source, __op);
  }

  static void
  _M_create(_Any_data& __functor, const _Functor& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

template <typename _Functor, typename _A1>
class _Function_handler<void(_A1), _Functor>
    : public _Function_base::_Base_manager<_Functor>
{
  typedef _Function_base::_Base_manager<_Functor> _Base;

public:
  static void
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1)
  {
    (*_Base::_M_get_pointer(__functor))(__a1);
  }

  static bool
  _M_manager(_Any_data& __dest, const _Any_data& __source,
             _Manager_operation __op)
  {
    return _Base::_M_manager(__dest, __source, __op);
  }

  static void
  _M_create(_Any_data& __functor, const _Functor& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

template <typename _Functor, typename _A1, typename _A2>
class _Function_handler<void(_A1, _A2), _Functor>
    : public _Function_base::_Base_manager<_Functor>
{
  typedef _Function_base::_Base_manager<_Functor> _Base;

public:
  static void
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2)
  {
    (*_Base::_M_get_pointer(__functor))(__a1, __a2);
  }

  static bool
  _M_manager(_Any_data& __dest, const _Any_data& __source,
             _Manager_operation __op)
  {
    return _Base::_M_manager(__dest, __source, __op);
  }

  static void
  _M_create(_Any_data& __functor, const _Functor& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

template <typename _Functor, typename _A1, typename _A2, typename _A3>
class _Function_handler<void(_A1, _A2, _A3), _Functor>
    : public _Function_base::_Base_manager<_Functor>
{
  typedef _Function_base::_Base_manager<_Functor> _Base;

public:
  static void
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3)
  {
    (*_Base::_M_get_pointer(__functor))(__a1, __a2, __a3);
  }

  static bool
  _M_manager(_Any_data& __dest, const _Any_data& __source,
             _Manager_operation __op)
  {
    return _Base::_M_manager(__dest, __source, __op);
  }

  static void
  _M_create(_Any_data& __functor, const _Functor& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

template <typename _Functor, typename _A1, typename _A2, typename _A3, typename _A4>
class _Function_handler<void(_A1, _A2, _A3, _A4), _Functor>
    : public _Function_base::_Base_manager<_Functor>
{
  typedef _Function_base::_Base_manager<_Functor> _Base;

public:
  static void
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4)
  {
    (*_Base::_M_get_pointer(__functor))(__a1, __a2, __a3, __a4);
  }

  static bool
  _M_manager(_Any_data& __dest, const _Any_data& __source,
             _Manager_operation __op)
  {
    return _Base::_M_manager(__dest, __source, __op);
  }

  static void
  _M_create(_Any_data& __functor, const _Functor& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

template <typename _Functor, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
class _Function_handler<void(_A1, _A2, _A3, _A4, _A5), _Functor>
    : public _Function_base::_Base_manager<_Functor>
{
  typedef _Function_base::_Base_manager<_Functor> _Base;

public:
  static void
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5)
  {
    (*_Base::_M_get_pointer(__functor))(__a1, __a2, __a3, __a4, __a5);
  }

  static bool
  _M_manager(_Any_data& __dest, const _Any_data& __source,
             _Manager_operation __op)
  {
    return _Base::_M_manager(__dest, __source, __op);
  }

  static void
  _M_create(_Any_data& __functor, const _Functor& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

template <typename _Functor, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
class _Function_handler<void(_A1, _A2, _A3, _A4, _A5, _A6), _Functor>
    : public _Function_base::_Base_manager<_Functor>
{
  typedef _Function_base::_Base_manager<_Functor> _Base;

public:
  static void
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5, typename detail::functional::_Fn_arg<_A6>::type __a6)
  {
    (*_Base::_M_get_pointer(__functor))(__a1, __a2, __a3, __a4, __a5, __a6);
  }

  static bool
  _M_manager(_Any_data& __dest, const _Any_data& __source,
             _Manager_operation __op)
  {
    return _Base::_M_manager(__dest, __source, __op);
  }

  static void
  _M_create(_Any_data& __functor, const _Functor& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

template <typename _Functor, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
class _Function_handler<void(_A1, _A2, _A3, _A4, _A5, _A6, _A7), _Functor>
    : public _Function_base::_Base_manager<_Functor>
{
  typedef _Function_base::_Base_manager<_Functor> _Base;

public:
  static void
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5, typename detail::functional::_Fn_arg<_A6>::type __a6, typename detail::functional::_Fn_arg<_A7>::type __a7)
  {
    (*_Base::_M_get_pointer(__functor))(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }

  static bool
  _M_manager(_Any_data& __dest, const _Any_data& __source,
             _Manager_operation __op)
  {
    return _Base::_M_manager(__dest, __source, __op);
  }

  static void
  _M_create(_Any_data& __functor, const _Functor& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

template <typename _Functor, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
class _Function_handler<void(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8), _Functor>
    : public _Function_base::_Base_manager<_Functor>
{
  typedef _Function_base::_Base_manager<_Functor> _Base;

public:
  static void
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5, typename detail::functional::_Fn_arg<_A6>::type __a6, typename detail::functional::_Fn_arg<_A7>::type __a7, typename detail::functional::_Fn_arg<_A8>::type __a8)
  {
    (*_Base::_M_get_pointer(__functor))(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
  }

  static bool
  _M_manager(_Any_data& __dest, const _Any_data& __source,
             _Manager_operation __op)
  {
    return _Base::_M_manager(__dest, __source, __op);
  }

  static void
  _M_create(_Any_data& __functor, const _Functor& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

// --- reference_wrapper 族：解包调用（GCC 6.4 functional:1751-1779 语义）---
template <typename _Res, typename _Functor>
class _Function_handler<_Res(), reference_wrapper<_Functor> >
    : public _Function_base::_Base_manager<reference_wrapper<_Functor> >
{
  typedef _Function_base::_Base_manager<reference_wrapper<_Functor> > _Base;

public:
  static _Res
  _M_invoke(const _Any_data& __functor)
  {
    return __callable_functor(
        (*_Base::_M_get_pointer(__functor)).get())();
  }

  static void
  _M_create(_Any_data& __functor, const reference_wrapper<_Functor>& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

template <typename _Functor>
class _Function_handler<void(), reference_wrapper<_Functor> >
    : public _Function_base::_Base_manager<reference_wrapper<_Functor> >
{
  typedef _Function_base::_Base_manager<reference_wrapper<_Functor> > _Base;

public:
  static void
  _M_invoke(const _Any_data& __functor)
  {
    __callable_functor(
        (*_Base::_M_get_pointer(__functor)).get())();
  }

  static void
  _M_create(_Any_data& __functor, const reference_wrapper<_Functor>& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

template <typename _Res, typename _Functor, typename _A1>
class _Function_handler<_Res(_A1), reference_wrapper<_Functor> >
    : public _Function_base::_Base_manager<reference_wrapper<_Functor> >
{
  typedef _Function_base::_Base_manager<reference_wrapper<_Functor> > _Base;

public:
  static _Res
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1)
  {
    return __callable_functor(
        (*_Base::_M_get_pointer(__functor)).get())(__a1);
  }

  static void
  _M_create(_Any_data& __functor, const reference_wrapper<_Functor>& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

template <typename _Functor, typename _A1>
class _Function_handler<void(_A1), reference_wrapper<_Functor> >
    : public _Function_base::_Base_manager<reference_wrapper<_Functor> >
{
  typedef _Function_base::_Base_manager<reference_wrapper<_Functor> > _Base;

public:
  static void
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1)
  {
    __callable_functor(
        (*_Base::_M_get_pointer(__functor)).get())(__a1);
  }

  static void
  _M_create(_Any_data& __functor, const reference_wrapper<_Functor>& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

template <typename _Res, typename _Functor, typename _A1, typename _A2>
class _Function_handler<_Res(_A1, _A2), reference_wrapper<_Functor> >
    : public _Function_base::_Base_manager<reference_wrapper<_Functor> >
{
  typedef _Function_base::_Base_manager<reference_wrapper<_Functor> > _Base;

public:
  static _Res
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2)
  {
    return __callable_functor(
        (*_Base::_M_get_pointer(__functor)).get())(__a1, __a2);
  }

  static void
  _M_create(_Any_data& __functor, const reference_wrapper<_Functor>& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

template <typename _Functor, typename _A1, typename _A2>
class _Function_handler<void(_A1, _A2), reference_wrapper<_Functor> >
    : public _Function_base::_Base_manager<reference_wrapper<_Functor> >
{
  typedef _Function_base::_Base_manager<reference_wrapper<_Functor> > _Base;

public:
  static void
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2)
  {
    __callable_functor(
        (*_Base::_M_get_pointer(__functor)).get())(__a1, __a2);
  }

  static void
  _M_create(_Any_data& __functor, const reference_wrapper<_Functor>& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

template <typename _Res, typename _Functor, typename _A1, typename _A2, typename _A3>
class _Function_handler<_Res(_A1, _A2, _A3), reference_wrapper<_Functor> >
    : public _Function_base::_Base_manager<reference_wrapper<_Functor> >
{
  typedef _Function_base::_Base_manager<reference_wrapper<_Functor> > _Base;

public:
  static _Res
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3)
  {
    return __callable_functor(
        (*_Base::_M_get_pointer(__functor)).get())(__a1, __a2, __a3);
  }

  static void
  _M_create(_Any_data& __functor, const reference_wrapper<_Functor>& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

template <typename _Functor, typename _A1, typename _A2, typename _A3>
class _Function_handler<void(_A1, _A2, _A3), reference_wrapper<_Functor> >
    : public _Function_base::_Base_manager<reference_wrapper<_Functor> >
{
  typedef _Function_base::_Base_manager<reference_wrapper<_Functor> > _Base;

public:
  static void
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3)
  {
    __callable_functor(
        (*_Base::_M_get_pointer(__functor)).get())(__a1, __a2, __a3);
  }

  static void
  _M_create(_Any_data& __functor, const reference_wrapper<_Functor>& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

template <typename _Res, typename _Functor, typename _A1, typename _A2, typename _A3, typename _A4>
class _Function_handler<_Res(_A1, _A2, _A3, _A4), reference_wrapper<_Functor> >
    : public _Function_base::_Base_manager<reference_wrapper<_Functor> >
{
  typedef _Function_base::_Base_manager<reference_wrapper<_Functor> > _Base;

public:
  static _Res
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4)
  {
    return __callable_functor(
        (*_Base::_M_get_pointer(__functor)).get())(__a1, __a2, __a3, __a4);
  }

  static void
  _M_create(_Any_data& __functor, const reference_wrapper<_Functor>& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

template <typename _Functor, typename _A1, typename _A2, typename _A3, typename _A4>
class _Function_handler<void(_A1, _A2, _A3, _A4), reference_wrapper<_Functor> >
    : public _Function_base::_Base_manager<reference_wrapper<_Functor> >
{
  typedef _Function_base::_Base_manager<reference_wrapper<_Functor> > _Base;

public:
  static void
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4)
  {
    __callable_functor(
        (*_Base::_M_get_pointer(__functor)).get())(__a1, __a2, __a3, __a4);
  }

  static void
  _M_create(_Any_data& __functor, const reference_wrapper<_Functor>& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

template <typename _Res, typename _Functor, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
class _Function_handler<_Res(_A1, _A2, _A3, _A4, _A5), reference_wrapper<_Functor> >
    : public _Function_base::_Base_manager<reference_wrapper<_Functor> >
{
  typedef _Function_base::_Base_manager<reference_wrapper<_Functor> > _Base;

public:
  static _Res
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5)
  {
    return __callable_functor(
        (*_Base::_M_get_pointer(__functor)).get())(__a1, __a2, __a3, __a4, __a5);
  }

  static void
  _M_create(_Any_data& __functor, const reference_wrapper<_Functor>& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

template <typename _Functor, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
class _Function_handler<void(_A1, _A2, _A3, _A4, _A5), reference_wrapper<_Functor> >
    : public _Function_base::_Base_manager<reference_wrapper<_Functor> >
{
  typedef _Function_base::_Base_manager<reference_wrapper<_Functor> > _Base;

public:
  static void
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5)
  {
    __callable_functor(
        (*_Base::_M_get_pointer(__functor)).get())(__a1, __a2, __a3, __a4, __a5);
  }

  static void
  _M_create(_Any_data& __functor, const reference_wrapper<_Functor>& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

template <typename _Res, typename _Functor, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
class _Function_handler<_Res(_A1, _A2, _A3, _A4, _A5, _A6), reference_wrapper<_Functor> >
    : public _Function_base::_Base_manager<reference_wrapper<_Functor> >
{
  typedef _Function_base::_Base_manager<reference_wrapper<_Functor> > _Base;

public:
  static _Res
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5, typename detail::functional::_Fn_arg<_A6>::type __a6)
  {
    return __callable_functor(
        (*_Base::_M_get_pointer(__functor)).get())(__a1, __a2, __a3, __a4, __a5, __a6);
  }

  static void
  _M_create(_Any_data& __functor, const reference_wrapper<_Functor>& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

template <typename _Functor, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
class _Function_handler<void(_A1, _A2, _A3, _A4, _A5, _A6), reference_wrapper<_Functor> >
    : public _Function_base::_Base_manager<reference_wrapper<_Functor> >
{
  typedef _Function_base::_Base_manager<reference_wrapper<_Functor> > _Base;

public:
  static void
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5, typename detail::functional::_Fn_arg<_A6>::type __a6)
  {
    __callable_functor(
        (*_Base::_M_get_pointer(__functor)).get())(__a1, __a2, __a3, __a4, __a5, __a6);
  }

  static void
  _M_create(_Any_data& __functor, const reference_wrapper<_Functor>& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

template <typename _Res, typename _Functor, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
class _Function_handler<_Res(_A1, _A2, _A3, _A4, _A5, _A6, _A7), reference_wrapper<_Functor> >
    : public _Function_base::_Base_manager<reference_wrapper<_Functor> >
{
  typedef _Function_base::_Base_manager<reference_wrapper<_Functor> > _Base;

public:
  static _Res
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5, typename detail::functional::_Fn_arg<_A6>::type __a6, typename detail::functional::_Fn_arg<_A7>::type __a7)
  {
    return __callable_functor(
        (*_Base::_M_get_pointer(__functor)).get())(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }

  static void
  _M_create(_Any_data& __functor, const reference_wrapper<_Functor>& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

template <typename _Functor, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
class _Function_handler<void(_A1, _A2, _A3, _A4, _A5, _A6, _A7), reference_wrapper<_Functor> >
    : public _Function_base::_Base_manager<reference_wrapper<_Functor> >
{
  typedef _Function_base::_Base_manager<reference_wrapper<_Functor> > _Base;

public:
  static void
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5, typename detail::functional::_Fn_arg<_A6>::type __a6, typename detail::functional::_Fn_arg<_A7>::type __a7)
  {
    __callable_functor(
        (*_Base::_M_get_pointer(__functor)).get())(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }

  static void
  _M_create(_Any_data& __functor, const reference_wrapper<_Functor>& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

template <typename _Res, typename _Functor, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
class _Function_handler<_Res(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8), reference_wrapper<_Functor> >
    : public _Function_base::_Base_manager<reference_wrapper<_Functor> >
{
  typedef _Function_base::_Base_manager<reference_wrapper<_Functor> > _Base;

public:
  static _Res
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5, typename detail::functional::_Fn_arg<_A6>::type __a6, typename detail::functional::_Fn_arg<_A7>::type __a7, typename detail::functional::_Fn_arg<_A8>::type __a8)
  {
    return __callable_functor(
        (*_Base::_M_get_pointer(__functor)).get())(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
  }

  static void
  _M_create(_Any_data& __functor, const reference_wrapper<_Functor>& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

template <typename _Functor, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
class _Function_handler<void(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8), reference_wrapper<_Functor> >
    : public _Function_base::_Base_manager<reference_wrapper<_Functor> >
{
  typedef _Function_base::_Base_manager<reference_wrapper<_Functor> > _Base;

public:
  static void
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5, typename detail::functional::_Fn_arg<_A6>::type __a6, typename detail::functional::_Fn_arg<_A7>::type __a7, typename detail::functional::_Fn_arg<_A8>::type __a8)
  {
    __callable_functor(
        (*_Base::_M_get_pointer(__functor)).get())(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
  }

  static void
  _M_create(_Any_data& __functor, const reference_wrapper<_Functor>& __f)
  {
    _Base::_M_init_functor(__functor, __f);
  }
};

// --- 成员指针族：_Simple_type_wrapper 存储 + mem_fn 调用（GCC 6.4 functional:1783-1832）---
template <typename _Member, typename _Class>
class _Function_handler<void(), _Member _Class::*>
    : public detail::functional::_Function_memfun_storage<_Member _Class::*>
{
public:
  static void
  _M_invoke(const _Any_data& __functor)
  {
    ::cxx14::mem_fn(
        detail::functional::_Function_memfun_storage<
            _Member _Class::*>::_M_get_pm(__functor))();
  }
};

template <typename _Res, typename _Member, typename _Class>
class _Function_handler<_Res(), _Member _Class::*>
    : public _Function_handler<void(), _Member _Class::*>
{
public:
  static _Res
  _M_invoke(const _Any_data& __functor)
  {
    return ::cxx14::mem_fn(
        detail::functional::_Function_memfun_storage<
            _Member _Class::*>::_M_get_pm(__functor))();
  }
};

template <typename _Member, typename _Class, typename _A1>
class _Function_handler<void(_A1), _Member _Class::*>
    : public detail::functional::_Function_memfun_storage<_Member _Class::*>
{
public:
  static void
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1)
  {
    ::cxx14::mem_fn(
        detail::functional::_Function_memfun_storage<
            _Member _Class::*>::_M_get_pm(__functor))(__a1);
  }
};

template <typename _Res, typename _Member, typename _Class, typename _A1>
class _Function_handler<_Res(_A1), _Member _Class::*>
    : public _Function_handler<void(_A1), _Member _Class::*>
{
public:
  static _Res
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1)
  {
    return ::cxx14::mem_fn(
        detail::functional::_Function_memfun_storage<
            _Member _Class::*>::_M_get_pm(__functor))(__a1);
  }
};

template <typename _Member, typename _Class, typename _A1, typename _A2>
class _Function_handler<void(_A1, _A2), _Member _Class::*>
    : public detail::functional::_Function_memfun_storage<_Member _Class::*>
{
public:
  static void
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2)
  {
    ::cxx14::mem_fn(
        detail::functional::_Function_memfun_storage<
            _Member _Class::*>::_M_get_pm(__functor))(__a1, __a2);
  }
};

template <typename _Res, typename _Member, typename _Class, typename _A1, typename _A2>
class _Function_handler<_Res(_A1, _A2), _Member _Class::*>
    : public _Function_handler<void(_A1, _A2), _Member _Class::*>
{
public:
  static _Res
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2)
  {
    return ::cxx14::mem_fn(
        detail::functional::_Function_memfun_storage<
            _Member _Class::*>::_M_get_pm(__functor))(__a1, __a2);
  }
};

template <typename _Member, typename _Class, typename _A1, typename _A2, typename _A3>
class _Function_handler<void(_A1, _A2, _A3), _Member _Class::*>
    : public detail::functional::_Function_memfun_storage<_Member _Class::*>
{
public:
  static void
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3)
  {
    ::cxx14::mem_fn(
        detail::functional::_Function_memfun_storage<
            _Member _Class::*>::_M_get_pm(__functor))(__a1, __a2, __a3);
  }
};

template <typename _Res, typename _Member, typename _Class, typename _A1, typename _A2, typename _A3>
class _Function_handler<_Res(_A1, _A2, _A3), _Member _Class::*>
    : public _Function_handler<void(_A1, _A2, _A3), _Member _Class::*>
{
public:
  static _Res
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3)
  {
    return ::cxx14::mem_fn(
        detail::functional::_Function_memfun_storage<
            _Member _Class::*>::_M_get_pm(__functor))(__a1, __a2, __a3);
  }
};

template <typename _Member, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
class _Function_handler<void(_A1, _A2, _A3, _A4), _Member _Class::*>
    : public detail::functional::_Function_memfun_storage<_Member _Class::*>
{
public:
  static void
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4)
  {
    ::cxx14::mem_fn(
        detail::functional::_Function_memfun_storage<
            _Member _Class::*>::_M_get_pm(__functor))(__a1, __a2, __a3, __a4);
  }
};

template <typename _Res, typename _Member, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
class _Function_handler<_Res(_A1, _A2, _A3, _A4), _Member _Class::*>
    : public _Function_handler<void(_A1, _A2, _A3, _A4), _Member _Class::*>
{
public:
  static _Res
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4)
  {
    return ::cxx14::mem_fn(
        detail::functional::_Function_memfun_storage<
            _Member _Class::*>::_M_get_pm(__functor))(__a1, __a2, __a3, __a4);
  }
};

template <typename _Member, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
class _Function_handler<void(_A1, _A2, _A3, _A4, _A5), _Member _Class::*>
    : public detail::functional::_Function_memfun_storage<_Member _Class::*>
{
public:
  static void
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5)
  {
    ::cxx14::mem_fn(
        detail::functional::_Function_memfun_storage<
            _Member _Class::*>::_M_get_pm(__functor))(__a1, __a2, __a3, __a4, __a5);
  }
};

template <typename _Res, typename _Member, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
class _Function_handler<_Res(_A1, _A2, _A3, _A4, _A5), _Member _Class::*>
    : public _Function_handler<void(_A1, _A2, _A3, _A4, _A5), _Member _Class::*>
{
public:
  static _Res
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5)
  {
    return ::cxx14::mem_fn(
        detail::functional::_Function_memfun_storage<
            _Member _Class::*>::_M_get_pm(__functor))(__a1, __a2, __a3, __a4, __a5);
  }
};

template <typename _Member, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
class _Function_handler<void(_A1, _A2, _A3, _A4, _A5, _A6), _Member _Class::*>
    : public detail::functional::_Function_memfun_storage<_Member _Class::*>
{
public:
  static void
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5, typename detail::functional::_Fn_arg<_A6>::type __a6)
  {
    ::cxx14::mem_fn(
        detail::functional::_Function_memfun_storage<
            _Member _Class::*>::_M_get_pm(__functor))(__a1, __a2, __a3, __a4, __a5, __a6);
  }
};

template <typename _Res, typename _Member, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
class _Function_handler<_Res(_A1, _A2, _A3, _A4, _A5, _A6), _Member _Class::*>
    : public _Function_handler<void(_A1, _A2, _A3, _A4, _A5, _A6), _Member _Class::*>
{
public:
  static _Res
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5, typename detail::functional::_Fn_arg<_A6>::type __a6)
  {
    return ::cxx14::mem_fn(
        detail::functional::_Function_memfun_storage<
            _Member _Class::*>::_M_get_pm(__functor))(__a1, __a2, __a3, __a4, __a5, __a6);
  }
};

template <typename _Member, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
class _Function_handler<void(_A1, _A2, _A3, _A4, _A5, _A6, _A7), _Member _Class::*>
    : public detail::functional::_Function_memfun_storage<_Member _Class::*>
{
public:
  static void
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5, typename detail::functional::_Fn_arg<_A6>::type __a6, typename detail::functional::_Fn_arg<_A7>::type __a7)
  {
    ::cxx14::mem_fn(
        detail::functional::_Function_memfun_storage<
            _Member _Class::*>::_M_get_pm(__functor))(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }
};

template <typename _Res, typename _Member, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
class _Function_handler<_Res(_A1, _A2, _A3, _A4, _A5, _A6, _A7), _Member _Class::*>
    : public _Function_handler<void(_A1, _A2, _A3, _A4, _A5, _A6, _A7), _Member _Class::*>
{
public:
  static _Res
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5, typename detail::functional::_Fn_arg<_A6>::type __a6, typename detail::functional::_Fn_arg<_A7>::type __a7)
  {
    return ::cxx14::mem_fn(
        detail::functional::_Function_memfun_storage<
            _Member _Class::*>::_M_get_pm(__functor))(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }
};

template <typename _Member, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
class _Function_handler<void(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8), _Member _Class::*>
    : public detail::functional::_Function_memfun_storage<_Member _Class::*>
{
public:
  static void
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5, typename detail::functional::_Fn_arg<_A6>::type __a6, typename detail::functional::_Fn_arg<_A7>::type __a7, typename detail::functional::_Fn_arg<_A8>::type __a8)
  {
    ::cxx14::mem_fn(
        detail::functional::_Function_memfun_storage<
            _Member _Class::*>::_M_get_pm(__functor))(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
  }
};

template <typename _Res, typename _Member, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
class _Function_handler<_Res(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8), _Member _Class::*>
    : public _Function_handler<void(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8), _Member _Class::*>
{
public:
  static _Res
  _M_invoke(const _Any_data& __functor, typename detail::functional::_Fn_arg<_A1>::type __a1, typename detail::functional::_Fn_arg<_A2>::type __a2, typename detail::functional::_Fn_arg<_A3>::type __a3, typename detail::functional::_Fn_arg<_A4>::type __a4, typename detail::functional::_Fn_arg<_A5>::type __a5, typename detail::functional::_Fn_arg<_A6>::type __a6, typename detail::functional::_Fn_arg<_A7>::type __a7, typename detail::functional::_Fn_arg<_A8>::type __a8)
  {
    return ::cxx14::mem_fn(
        detail::functional::_Function_memfun_storage<
            _Member _Class::*>::_M_get_pm(__functor))(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
  }
};

// GCC functional 第 2191-2234 行：function 的比较与 swap。
template <typename _Signature>
inline void
swap(function<_Signature>& __x, function<_Signature>& __y)
{
  __x.swap(__y);
}

} // namespace cxx14

#endif // _CXX14_FUNCTIONAL_FUNCTION_HPP
