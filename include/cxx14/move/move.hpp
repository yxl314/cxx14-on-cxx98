// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_MOVE_H
#define CXX14_MOVE_H 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

// ===========================================================================
// cxx14/move/move.hpp —— 纯 C++98 的“移动语义”三件套（tag / rvalue / move）
//
// C++98 没有右值引用，也没有 T(T&&) / std::move / std::forward；本头用“显式标记 +
// 持有式载体 + 调用点糖”复刻 C++14 的移动调用点形状，使 GCC 源码可以逐行改造：
//   T y(std::move(x));  -> T y(cxx14::move(x));
//   T(T&& __x)          -> T(const cxx14::tag<T>& __x)
//   T& operator=(T&&)   -> T& operator=(const cxx14::tag<T>&)
// 构件：tag<T>（调用点标记，单指针、开销≈0，get() 返回可写 T&）；rvalue<T>（持有式
// 载体，T 就地对齐存储在内部、构造即窃取，工厂返回值形态，单次消费）；move_traits<T>
// /move_traits_base<T>（公开定制点：steal_from/destroy/move_to_heap/nothrow_move）；
// move/move_if_noexcept/fwd/swap/exchange。
//
// 使用契约：tag 只在一条完整表达式内借用（跨语句用 rvalue<T> 存包装）；移动后源对象
// 「有效但内容未指定」；自定义类型需实现 tag 移动构造/赋值或特化 move_traits<T>；
// C++98 的 copy-init `T d = f()` 仍不可用（用 T d(f()) 或先存载体）。
//
// B 类边界（docs/cxx14兼容说明.md §4 / docs/cxx14模拟-02-STL.md §4）：移动必须显式
// （tag 构造 explicit，普通左值不会隐式移动）；不伪造 T&&、无引用折叠与完美转发
// （fwd/forward 只做单跳保类别转发）；跨 std 边界只能拷贝；const/volatile 左值降级为
// 引用（不窃取）；C++14 无条件 noexcept 以 C++98 CXX14_DETAIL_NOEXCEPT 对齐（move/move_if_noexcept/
// fwd/forward 与 tag 载体构造）；条件 noexcept 不模拟（swap 省略并登记 B）；exchange 按 C++14 无规范
// （C++14 标准不要求 constexpr，1.1.6 不标）；constexpr 以 CXX14_DETAIL_CONSTEXPR 对齐“C++14 可常量
// 求值”的入口（move ①⑤⑥⑦⑧、move_if_noexcept 的拷贝回退分支、fwd/forward 裸左值）；tag/rvalue
// 载体相关入口（move ②③④、move_if_noexcept 的移动分支、fwd/forward 的 tag/rvalue）受 mutable
// 指针写入/addressof 非 constexpr/C++98 载体限制，登记 B；move_if_noexcept 的分支判定用公开定制点近似。
// 已知局限：裸临时量/字面量不能作 move 实参；派生类移动构造需对基类子对象重新打标；
// swap 泛型重载只覆盖类类型（标量/指针用 std::swap）。
// 1.1.2 ref 边界修复：tag<T&> 引用归一覆盖**函数引用/函数类型/数组引用**
// （tag<void(&)()>、tag<void()>、tag<int(&)[N]> 可构造，get() 返回原引用；
// 对应 C++14 的函数/数组右值引用形态）。函数类型没有对象地址，取址走内置 &；
// 载体内部存储构造改用 move_detail::tag_storage_tag 首参，从 tag(T&) 的实参
// 集合分离（否则函数左值实参下 tag(T&) 与 tag(T*) 因函数→指针转换二义）。

#include <cstddef>
#include <new>
#include <algorithm>  // std::swap（元素交换的“无定制 swap”兜底；C++98 声明在 <algorithm>）

/* 编译器设施统一封装（对齐/noreturn/builtin 的跨后端写法）。 */
#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/move/detail/traits_minimal_include.hpp>
#include <cxx14/move/detail/aligned_buffer_include.hpp>
/* 1.1.4：tag 的派生→基类/cv 隐式转换谓词复用 type_traits::is_convertible
   （底层模块，无环；aligned_buffer 已传递引入，这里显式声明依赖）。 */
#include <cxx14/type_traits/type_traits.hpp>

/* 取真实地址（绕过用户重载的一元 operator&）：tag 必须缓存被标记对象的真实
   地址。用户类型合法重载 operator&（COM/CComPtr 风格代理/句柄）时，裸 &v 会
   取到代理对象地址甚至空指针，导致显式 move、swap/exchange 自交换保护、以及
   vector 扩容 / move_iterator 内部构造 tag 的路径搬错对象或空指针崩溃。
   复用库内唯一实现 cxx14::addressof（零依赖叶子头，位于共享 support 层
   <cxx14/detail/platform/support/addressof.hpp>，本模块只经私有 detail 适配头
   引入，避免公共头跨模块 include detail）。 */
#include <cxx14/move/detail/addressof_include.hpp>
/* R18：MSVC /W4 的「模板实例化点 / 异常规范」专有告警面（C4702 不可达
 * 代码、C4244 同型转换、C4121 联合体成员对齐、C4290 忽略异常规范、
 * C4316 堆对象 over-aligned）。
 * 这些站点在 GCC/Clang 下无对应告警，且是 MSVC 的模板实例化产物而非库代码
 * 缺陷；按「库头不产生 MSVC 告警」边界，在本头作用域内定点关闭后恢复
 * （宏在非 MSVC 展开为空，公共头不含平台分支）。
 * C4316（R2 发现）：heap_dispatch 对 over-aligned T 的 `new T(__src)` 是释放
 * 路径（release）的实例化点；C++17 前全局 new 不保证 over-aligned 对齐，契约
 * move:33 已登记为环境级限制，但用户在 /W4 /WX 下实例化 release() 时该告警会让
 * 用户构建失败 —— 属模板实例化产物（警告位置在本头），按上述边界定点关闭。 */
CXX14_DIAGNOSTIC_PUSH_MSVC()
CXX14_DIAGNOSTIC_IGNORE_MSVC(4702)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4244)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4121)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4290)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4316)

namespace cxx14
{

// 前置声明：下面的判定 trait / 载体需要在不完整类型上做偏特化。
template<typename T> class tag;
template<typename T> class rvalue;
template<typename T> struct move_traits;

// 本模块私有的最小元编程设施：来自 detail/traits_minimal.hpp（不复制
// true_type / enable_if / remove_cv 等实现）。
namespace move_detail
{

using ::cxx14::detail::minimal::false_type;
using ::cxx14::detail::minimal::true_type;
using ::cxx14::detail::minimal::enable_if;
using ::cxx14::detail::minimal::conditional;
using ::cxx14::detail::minimal::is_const;
using ::cxx14::detail::minimal::is_volatile;
using ::cxx14::detail::minimal::remove_cv;

// SFINAE 尺寸探针（2 字节 = 命中，1 字节 = 落空）；供多个探测 trait 复用。
struct yes_type { char _M_pad[2]; };
struct no_type  { char _M_pad; };

// 1.1.9 P0（默认实参吸参）：tag 转换构造的 SFINAE“通过”载体。
// C++14 的 `T&&` 转换构造不带第二形参；C++98 实现需要一处默认实参承载
// `enable_if`。若通过类型是指针（旧写法 `enable_if<...>::type* = 0`），
// 调用方可写 `tag<Base>(tag<Derived>(d), 0)`、`(..., {})`、`(..., nullptr)`
// 把默认实参显式喂满，从而绕过“仅当指针可隐式转换才允许”的约束。
// 改为空类后：合法单参调用由私有默认实参 `__tag_ctor_pass()` 填充（经友元
// `tag<...>` 构造，空类复制省略无运行期开销）；越权调用里的 0/指针/整数
// 不能转换为空类，重载不可行；`{}`/`nullptr` 则因构造私有或无转换而拒绝。
// 拷贝构造保持公开：AppleClang 17 严格 C++98 要求按值传递默认实参的临时量
// 具有可访问拷贝构造（`-Wbind-to-temporary-copy`）；`{}` 仍受私有默认构造约束。
// 约束不满足时 `enable_if<false, ...>::type` 仍缺失，在模板实参替换阶段
// SFINAE 掉（与 GCC 6.4 / 宿主 std 的拒绝面一致）。
struct __tag_ctor_pass
{
	__tag_ctor_pass(const __tag_ctor_pass&) CXX14_DETAIL_NOEXCEPT { }

private:
	__tag_ctor_pass() CXX14_DETAIL_NOEXCEPT { }
	template<typename> friend class ::cxx14::tag;
};

// tag 形态判定：tag<U> 与“载体”rvalue<U> 都算 tag 形态（载体派生自 tag）。
template<typename T> struct is_tag_impl : false_type { };
template<typename T> struct is_tag_impl<tag<T> > : true_type { };
template<typename T> struct is_tag_impl<rvalue<T> > : true_type { };

// 载体形态判定：只有 rvalue<U> 算载体（拥有资源的形态）。
template<typename T> struct is_rvalue_impl : false_type { };
template<typename T> struct is_rvalue_impl<rvalue<T> > : true_type { };

// ---- move 六入口分派用的判据（E.2） ---------------------------------------

template<typename T> struct is_array : false_type { };
template<typename T> struct is_array<T[]> : true_type { };
template<typename T, ::std::size_t N> struct is_array<T[N]> : true_type { };

// 类/联合类型探针：非类类型上 “void (U::*)()” 是替换失败，落到省略号重载。
// （纯 C++98，不依赖 __is_class；GCC 4.4 亦可。）
template<typename T>
struct is_class_or_union
{
	template<typename U> static yes_type test(void (U::*)());
	template<typename U> static no_type test(...);

	enum { value = sizeof(test<T>(0)) == sizeof(yes_type) };
};

// 函数类型探测（不依赖编译器内建）：C++98 中函数类型不能被 const 修饰，
// `const T` 对函数类型仍等于 T（cv 被忽略），故 is_const<const T> 为假；
// 数组要排除——C++98 中数组的 cv 修饰落在元素类型上，const 数组不满足
// “const T 是 const 限定类型”，会被误判为函数。
#if CXX14_COMPILER_HAS_MSVC_WARNING_PRAGMA
/* C4180：标准 [dcl.fct]/7 规定函数类型上的 cv 限定被忽略（合法探测手法），
 * MSVC /W4 给信息性告警；仅本模板定点抑制（非全局关告警）。 */
# pragma warning(push)
# pragma warning(disable: 4180)
#endif
template<typename T>
struct is_function
{
	enum { value = (!is_array<T>::value && !is_const<const T>::value) ? 1 : 0 };
};
#if CXX14_COMPILER_HAS_MSVC_WARNING_PRAGMA
# pragma warning(pop)
#endif

// 取「被标记对象」的真实地址（1.1.2 ref 边界修复）：
//   * 普通对象类型：走 cxx14::addressof（绕过用户重载的一元 operator&，BUG-MOVE-001）；
//   * 函数类型（tag<T&> 的 T 为函数类型时，如 tag<void(&)()> / tag<void()>）：
//     函数没有对象地址，addressof 的 “指针→char&” 链对函数左值在 Clang -pedantic
//     下是「函数指针↔对象指针」扩展且语义不适用；函数也不能重载一元 operator&，
//     直接 &v 即真实函数指针。C++14 侧对应函数右值引用（std::get<0>(std::move(
//     std::pair<void(&)(), int>)) 为 void(&&)()），是合法 ref 边界。
template<typename _Tp, bool _IsFunction = is_function<_Tp>::value>
struct tag_address_of
{
	static _Tp* get(_Tp& __v) { return ::cxx14::addressof(__v); }
};

template<typename _Tp>
struct tag_address_of<_Tp, true>
{
	static _Tp* get(_Tp& __v) { return &__v; }
};

// 载体内部存储构造标记：把「指向内部存储」的 tag 构造从 tag(T&) 的实参集合分离。
// 旧实现的两个单参构造 tag(T&) 与 tag(T*) 在函数左值实参下同时可行（函数引用
// 绑定 vs 函数→函数指针转换）而二义，导致 tag<void(&)()> 不可构造、utility 层
// pair<void(&)(), V> 的 tag 版 get 硬错误（1.1.2 ref 边界 P0）。
struct tag_storage_tag { };

// 平凡移动判据（保守子集，改为“补集”写法）：
//   * 平凡 = 非类/联合、非数组、非函数 —— 即算术类型、指针、枚举、成员指针、
//     以及编译器扩展算术（long long 等）都按“move 即拷贝”处理，与 C++14
//     std::move 对它们的可观察行为一致；
//   * 类/联合一律**不判平凡** —— 宁可走 tag 路径（不窃取），也不会把“平凡可
//     拷贝但声明了窃取协议”的类型误判成平凡，避免源状态相反与双删风险。
template<typename T>
struct is_trivial_for_move
{
private:
	typedef typename remove_cv<T>::type _M_base;
public:
	enum
	{
		value = (!is_class_or_union<_M_base>::value
		         && !is_array<T>::value
		         && !is_function<_M_base>::value) ? 1 : 0
	};
};

// 去掉顶层 cv 后的 tag 形态判定（move 的 const/volatile 降级入口要排除
// const tag<T> / const rvalue<T>，否则会与幂等重载争抢实参）。
template<typename T>
struct is_tag_form : is_tag_impl<typename remove_cv<T>::type> { };

// 载体值类型归一：C++98 没有引用折叠，若 tag 的模板
// 实参 T 是引用类型（utility 层 pair<T&, U> 的 tag 版 get 的返回类型就是
// tag<T&>），直接写 T& / T* 会形成“引用的引用 / 指向引用的指针”硬错误。
// 本 trait 先把 T 归一化为被引用类型，再给出统一的引用形态，使
// tag<T&> 与 tag<T> 等价可用（get() 返回的仍是对该对象的引用）。
template<typename T>
struct tag_value
{
	typedef T type;
	typedef T& reference;
};

template<typename T>
struct tag_value<T&>
{
	typedef T type;
	typedef T& reference;
};

// void 惰性特化：tag<void> 占位不标记对象；tag 转换构造的 SFINAE 谓词在实参为
// tag<void> 时只取 tag_value<void>::type（不形成 void& 硬错误）。
template<>
struct tag_value<void>
{
	typedef void type;
};

// ---------------------------------------------------------------------------
// 对齐存储（对齐就地持有 T，替代“载体里放 T* 指向堆对象”）
// 唯一实现见 <detail/aligned_buffer.hpp>（底层复用规范 cxx14::aligned_storage，
// 1/2/4/8/16/32/64/128/256 对齐桶 + over-aligned）。这里保留
// move_detail::aligned_buffer 名字的薄转发；载体 rvalue<T> 的大小/对齐为
// max(sizeof(T), alignof(T))，公开布局不变；超出桶范围仍在实例化期编译失败
// （不会静默错位）。
using ::cxx14::detail::aligned_buffer;

// ---------------------------------------------------------------------------
// “T 是否能由 tag<T> 直接初始化”检测（即 T 是否实现了 tag 移动构造）。
//
// 判定分两档（实现选择宏见平台层 type_traits_probe.hpp）：
//   1) 有 __is_constructible 内建（CXX14_TT_CONSTRUCTIBLE）时用它：探测形态取库
//      契约要求的 T(const tag<T>&)，与 steal_dispatch 实际调用同形。内建的访问检查
//      按语言规则完成 —— 私有/受保护 tag 构造判 0，**不产生硬错误**（表达式探针把
//      访问检查放在 SFINAE 直接上下文之外时，clang 会按标准报硬错误，使“私有 tag
//      构造 + 公有拷贝构造”的可拷贝类型整段编不过；g++ 会把访问错误折叠成替换失败
//      才碰巧通过）。
//   2) 无内建的老编译器（GCC 4.4–9 等）：保留表达式探针 —— 把
//      `sizeof(T(*(tag<T>*)0))` 放进函数形参类型做直接初始化表达式 SFINAE，无效时
//      落到省略号重载。这些 GCC 把访问错误折叠为替换失败（clang 3.x 若无该内建，
//      探针仍有硬错误风险，属 B 类边界）。
//   注意：档 1 对“引用类型 T 的 tag<T&> 探针假阳性”这类旧探针副产物给出语义准确的 0。
// ---------------------------------------------------------------------------
template<typename T>
struct has_tag_ctor
{
#if defined(CXX14_TT_CONSTRUCTIBLE)
	enum { value = __is_constructible(T, const tag<T>&) ? 1 : 0 };
#elif !CXX14_COMPILER_HAS_DEPENDENT_SFINAE_IN_PARAMETER
	/* MSVC 无 CXX14_TT_CONSTRUCTIBLE 的退化分支（仅作能力缺失兜底）。MSVC 的
	   SFINAE 在**形参类型**里对依赖类型构造表达式做 sizeof 探测会误判为不可构造
	   （同表达式放进 decltype/尾置返回类型则正确；GCC/Clang 两种写法等价）。MSVC
	   侧改用 trailing return type + decltype，语义相同：表达式合法 -> 匹配 int
	   重载返回 yes_type；不合法 -> 替换失败落省略号。 */
	template<typename U>
	static auto test(int) -> decltype(U(*(tag<U>*)0), yes_type());

	template<typename U>
	static no_type test(...);

	enum { value = sizeof(test<T>(0)) == sizeof(yes_type) };
#else
	template<typename U>
	static yes_type test(char (*)[sizeof(U(*(tag<U>*)0))]);

	template<typename U>
	static no_type test(...);

	enum { value = sizeof(test<T>(0)) == sizeof(yes_type) };
#endif
};

// “T 是否能由 const tag<T>& 赋值”（即 T 是否实现了 tag 移动赋值）。
// swap/exchange 的三交换/新值赋值需要 tag 赋值入口；只探测 tag 构造会把「explicit
// tag 构造 + 仅拷贝赋值」的合法类型误送入 tag 三交换，导致 `a = cxx14::move(b)`
// 无匹配硬错（std::swap 对等价类型可用）。有 __is_assignable 内建时用内建（访问检查
// 按语言规则完成，私有拷贝赋值不产生硬错误）；老编译器（GCC 4.4–9）保留表达式探针
// （这些 GCC 把访问错误折叠为替换失败，属 B 类边界，与 has_tag_ctor 同口径）。
template<typename T>
struct has_tag_assign
{
#if defined(CXX14_TT_ASSIGNABLE)
	enum { value = __is_assignable(T&, const tag<T>&) ? 1 : 0 };
#else
	template<typename U>
	static yes_type test(char (*)[sizeof(*(U *)0 = *(const tag<U> *)0)]);

	template<typename U>
	static no_type test(...);

	enum { value = sizeof(test<T>(0)) == sizeof(yes_type) };
#endif
};

// “T 是否可拷贝赋值”（`T& = const T&`）：exchange tag 入口在无 tag 赋值时
// 回退到拷贝赋值（混合路径）。
template<typename T>
struct has_copy_assign
{
#if defined(CXX14_TT_ASSIGNABLE)
	enum { value = __is_assignable(T&, const T&) ? 1 : 0 };
#else
	template<typename U>
	static yes_type test(char (*)[sizeof(*(U *)0 = *(const U *)0)]);

	template<typename U>
	static no_type test(...);

	enum { value = sizeof(test<T>(0)) == sizeof(yes_type) };
#endif
};

// 窃取分派：有 tag 移动构造 -> 移动构造（源被搬空）；否则退化为拷贝构造。
template<bool _HasTagCtor>
struct steal_dispatch
{
	template<typename T>
	static void apply(T* __dst, T& __src)
	{ ::new (static_cast<void*>(__dst)) T(__src); }
};

template<>
struct steal_dispatch<true>
{
	template<typename T>
	static void apply(T* __dst, T& __src)
	{ ::new (static_cast<void*>(__dst)) T(tag<T>(__src)); }
};

// 搬回堆（release 用）：同上分派，返回新的堆对象由调用方负责 delete。
//
// R06：GCC >= 14 的 -Wmismatched-new-delete 对「类级 operator delete 但无类级
// operator new」的类型在 `new T` 表达式处报「释放函数与分配函数不匹配」。这是
// **用户类型**的 new/delete 配对缺陷（诊断归属用户的定义点，测试侧 R05 修复），
// 本库头只是模板实例化点；按「库头不产生告警」的边界，在这里做最小窗口抑制
// （仅 GCC >= 14，且只覆盖这两个 apply 定义；语义与分配/释放配对完全不变）。
//
// R2 追加：over-aligned T（alignof > max_align_t）的 `new T` 在 GCC 触发
// -Waligned-new=、MSVC 触发 C4316（C++17 前全局 new 不保证对齐，契约 move:33
// 登记为环境级限制）；release() 的用户实例化点在本库头，故同一窗口追加
// aligned-new 告警抑制（Clang 能力宏：Clang 22.1.2/23.1.8 实测无该选项、窗口
// 空展开且严格档不告警；GCC 拒绝该 pragma，其用户侧边界见
// platform/compiler/attributes.hpp 的 1c 注释）。
#if CXX14_COMPILER_GNU_AT_LEAST_14000
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wmismatched-new-delete"
#endif
CXX14_DIAGNOSTIC_PUSH_ALIGNED_NEW()
CXX14_DIAGNOSTIC_IGNORE_ALIGNED_NEW()
template<bool _HasTagCtor>
struct heap_dispatch
{
	template<typename T>
	static T* apply(T& __src) { return new T(__src); }
};

template<>
struct heap_dispatch<true>
{
	template<typename T>
	static T* apply(T& __src) { return new T(tag<T>(__src)); }
};
CXX14_DIAGNOSTIC_POP_ALIGNED_NEW()
#if CXX14_COMPILER_GNU_AT_LEAST_14000
# pragma GCC diagnostic pop
#endif

} // namespace move_detail

// ---------------------------------------------------------------------------
// move_traits_base<T> / move_traits<T>：公开定制点
// ---------------------------------------------------------------------------
// 默认协议放在 move_traits_base<T>：
//   * steal_from / destroy / move_to_heap：按“T 有没有 tag 移动构造”分派
//     （窃取 or 拷贝）；
//   * nothrow_move：move_if_noexcept 的“不抛”申报位（兼容说明 §4.6 的公开
//     定制点）。默认按“T 有 tag 移动构造”自动判定 —— 本模块契约规定 tag 移动
//     构造/赋值不得抛出，故它等价于“按契约的 is_nothrow_move_constructible”。
// move_traits<T> 默认派生自 move_traits_base<T>，正常使用直接可用。
//
// 既没有 tag 移动构造、又不可拷贝的类型，可特化 move_traits<T> 接入自己的
// 转移协议（三个操作都给出）。只想覆盖 nothrow_move（典型：移动实际可能抛，
// 让 move_if_noexcept 回退拷贝）时派生基模板即可：
//   template<> struct cxx14::move_traits<MyResource>
//       : cxx14::move_traits_base<MyResource> {
//       enum { nothrow_move = 0 };
//   };
template<typename T>
struct move_traits_base
{
	enum { nothrow_move = move_detail::has_tag_ctor<T>::value ? 1 : 0 };

	static void steal_from(T* __dst, T& __src)
	{
		move_detail::steal_dispatch<
			move_detail::has_tag_ctor<T>::value>::apply(__dst, __src);
	}

	static void destroy(T* __p) { __p->~T(); }

	static T* move_to_heap(T& __src)
	{
		return move_detail::heap_dispatch<
			move_detail::has_tag_ctor<T>::value>::apply(__src);
	}
};

// 公开定制点：默认全部走 move_traits_base；用户特化后由消费方按特化分派
// （rvalue<T> 载体、exchange 的旧值取出、move_if_noexcept 的 nothrow_move；
//  注意 swap 的三交换仍按“是否有 tag 移动入口”分派，不读 move_traits）。
template<typename T>
struct move_traits : move_traits_base<T>
{
};

// ---------------------------------------------------------------------------
// tag<T>：调用点标记，不拥有对象
// constexpr（1.1.6）：tag 的构造/取址/取值不标 constexpr —— 载体需 mutable
// `_M_ptr` 以支持 const rvalue 复位，而常量表达式禁止读/写 mutable 成员；取真实
// 地址走 reinterpret_cast 版 addressof（C++14 非 constexpr）。登记 B。
// ---------------------------------------------------------------------------
template<typename T>
class tag
{
private:
	// T 归一化：T 为引用时按被引用类型存储（见 move_detail::tag_value）；
	// 对非引用 T 与旧实现逐字节一致（_M_ptr 仍是指向 T 的指针）。
	typedef typename move_detail::tag_value<T>::type _M_value_type;
	typedef typename move_detail::tag_value<T>::reference _M_reference;

public:
	// 由 move() 显式调用；explicit 保证不会有人靠隐式转换“顺手移动”。
// 取真实地址：裸 &v 会被用户重载的 operator& 劫持（对象类型走 addressof）；
	// 函数类型没有对象地址且不可能重载 operator&，由 tag_address_of 走 &v
	// （1.1.2 ref 边界：函数引用/函数类型标签）；只取址，标 CXX14_DETAIL_NOEXCEPT（X-1：tag 载体链无抛）。
	explicit tag(_M_value_type& v) CXX14_DETAIL_NOEXCEPT
		: _M_ptr(move_detail::tag_address_of<_M_value_type>::get(v)) { }

	// 1.1.4（explicit/隐式转换版）：C++14 的 `T&&` 在调用点执行标准的
	// 「派生→基类 / cv 限定」隐式转换（`Base b(std::move(derived))`、
	// `Base&& r = std::move(derived)`、`const Base&& r = std::move(x)`）。
	// tag<T> 是 T&& 的 C++98 载体，补同形转换构造：仅当被标记对象的归一指针
	// 可隐式转为目标指针（Derived*→Base*、T*→const T* 等）时可用；反向（去 cv、
	// 向下、不相关类型、私有/二义基类）由 is_convertible 判假，保持编译期拒绝。
	// 非 explicit：与 std 派生→基类/cv 转换的隐式方向一致；普通左值仍不能隐式
	// 变 tag（值构造 explicit 不变，契约 #28），故不会放宽「移动必须显式」。
	// 注：`const Base& r = cxx14::move(derived)` 仍需 tag→Base 的第二重转换
	// （C++98 copy-init 只允许一次用户定义转换），不在本入口能力内，见 B 边界；取址无抛，标 CXX14_DETAIL_NOEXCEPT（X-1）。
	template<typename _Up>
	tag(const tag<_Up>& __o,
	    typename move_detail::enable_if<
	      ::cxx14::is_convertible<
	        typename move_detail::tag_value<_Up>::type*,
	        _M_value_type*>::value,
	      move_detail::__tag_ctor_pass>::type
	      = move_detail::__tag_ctor_pass()) CXX14_DETAIL_NOEXCEPT
		: _M_ptr(move_detail::tag_address_of<_M_value_type>::get(__o.get())) { }

	// 注意返回引用（不是 const 引用）：即使拿到的是 const tag<T>&，
	// 被标记的对象也必须允许被搬空。T 为引用类型时返回同一引用。
	_M_reference get() const { return *_M_ptr; }

protected:
	// 供载体（rvalue<T>）指向自己的内部存储；tag_storage_tag 首参把本构造
	// 从 tag(T&) 的单参重载集分离（函数引用实参下否则二义，1.1.2 P0）；仅存指针，标 CXX14_DETAIL_NOEXCEPT。
	explicit tag(move_detail::tag_storage_tag, _M_value_type* p) CXX14_DETAIL_NOEXCEPT : _M_ptr(p) { }

	// mutable：载体的“复制即转移”需要在 const 形参上把源载体置空；
	// 对普通 tag 而言本字段只读不写。
	mutable _M_value_type* _M_ptr;
};

// void 惰性特化。bind() 的 tag<_Func> 重载族在显式 bind<void>(...) 时会被推导出
// _Func=void，从而实例化形参类型 tag<void>；主模板会为 void 形成 void& 硬错误
// （move_detail::tag_value<void>，非立即上下文、无法在 functional 侧 SFINAE 淘汰）。
// void 没有可标记对象，本特化只提供“类型良构但不可构造”的占位：该候选在重载决议中
// 因“无法把可调用体转成 tag<void>”被正常淘汰，而不是硬编译错误；私有构造/拷贝/赋值
// 均只声明不定义（1.1.10 类型属性补齐：使 is_copy_constructible/is_copy_assignable 等
// 类型 trait 与“不可构造占位”一致），不标 CXX14_DETAIL_NOEXCEPT。
template<>
class tag<void>
{
private:
	tag();
	tag(const tag<void>&);
	tag& operator=(const tag<void>&);
};

// ---------------------------------------------------------------------------
// rvalue<T>：持有式载体（工厂返回值形态），T 就地存放在载体内部
// ---------------------------------------------------------------------------
template<typename T>
class rvalue : public tag<T>
{
public:
	// 接管一个已经 new 好的对象（兼容旧调用点）：把内容窃取进内部存储，
	// 然后释放堆壳。注意：这只在调用方已经持有堆对象时使用；make_unique 等
	// 工厂已改为“先构造局部对象再窃取”，不再产生堆壳。
	explicit rvalue(T* __p) : tag<T>(move_detail::tag_storage_tag(), 0), _M_live(false)
	{
		if (__p == 0)
		{
			// 空对象：允许工厂用 rvalue<T>(0) 表示“没有可交付对象”。消费端必须
			// 先 empty() 检查（与单次消费契约一致）。
			return;
		}
#if CXX14_COMPILER_HAS_EXCEPTIONS
		try
		{
#endif
			move_traits<T>::steal_from(_M_storage(), *__p);
#if CXX14_COMPILER_HAS_EXCEPTIONS
		}
		catch (...)
		{
			// 窃取失败：目标未构造（placement-new 自动回收），唯一需要回收的
			// 是调用方交进来的堆壳；回收后重抛，让失败在调用点可见。
			delete __p;
			throw;
		}
#endif
		tag<T>::_M_ptr = _M_storage();
		_M_live = true;
		delete __p;
	}

	// 构造即窃取：从可移动/可拷贝的左值取得内容；源对象进入未指定态。
	explicit rvalue(T& __v) : tag<T>(move_detail::tag_storage_tag(), 0), _M_live(false)
	{
		move_traits<T>::steal_from(_M_storage(), __v);
		tag<T>::_M_ptr = _M_storage();
		_M_live = true;
	}

	// 从调用点标记窃取：非 explicit，因此
	//     cxx14::rvalue<T> d = cxx14::move(x);
	// 这种 copy-init“存包装”形态合法（与参考实现 libs 一致）。
	rvalue(const tag<T>& __o) : tag<T>(move_detail::tag_storage_tag(), 0), _M_live(false)
	{
		move_traits<T>::steal_from(_M_storage(), __o.get());
		tag<T>::_M_ptr = _M_storage();
		_M_live = true;
	}

	// 复制即转移：C++98 没有移动构造，载体复制 = 所有权转移，源载体被搬空。
// 异常安全：steal 成功后本载体已持有对象；此时源载体的 destroy 若违约抛异常，
// 异常绝不能从构造函数逸出——构造失败不会调用本载体析构，已窃取对象会永久泄漏。
// _M_reset 已在内部先置空源载体，故与 ~rvalue 同策略吞下，载体构造正常完成。
	rvalue(const rvalue& __o) : tag<T>(move_detail::tag_storage_tag(), 0), _M_live(false)
	{
		if (__o._M_live)
		{
			move_traits<T>::steal_from(_M_storage(), __o.get());
			tag<T>::_M_ptr = _M_storage();
			_M_live = true;
#if CXX14_COMPILER_HAS_EXCEPTIONS
			try
			{
#endif
				__o._M_reset();
#if CXX14_COMPILER_HAS_EXCEPTIONS
			}
			catch (...)
			{
				// destroy 违约：源载体已置空，不与本载体双重析构；吞下异常
				// 避免已窃取对象因构造失败而泄漏（与 ~rvalue 同策略）。
			}
#endif
		}
	}

	// 赋值同样是转移：先销毁自己持有的对象，再搬空源载体。自赋值无操作。
	rvalue& operator=(const rvalue& __o)
	{
		if (this != &__o)
		{
			_M_reset();
			if (__o._M_live)
			{
				move_traits<T>::steal_from(_M_storage(), __o.get());
				tag<T>::_M_ptr = _M_storage();
				_M_live = true;
#if CXX14_COMPILER_HAS_EXCEPTIONS
				try
				{
#endif
					__o._M_reset();
#if CXX14_COMPILER_HAS_EXCEPTIONS
				}
				catch (...)
				{
// 同复制构造/~rvalue 策略：源载体已置空，destroy 违约
// 抛异常时吞下，赋值本身已成功完成。
				}
#endif
			}
		}
		return *this;
	}

	// 未被消费时析构回收内部存储里的对象。
	// 析构不传播异常：destroy（即 T 的析构）若抛，被捕获吞下 —— C++98 15.5.1
	// 规定析构期间抛出会直接 terminate；契约成员不应抛出，这里只是最后兜底
	// （与参考实现的 ~rvalue 同策略）。
	~rvalue()
	{
#if CXX14_COMPILER_HAS_EXCEPTIONS
		try
		{
#endif
			_M_reset();
#if CXX14_COMPILER_HAS_EXCEPTIONS
		}
		catch (...)
		{
			// 尽力吞下，避免栈展开期间 terminate。
		}
#endif
	}

	// 交出所有权：把内容搬回堆并返回指针，调用方负责 delete。
	// 空载体（已转移/已 release/构造自空指针）返回 0，不访问内部存储。
	T* release()
	{
		if (!_M_live)
		{
			return 0;
		}
		T* __p = move_traits<T>::move_to_heap(*tag<T>::_M_ptr);
#if CXX14_COMPILER_HAS_EXCEPTIONS
		try
		{
#endif
			_M_reset();
#if CXX14_COMPILER_HAS_EXCEPTIONS
		}
		catch (...)
		{
			// destroy 违约抛异常时载体已在 _M_reset 里置空（避免二次析构），
			// 这里回收刚搬回堆的副本，避免 release 本身泄漏。
			delete __p;
			throw;
		}
#endif
		return __p;
	}

	// 载体是否仍持有对象（未消费/未 release/非空指针构造时为 true）。
	bool empty() const { return !_M_live; }

private:
	// 内部存储地址（未构造状态也可取地址）。
	T* _M_storage()
	{ return _M_buf._M_ptr(); }

	// 销毁存储中的对象并置为空态。
	// const：载体复制/赋值是“从 const 源搬空”，与 tag<T>::get() 的
	// const 可写语义一致（_M_live 因此是 mutable）。
	void _M_reset() const
	{
		if (_M_live)
		{
			// 先置空再 destroy：destroy 违约抛异常时（~rvalue 会吞掉），载体状态
			// 已一致，后续析构/释放不会对同一对象二次 destroy；资源由契约方负责。
			T* __p = tag<T>::_M_ptr;
			tag<T>::_M_ptr = 0;
			_M_live = false;
			move_traits<T>::destroy(__p);
		}
	}

	move_detail::aligned_buffer<T> _M_buf;
	mutable bool _M_live;
};

// ---------------------------------------------------------------------------
// 判定 trait
// ---------------------------------------------------------------------------
// is_tag<T>::value    ：T 是否 tag 形态（tag<U> 或 载体 rvalue<U>）。
// is_rvalue<T>::value ：T 是否载体 rvalue<U>。
// 顶层 cv 会被忽略；引用类型不在此列（T& / const T& 均为 false）。
template<typename T>
struct is_tag : move_detail::is_tag_impl<typename move_detail::remove_cv<T>::type> { };

template<typename T>
struct is_rvalue : move_detail::is_rvalue_impl<typename move_detail::remove_cv<T>::type> { };

// ---------------------------------------------------------------------------
// 载体工厂
// ---------------------------------------------------------------------------
// 接管一个堆对象（T 不需要可拷贝）。
template<typename T>
inline rvalue<T> make_rvalue(T* p)
{
	return rvalue<T>(p);
}

// 把可拷贝的左值复制进载体（构造一个副本；不可拷贝的 T 不要调用）。
template<typename T>
inline rvalue<T> make_rvalue_copy(T& v)
{
	return rvalue<T>(new T(v));
}

// ---------------------------------------------------------------------------
// move：调用点语法糖（对齐 C++14 std::move，六入口 ①②③④⑤ + 降级入口 ⑥⑦）
// ---------------------------------------------------------------------------
// 入口表（①②③④⑤ 沿用参考项目 libs《移动语义》6.17 的六入口编号；
// ⑥⑦ 是对齐 C++14 std::move 的 const/volatile 实参能力的降级入口）：
//   ① 平凡类型（算术/指针）         -> T 副本（move 即拷贝，源不变）
//   ② 非平凡资源左值                -> tag<T>
//   ③ tag<T>                        -> tag<T>（幂等）
//   ④ rvalue<T>                     -> tag<T>（转基类标记，转移推迟到消费）
//   ⑤ 数组 T(&)[N]（含四 cv 形态）  -> 原样返回数组引用（no-op）
//   ⑥ const 左值                    -> const T&（降级；消费端走拷贝）
//   ⑦ volatile 左值                 -> volatile T&（no-op；不可被正常消费）
//   裸临时量/字面量                 -> 无可用重载（C++98 不能表达右值引用）
//
// ① 平凡类型：返回副本（源不变）。与 ② 用 enable_if 互斥；
// const/volatile 平凡对象走 ⑥/⑦ 的引用降级入口（不再“调用即编译错误”）。
// constexpr（1.1.6）：只返回副本，C++14 可常量求值。
template<typename T>
CXX14_DETAIL_CONSTEXPR inline typename move_detail::enable_if<
	move_detail::is_trivial_for_move<T>::value
	&& !move_detail::is_const<T>::value
	&& !move_detail::is_volatile<T>::value,
	T>::type
move(T& x) CXX14_DETAIL_NOEXCEPT
{
	return x;
}

// ② 非平凡资源左值 -> tag<T>。
// 用 enable_if 排除以下情况（各有对应入口或编译错误）：
//   * 平凡类型（走 ①，返回副本）；数组（走 ⑤，数组重载更特殊）；
//   * const 左值    —— 走 ⑥（返回 const T&，消费端拷贝）；
//   * volatile 对象 —— 走 ⑦（返回 volatile T&，无法被正常消费）；
//   * tag / 载体    —— 交给 ③/④ 幂等重载，避免 move(tag) 被推导成 tag<tag<T> >。
// 字面量/临时量（右值）连 T& 都绑不上，自然不会匹配。
// constexpr（1.1.6 B）：返回 tag<T> 载体，不标 constexpr（见 tag 类注释）。
template<typename T>
inline typename move_detail::enable_if<
	!move_detail::is_trivial_for_move<T>::value
	&& !move_detail::is_array<T>::value
	&& !move_detail::is_function<T>::value
	&& !move_detail::is_const<T>::value
	&& !move_detail::is_volatile<T>::value
	&& !move_detail::is_tag_impl<T>::value,
	tag<T> >::type
move(T& x) CXX14_DETAIL_NOEXCEPT
{
	return tag<T>(x);
}

// ③ move(tag<T>)：幂等。GCC 源码里“在移动构造里再次 std::move 转调”的写法
// （例如 : __base(std::move(__r))）改造后就是 cxx14::move(__r)，此时 __r 已是
// const cxx14::tag<T>&，这里原样返回 tag<T>。
// constexpr（1.1.6 B）：返回 tag<T> 载体，不标 constexpr。
template<typename T>
inline tag<T> move(const tag<T>& t) CXX14_DETAIL_NOEXCEPT
{
	return t;
}

// ④ move(rvalue<T>)：载体 -> 基类标记。只记录引用、零副作用，转移仍发生在
// 消费点；因此“载体临时量经 move() 再消费”与“直接消费载体”等价。
// constexpr（1.1.6 B）：返回 tag<T> 载体，不标 constexpr。
template<typename T>
inline tag<T> move(const rvalue<T>& r) CXX14_DETAIL_NOEXCEPT
{
	return tag<T>(r.get());
}

// ⑤ 数组：原样返回数组引用（no-op），四种 cv 形态都接住。
// 数组不是“可窃取的资源对象”（没有搬走整个数组的语义），C++11 的 std::move
// 对数组也只是返回右值引用；这里等价地返回引用本身。
// constexpr（1.1.6）：四种 cv 形态只返回引用，C++14 可常量求值。
template<typename T, ::std::size_t N>
CXX14_DETAIL_CONSTEXPR inline T (&move(T (&x)[N]) CXX14_DETAIL_NOEXCEPT)[N] { return x; }

template<typename T, ::std::size_t N>
CXX14_DETAIL_CONSTEXPR inline const T (&move(const T (&x)[N]) CXX14_DETAIL_NOEXCEPT)[N] { return x; }

template<typename T, ::std::size_t N>
CXX14_DETAIL_CONSTEXPR inline volatile T (&move(volatile T (&x)[N]) CXX14_DETAIL_NOEXCEPT)[N] { return x; }

template<typename T, ::std::size_t N>
CXX14_DETAIL_CONSTEXPR inline const volatile T (&move(const volatile T (&x)[N]) CXX14_DETAIL_NOEXCEPT)[N] { return x; }

// ⑥ const 左值降级：C++14 std::move(const T&) 返回 const T&&（可绑定到
// const 引用，也可被拷贝构造消费）；C++98 没有右值引用，这里等价地返回
// const T&：move 本身不窃取、不复制，真正消费时走拷贝构造。对 move-only
// 类型，消费点会因“私有拷贝构造 / 无 tag 形参匹配”而编译失败——与 C++11
// 消费 const 右值的失败面一致。
// 排除数组（走 ⑤ 的 const 数组重载）与已包装形态（走 ③/④ 幂等重载）。
// constexpr（1.1.6）：只返回 const T&，C++14 可常量求值。
template<typename T>
CXX14_DETAIL_CONSTEXPR inline typename move_detail::enable_if<
	!move_detail::is_array<T>::value
	&& !move_detail::is_tag_form<T>::value
	&& move_detail::is_const<T>::value,
	const T&>::type
move(T& x) CXX14_DETAIL_NOEXCEPT
{
	return x;
}

// ⑦ volatile 左值降级：C++14 std::move(volatile T&) 返回 volatile T&&；
// 本库返回 volatile T&（no-op）。volatile 对象的内容不允许被搬走，也无法
// 绑定到普通的 const T& 拷贝入口，因此该结果不能被正常消费——与 C++11
// 消费 volatile 右值的失败面一致（负向用例 neg_move_volatile_store 固化）。
// constexpr（1.1.6）：只返回 volatile T&（常量表达式里可绑定到 volatile 引用变量），
// 不读取 volatile 对象；C++14 可常量求值。
template<typename T>
CXX14_DETAIL_CONSTEXPR inline typename move_detail::enable_if<
	!move_detail::is_array<T>::value
	&& !move_detail::is_tag_form<T>::value
	&& move_detail::is_volatile<T>::value
	&& !move_detail::is_const<T>::value,
	volatile T&>::type
move(T& x) CXX14_DETAIL_NOEXCEPT
{
	return x;
}

// ⑧ 函数左值：函数不能被“移动”，按引用原样返回（no-op）。C++14 std::move(f)
// 返回 Fn&&，但函数没有可搬走的对象状态；本库等价地返回 Fn&，使
// “把函数左值送进受限转发/取地址”这类写法保持可用。
// （move(f) 若掉进 ② 的 tag<Fn> 分支，tag<Fn> 的构造同时匹配 tag(T&) 与 tag(T*)，
//  在函数实参上二义 → 编译错误，故单列 ⑧。）
// constexpr（1.1.6）：只返回函数引用，C++14 可常量求值。
template<typename T>
CXX14_DETAIL_CONSTEXPR inline typename move_detail::enable_if<
	move_detail::is_function<T>::value, T&>::type
move(T& x) CXX14_DETAIL_NOEXCEPT
{
	return x;
}

// ---------------------------------------------------------------------------
// move_if_noexcept：C++14 std::move_if_noexcept 的能力近似
// ---------------------------------------------------------------------------
// C++14 语义：移动构造 noexcept 且可移动 -> T&&；否则（可拷贝时）-> const T&，
// 以便容器扩容在“移动可能抛”时回退拷贝、保住强异常安全。
// C++98 没有 noexcept 运算符，也没有可靠的可移动性/可拷贝性内建判定，故本库用
// **公开定制点 move_traits<T>::nothrow_move** 近似（兼容说明 §4.6）：
//   * nothrow_move 为真 -> 返回 tag<T>（“移动”分支）；
//   * nothrow_move 为假 -> 返回 const T&（“拷贝回退”分支；不可拷贝类型的消费
//     在消费端报错，与 C++14 对不可拷贝类型返回右值后的失败面一致）。
// 默认值由 move_traits_base<T> 给出：按“存在 tag 移动入口（has_tag_ctor）”自动
// 判定 —— 本模块契约规定 tag 移动构造/赋值不得抛出，因此它等价于“按契约的
// is_nothrow_move_constructible”。移动实际可能抛、或想强制回退拷贝的类型，特化
// move_traits 并令 nothrow_move = 0（可派生 move_traits_base<T>，见该节注释）。
// 与 C++14 的差异（B 边界；本函数自身无条件 `CXX14_DETAIL_NOEXCEPT`，与 C++14 一致）：
//   * 无 noexcept 运算符，只能人工申报；默认值对“违反不抛契约”的 tag 移动构造
//     会给出乐观结论（契约之外的行为不在保证范围）；
//   * 不探测“是否可拷贝”：C++98 无法可靠探测私有拷贝构造（Clang 上是硬错误，
//     参考工程《移动语义》5.8 已记录），故只用 nothrow_move 一条判据；
//   * nothrow_move = 1 的前提是 T 有 tag 移动构造；若对无 tag 入口的类型申报 1，
//     返回的 tag 只能被 rvalue<T> 载体 / 自定义消费者消费，T 自身构造不了。
//
// constexpr（1.1.6）：按返回类型拆成两个 enable_if 互斥重载。
//   * 拷贝回退分支（nothrow_move == 0）返回 const T&，只返回引用、C++14 可常量
//     求值（对齐 C++14 std::move_if_noexcept 的 const T& 分支）；
//   * 移动分支（nothrow_move != 0）返回 tag<T> 载体，不标 constexpr（B：载体非
//     字面类型/常量表达式限制；统一函数模板若标 constexpr 会在返回 tag<T> 的
//     实例化处因返回类型非字面类型而硬错）。
template<typename T>
inline typename move_detail::enable_if<
	move_traits<T>::nothrow_move != 0, tag<T> >::type
move_if_noexcept(T& x) CXX14_DETAIL_NOEXCEPT
{
	return tag<T>(x);
}

template<typename T>
CXX14_DETAIL_CONSTEXPR inline typename move_detail::enable_if<
	move_traits<T>::nothrow_move == 0, const T&>::type
move_if_noexcept(T& x) CXX14_DETAIL_NOEXCEPT
{
	return x;
}

// ---------------------------------------------------------------------------
// fwd / forward：受限“保类别转发”
// ---------------------------------------------------------------------------
// C++14 的 std::forward<T> 依赖引用折叠与显式模板实参，C++98 无法表达完美
// 转发。本模块提供与参考工程 libs 同构的“单跳转发”，只保持三类类别语义：
//   1) tag<T>    -> tag<T>（保持“可移动标记”类别；幂等，不复制对象）；
//   2) rvalue<T> -> tag<T>（载体 -> 基类标记，转移仍延到消费点）；
//   3) 其它左值  -> const P&（不标记、不窃取，等价于“按 const 引用转发”）。
// 能力边界：
//   * 只能用于“工厂/参数 -> 单次构造”的单跳转发，不能转发到任意函数；
//   * 不能保持实参的 cv/引用组合，也没有引用折叠；
//   * `forward<T>(...)` 的显式模板实参形态只提供 tag/rvalue 两个受限入口
//     （C++14 中 forward<T> 的 T 可以是任意类型/引用组合，这里做不到）。
// 异常规范：三个重载体内只做取址/返回引用/委托 fwd，均声明 CXX14_DETAIL_NOEXCEPT（对齐
// C++14 std::forward 的无条件 noexcept；能力边界仍见上）。
// constexpr（1.1.6）：仅裸左值重载（返回 const P&）标 constexpr；tag/rvalue 重载返回
// tag<T> 载体，登记 B（同 tag 类注释）。
template<typename T>
inline tag<T> fwd(const tag<T>& t) CXX14_DETAIL_NOEXCEPT
{
	return tag<T>(t.get());
}

template<typename T>
inline tag<T> fwd(const rvalue<T>& r) CXX14_DETAIL_NOEXCEPT
{
	return tag<T>(r.get());
}

template<typename P>
CXX14_DETAIL_CONSTEXPR inline const P& fwd(const P& p) CXX14_DETAIL_NOEXCEPT
{
	return p;
}

template<typename T>
inline tag<T> forward(const tag<T>& t) CXX14_DETAIL_NOEXCEPT
{
	return fwd(t);
}

template<typename T>
inline tag<T> forward(const rvalue<T>& r) CXX14_DETAIL_NOEXCEPT
{
	return fwd(r);
}

template<typename P>
CXX14_DETAIL_CONSTEXPR inline const P& forward(const P& p) CXX14_DETAIL_NOEXCEPT
{
	return p;
}

// ---------------------------------------------------------------------------
// swap：C++14 move 感知的泛型 swap（类类型 + 数组）
// ---------------------------------------------------------------------------
// 分派规则（C++98 版）：
//   * 有 tag 移动入口（has_tag_ctor）-> 三次 tag 移动（无拷贝、无额外分配）；
//   * 否则                          -> 三次拷贝交换（a/b 可拷贝时）；
//   * 两者都没有                    -> 在“拷贝三交换”的实例化处编译失败
//     （负向用例 neg_move_nonmovable_swap 固化；不做可拷贝性探测，因为 C++98
//      对私有拷贝构造的探测在 Clang 上是硬错误）。
// 泛型重载只对类类型启用：智能指针内部存在 `using std::swap; swap(指针,指针)`
// 调用点，若本重载也参与指针/标量重载集会与 std::swap 二义；标量/指针请直接
// 用 std::swap。
namespace move_detail
{

// 三档分派：
//   1) 有 tag 移动构造 + tag 移动赋值 -> 三次 tag 移动（零拷贝）；
//   2) 只有 tag 移动构造、无 tag 赋值 -> 混合：标签构造临时量 + 拷贝赋值
//      （`T tmp(move(a)); a = b; b = T(move(tmp));`）——覆盖「explicit tag
//      构造 + 仅拷贝赋值」的合法类型（std::swap 对等价真实移动构造类型可用）；
//   3) 无 tag 构造 -> 三次拷贝（C++98 拷贝三交换）。
// 三者都不可赋值时在实例化处硬错（与 std::swap 要求 MoveAssignable 一致）。
template<bool _HasTagCtor, bool _HasTagAssign>
struct swap_dispatch;

template<>
struct swap_dispatch<true, true>
{
	template<typename T>
	static void apply(T& a, T& b)
	{
		T tmp(cxx14::move(a));
		a = cxx14::move(b);
		b = cxx14::move(tmp);
	}
};

template<>
struct swap_dispatch<true, false>
{
	template<typename T>
	static void apply(T& a, T& b)
	{
		// 无 tag 赋值：临时量用标签构造（搬空 a），两次赋值走拷贝赋值。
		T tmp(cxx14::move(a));
		a = b;
		b = T(cxx14::move(tmp));
	}
};

template<bool _HasTagAssign>
struct swap_dispatch<false, _HasTagAssign>
{
	template<typename T>
	static void apply(T& a, T& b)
	{
		T tmp(a);
		a = b;
		b = tmp;
	}
};

// 单个元素的 swap：自交换直接跳过（自移动保护在契约层还有一层）。
// 地址比较必须绕过用户重载的 operator&（否则不同对象可能被误判为自交换，
// 静默不交换）。
template<typename T>
inline void swap_one(T& a, T& b)
{
	if (::cxx14::addressof(a) != ::cxx14::addressof(b))
	{
		swap_dispatch<has_tag_ctor<T>::value,
		              has_tag_assign<T>::value>::apply(a, b);
	}
}

// ---------------------------------------------------------------------------
// 元素交换分派：pair / tuple 成员 swap 的公共唯一实现
//
// 复合类型（pair、tuple）的元素 swap 按 C++14 [pairs]/[tuple.swap] 的**逐元素
// 无限定 swap**（两阶段查找）语义分派：
//   1) 元素 ADL 定制 swap（或更特化的宿主 std swap）-> 经调用方的 ADL 兜底策略
//      无限定调用（`using std::swap; swap(a,b)`），定制 swap 必须被调用
//      （HUNT-R1-C8-01/02/03）；无限定调用仅在“探测到定制 swap”时使用；无定制
//      入口的元素走限定 std::swap（HUNT-EX-N1：否则 cxx14 泛型 swap 与 std::swap
//      同签名二义）。
//   2) 元素有成员 swap（本库 pair/tuple 自身、unique_ptr 等）-> a.swap(b)，
//      嵌套复合类型由此递归到最终标量；
//   3) 元素有 tag 移动构造且无成员 swap -> move_detail::swap_one（tag 三交换，
//      move-only / 拷贝抛异常元素可用）；
//   4) 其余 -> 调用方提供的兜底策略（pair 用 ADL swap，tuple 用 ADL swap）。
//
// 步骤 1 用 has_adl_swap 判定“ADL 定制 swap 确实优于泛型 swap”，从而既不静默
// 绕过用户定制 swap，也不把本库的 tag/成员 swap 能力让给不可用的 std::swap
// （tag 可移动且无赋值入口的类型 std::swap 不可用）。
//
// pair.hpp 与 tuple.hpp 的原实现是同一分派框架的两份拷贝；本类是唯一实现：两个模块
// 只传各自兜底策略（均为两阶段 ADL swap，语义与标准逐元素无限定 swap 一致）。
// ---------------------------------------------------------------------------
template<typename T>
struct has_member_swap
{
	template<typename _U>
	static char _S_test(char (*)[sizeof(((_U *)0)->swap(*(_U *)0), 0)]);
	template<typename _U>
	static char (&_S_test(...))[2];
	enum { value = sizeof(_S_test<T>(0)) == 1 };
};

// “T 是否有 ADL 定制 swap（比泛型 `T&,T&` 更优）”。
// C++98 无法直接探测“无限定 swap 解析到的是不是 std::swap”，改用**双歧义探针**：
//   * 探测命名空间内 using 引入两个同签名、只声明不定义的
//     `template<class T> void swap(T&, T&)` 作为泛型候选；
//   * 若 T 的关联命名空间提供非模板（或更特化的模板）swap，则 `swap(a,b)` 有唯一
//     最优解 -> 表达式合法 -> value=1；
//   * 若只有两个泛型探针（以及签名同级的 std::swap，ADL 去重后仍二义）-> 重载决议
//     二义 -> 在直接上下文（形参类型 sizeof）内 SFINAE 失败 -> value=0。
// 宿主 std 的泛型 std::swap 与更特化 std swap（basic_string/vector 等）按标准
// 重载决议区分：前者判 0（继续走本库成员/tag 分派），后者判 1（ADL 调用等价）。
// 只对类/联合类型实例化（标量/指针/枚举走兜底）。
// MSVC 的形参 SFINAE 不可靠（同 has_tag_ctor），该档改用 trailing return type +
// decltype 的等价探针（仅 MSVC 分支，GCC/Clang 走参数档）。
namespace adl_swap_probe
{
namespace a
{
template<typename T> void swap(T&, T&);
}
namespace b
{
template<typename T> void swap(T&, T&);
}
namespace detail
{
using a::swap;
using b::swap;

template<typename T>
struct test_impl
{
#if !CXX14_COMPILER_HAS_DEPENDENT_SFINAE_IN_PARAMETER
	template<typename U>
	static auto test(int) -> decltype(swap(*(U *)0, *(U *)0), yes_type());

	template<typename U>
	static no_type test(...);
#else
	template<typename U>
	static yes_type test(char (*)[sizeof(swap(*(U *)0, *(U *)0), 0)]);

	template<typename U>
	static no_type test(...);
#endif
	enum { value = sizeof(test<T>(0)) == sizeof(yes_type) };
};
} // namespace detail
} // namespace adl_swap_probe

template<typename T, bool = is_class_or_union<T>::value>
struct has_adl_swap_impl
{
	enum { value = 0 };
};

template<typename T>
struct has_adl_swap_impl<T, true>
{
	enum { value = adl_swap_probe::detail::test_impl<T>::value };
};

template<typename T>
struct has_adl_swap
{
	enum { value = has_adl_swap_impl<T>::value };
};

template<typename T, typename Fallback,
	 bool AdlSwap = has_adl_swap<T>::value,
	 bool Move = has_tag_ctor<T>::value,
	 bool MemberSwap = has_member_swap<T>::value,
	 bool TagAssign = has_tag_assign<T>::value>
struct element_swap_dispatch
{
	/* 无任何定制入口的类元素（无 ADL 定制 swap、无成员 swap、无 tag 移动）：
	   这里**不能**再做无限定 ADL swap —— 元素若位于 cxx14 命名空间（如
	   cxx14 容器迭代器），ADL 会同时找到 `cxx14::swap` 泛型与 std::swap 泛型，
	   重载决议二义（HUNT-EX-N1，由 example/cpp-sort 移植时发现）。C++14
	   [pairs]/[tuple.swap] 对此形态解析到 std::swap 泛型；这里用限定
	   `::std::swap` 等价表达（C++98 下按拷贝三交换，C++14 消费方言下按移动）。 */
	static void apply(T& a, T& b) { ::std::swap(a, b); }
};

/* 1) 元素 ADL 定制 swap 优先：标准逐元素无限定 swap 语义（无限定调用经 ADL
   两阶段查找命中元素命名空间的定制 swap）。 */
template<typename T, typename Fallback,
	 bool Move, bool MemberSwap, bool TagAssign>
struct element_swap_dispatch<T, Fallback, true, Move, MemberSwap, TagAssign>
{
	static void apply(T& a, T& b) { Fallback::apply(a, b); }
};

/* 3) 有 tag 构造、无成员 swap：走 swap_dispatch 三档（tag 赋值可用时三次
   tag 移动；仅 tag 构造时混合路径）。 */
template<typename T, typename Fallback, bool TagAssign>
struct element_swap_dispatch<T, Fallback, false, true, false, TagAssign>
{
	static void apply(T& a, T& b)
	{
		swap_dispatch<true, TagAssign>::apply(a, b);
	}
};

// 2) 有成员 swap 的可移动类型（本库 pair/tuple / unique_ptr 等）：成员 swap 是
// std 逐元素语义的等价入口，优先于 tag 三交换（避免丢值）。ADL 定制 swap 已在
// 步骤 1 优先命中，故此档只处理“无 ADL 定制 swap”的情况。
template<typename T, typename Fallback, bool TagAssign>
struct element_swap_dispatch<T, Fallback, false, true, true, TagAssign>
{
	static void apply(T& a, T& b) { a.swap(b); }
};

template<typename T, typename Fallback, bool TagAssign>
struct element_swap_dispatch<T, Fallback, false, false, true, TagAssign>
{
	static void apply(T& a, T& b) { a.swap(b); }
};

// 数组元素分派：元素仍是数组时继续递归（多维数组），否则按单个元素交换。
// C++14 std::swap 的数组重载正是逐层递归到最内层元素。
template<typename T>
inline void swap_element(T& a, T& b)
{
	swap_one(a, b);
}

template<typename T, ::std::size_t N>
inline void swap_element(T (&a)[N], T (&b)[N])
{
	for (::std::size_t i = 0; i < N; ++i)
	{
		swap_element(a[i], b[i]);
	}
}

} // namespace move_detail

// 泛型 swap：类/联合类型且非 const/volatile（C++14 std::swap 对 const 对象
// 同样不参与重载 / 编译拒绝；这里用 enable_if 让它干净地“无匹配”）。
// 用 is_class_or_union 而非 __is_class：union 在标准里也是 class type，
// std::swap 对可拷贝 union 可用；同时仍排除标量/指针，
// 避免与 std::swap 在它们的实参上二义。
template<typename T>
inline typename move_detail::enable_if<
	move_detail::is_class_or_union<T>::value
	&& !move_detail::is_const<T>::value
	&& !move_detail::is_volatile<T>::value>::type
swap(T& a, T& b)
{
	move_detail::swap_one(a, b);
}

// 数组 swap：逐层递归到最内层元素（类元素走移动/拷贝三交换，标量元素走
// 拷贝交换）；const/volatile 元素数组不参与（负向用例固化）。
template<typename T, ::std::size_t N>
inline typename move_detail::enable_if<
	!move_detail::is_const<T>::value
	&& !move_detail::is_volatile<T>::value>::type
swap(T (&a)[N], T (&b)[N])
{
	for (::std::size_t i = 0; i < N; ++i)
	{
		move_detail::swap_element(a[i], b[i]);
	}
}

// ---------------------------------------------------------------------------
// exchange：C++14 std::exchange 的入口（1.1.10 起 C++11+ 档：非 tag 新值统一走
// 泛型入口 `exchange(T&, U&&)`；tag/rvalue 新值走载体入口 `exchange(T&, const tag<T>&)`；
// C++98 档保留 `exchange(T&, const T&)` 拷贝入口 + 载体入口）
// ---------------------------------------------------------------------------
// 1) exchange(T& obj, const T& new_value)：
//    旧值以移动（move_traits<T>::nothrow_move 为假时拷贝）取出并返回，再拷贝
//    赋值新值。旧值的取出直接复用 move_if_noexcept 的分派。
//    要求 T 可拷贝（C++98 按值返回要求可访问拷贝构造）；move-only 类型用入口 2。
//    constexpr（1.1.6）：不标 —— C++14 标准未要求 exchange 为 constexpr（C++17
//    才要求；GCC 6.4 / libc++ C++14 档均非 constexpr），且实现含赋值/地址比较与
//    tag 载体分支，本库 C++14 档不承诺常量求值；见报告 A/B 边界登记。
#if !CXX14_TT_CXX11
template<typename T>
inline T exchange(T& obj, const T& new_value)
{
	T old(cxx14::move_if_noexcept(obj));
	// 自交换保护：旧值取出后 obj 已是“有效但内容未指定”；若 new_value 就是
	// obj 自身，不再对它做自赋值（避免对移动后对象做未定义的自拷贝）。
	// 地址比较绕开用户重载的 operator&。
	if (::cxx14::addressof(obj) != ::cxx14::addressof(new_value))
	{
		obj = new_value;
	}
	return old;
}
#endif // !CXX14_TT_CXX11

// 2) exchange(T& obj, const tag<T>& new_value)：
//    旧值就地搬进 rvalue<T> 载体（零拷贝，支持 move-only），新值经移动赋值进
//    obj。语义与 std::exchange 等价，旧值的交付形式改为载体（C++98 无法按值
//    返回 move-only 类型：返回语句要求可访问拷贝构造）。
//    自交换（new_value 即 obj 自身）时只把旧值搬进载体、不再赋值。
//    constexpr（1.1.6）：不标（同入口 1；且载体/赋值链不可常量求值）。
// 新值赋值分派：
//   1) 有 tag 移动赋值 -> `obj = move(new_value)`（源被搬空）；
//   2) 无 tag 赋值、可拷贝赋值 -> `obj = new_value.get()`（拷贝赋值；
//      **B 边界**：源对象保持原值而非 moved-from，与 std::exchange 的
//      moved-from 源状态不同，但目标值语义一致）；
//   3) 都不可赋值 -> 保持 tag 赋值表达式（实例化处硬错，与 std::exchange
//      要求 MoveAssignable 的失败面一致）。
namespace move_detail
{

/* 惰性两档（先判 tag 赋值，再在 false 分支内判拷贝赋值）：避免为
   “私有拷贝赋值 + 公有 tag 赋值”的 move-only 类型实例化 copy 探针
   （GCC 4.4 的表达式探针会硬报私有访问错误；GCC 11+/Clang 走内建不受影响）。 */
template<bool _HasTagAssign>
struct exchange_tag_apply;

template<>
struct exchange_tag_apply<true>
{
	template<typename T>
	static void apply(T& obj, const tag<T>& new_value)
	{ obj = cxx14::move(new_value); }
};

template<bool _CopyAssignable>
struct exchange_tag_copy_apply;

template<>
struct exchange_tag_copy_apply<true>
{
	template<typename T>
	static void apply(T& obj, const tag<T>& new_value)
	{ obj = new_value.get(); }
};

template<>
struct exchange_tag_copy_apply<false>
{
	template<typename T>
	static void apply(T& obj, const tag<T>& new_value)
	{ obj = cxx14::move(new_value); }
};

/* 无 tag 赋值时的惰性分派：仅“有 tag 移动构造”的类型允许拷贝赋值回退
   （合法目标形态）；无 tag 构造的纯拷贝类型保持 tag 入口
   不可用（负向 neg_exchange_purecopy_tag_entry 固化），move-only 且无 tag
   赋值则与 std 要求 MoveAssignable 的失败面一致（硬错）。 */
template<bool _HasTagCtor>
struct exchange_tag_ctor_apply;

template<>
struct exchange_tag_ctor_apply<true>
{
	template<typename T>
	static void apply(T& obj, const tag<T>& new_value)
	{
		exchange_tag_copy_apply<has_copy_assign<T>::value>::apply(obj, new_value);
	}
};

template<>
struct exchange_tag_ctor_apply<false>
{
	template<typename T>
	static void apply(T& obj, const tag<T>& new_value)
	{ obj = cxx14::move(new_value); }
};

template<>
struct exchange_tag_apply<false>
{
	template<typename T>
	static void apply(T& obj, const tag<T>& new_value)
	{
		exchange_tag_ctor_apply<has_tag_ctor<T>::value>::apply(obj, new_value);
	}
};

#if CXX14_TT_CXX11
/* 1.1.10 P0：C++14 std::exchange 的第二个模板参数 U（默认 T）与 U&& 转发。
   GCC 6.4 `utility:252-256` / `bits/move.h:139-148`：
     template<typename _Tp, typename _Up = _Tp>
     _Tp exchange(_Tp& __obj, _Up&& __new_val);
   判据：
     * 新值实参经 remove_reference/remove_cv 后是 tag/rvalue 载体 -> 不属于
       泛型转发面，仍由 tag 入口处理（保持 tag 赋值/拷贝回退/自交换保护与
       负向 neg_exchange_purecopy_tag_entry 的拒绝面）；
     * 同型左值引用新值（T& / const T& / cv T&）-> 仍走入口 1 的拷贝/自交换
       语义（保持既有自交换保护、拷贝计数与 `&cxx14::exchange<T>` 的
       `T(*)(T&, const T&)` 函数指针形态不变）；
     * 其余新值（同型左值/右值、异型实参、显式 `<T, U>` 模板实参，含
       `<T, T&>` / `<T, const T&>`）-> 泛型入口：旧值
       `T(move_if_noexcept(obj))`，同型时做地址自交换保护（同型左值新值
       保持既有拷贝/自交换语义与拷贝计数），赋值
       `obj = static_cast<U&&>(new_value)`（GCC 6.4 同形 forward/赋值）。
   U 缺省时按标准默认实参 `U = T`（例如 `exchange(x, {})` 与
   `exchange<T, U>` 显式模板实参均可达）。 */
template<typename U>
struct exchange_is_tag_arg
	: is_tag_impl<typename ::cxx14::remove_cv<
		typename ::cxx14::remove_reference<U>::type>::type>
{
};

template<typename T, typename U>
struct exchange_same_decayed
{
	typedef typename ::cxx14::remove_cv<T>::type _TDecayed;
	typedef typename ::cxx14::remove_cv<
		typename ::cxx14::remove_reference<U>::type>::type _UDecayed;

	enum { value = ::cxx14::is_same<_TDecayed, _UDecayed>::value ? 1 : 0 };
};

template<typename T, typename U>
struct exchange_forward_enable
{
	enum { value = exchange_is_tag_arg<U>::value ? 0 : 1 };
};

/* 自交换保护（仅同型新值）：异型实参不可能与 obj 同地址，直接允许赋值。 */
template<typename T, typename U>
inline typename ::cxx14::enable_if<
	exchange_same_decayed<T, U>::value != 0, bool>::type
exchange_should_assign(T& obj, U&& new_value)
{
	return ::cxx14::addressof(obj) != ::cxx14::addressof(new_value);
}

template<typename T, typename U>
inline typename ::cxx14::enable_if<
	exchange_same_decayed<T, U>::value == 0, bool>::type
exchange_should_assign(T&, U&&)
{
	return true;
}
#endif // CXX14_TT_CXX11

} // namespace move_detail

template<typename T>
inline rvalue<T> exchange(T& obj, const tag<T>& new_value)
{
	rvalue<T> old(cxx14::move(obj));
	if (::cxx14::addressof(obj) != ::cxx14::addressof(new_value.get()))
	{
		move_detail::exchange_tag_apply<
			move_detail::has_tag_assign<T>::value>::apply(obj, new_value);
	}
	return old;
}

#if CXX14_TT_CXX11
// 3) 1.1.10 P0：C++14 标准形态 `template<typename T, typename U = T> T exchange(T&, U&&)`
//    —— 第二模板参数（默认 T）、异型新值与 U&& 转发赋值（GCC 6.4 utility:252-256）。
//    非 tag/rvalue 新值（同型左值/右值、异型、显式 `<T, U>`）走本入口；tag/rvalue
//    新值由上面的载体入口承担；返回旧值 T（move_if_noexcept 取出）。不标
//    constexpr/noexcept（GCC 6.4 / libc++ C++14 档均非 constexpr；noexcept 口径
//    沿用原入口 1/2）。`&cxx14::exchange<T>` 在目标类型
//    `T(*)(T&, const T&)` 下仍唯一解析到本入口（U 推为 `const T&`）。
template<typename T, typename U = T>
inline typename ::cxx14::enable_if<
	move_detail::exchange_forward_enable<T, U>::value != 0, T>::type
exchange(T& obj, U&& new_value)
{
	T old(cxx14::move_if_noexcept(obj));
	if (move_detail::exchange_should_assign<T, U>(
			obj, static_cast<U&&>(new_value)))
	{
		obj = static_cast<U&&>(new_value);
	}
	return old;
}
#endif // CXX14_TT_CXX11

} // namespace cxx14


CXX14_DIAGNOSTIC_POP_MSVC()
#endif // CXX14_MOVE_H
