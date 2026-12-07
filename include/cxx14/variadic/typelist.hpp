#ifndef _CXX14_VARIADIC_TYPELIST_HPP
#define _CXX14_VARIADIC_TYPELIST_HPP 1

/** @file cxx14/variadic/typelist.hpp
    @brief 类型表（typelist）：C++98 版的“类型序列”容器与算法。

    C++98 没有可变参数模板，一次调用的实参类型序列只能显式编码成类型表。
    本头只负责**类型层**：

    - @c cxx14::null_type        类型表终结符（空表）
    - @c cxx14::typelist<H, T>   尾递归类型表，T 默认 @c null_type
    - 查询：@c tuple_size / @c tuple_element / @c contains / @c index_of
             （均含 cv 限定类型表的转发；contains/index_of 命中即止，
              npos 是延迟定义的静态常量，只在真正使用时才付出 O(N)）
    - 变换：@c push_front / @c push_back / @c concat（公开名）；
            @c detail::reverse 是**内部名**（与公开 @c cxx14::reverse 算法函数同名，
            为免冲突按 task-45 决定放在 detail，见本头 reverse 定义处注释）

    “按类型表构造对象”（construct）在 <cxx14/variadic/variadic.hpp>；
    一般使用包含模块聚合头即可，不建议单独包含本细头。

    本头自足：只依赖 C++98 的 <cstddef>。

    B 类边界（对齐 docs/cxx14兼容说明.md §5.1）：类型表本身**没有元数上限**
    （递归算法只受编译器模板实例化深度限制）；“0~8 元”是 variadic::construct
    与变参公共 API 的上限（见 variadic.hpp §5.3/§5.4），不要把它误当成类型表
    的边界。C++14 的可变参数模板语法/参数包展开不模拟（C 类，不提供）。
*/

#include <cstddef>

namespace cxx14
{

/* ==================================================================== */
/* 1. 类型表基础                                                        */
/* ==================================================================== */

/** 类型表的终结符（空表）。
    所有“尾递归到空表”的算法都以 null_type 作为基例。 */
struct null_type
{
};

/** 尾递归类型表：head 是首元素，tail 是剩余表。
    tail 默认 null_type，故单元素表可直接写 typelist<int>。 */
template <typename H, typename T = null_type>
struct typelist
{
	typedef H head;
	typedef T tail;
};

namespace detail
{

/** 最小 is_same 语义：同型判真、异型判假。
    contains / index_of 只需要这一点，本模块刻意不依赖 type_traits 模块，
    故自带一份。types_traits 模块合并后可整体替换成 cxx14::is_same：调用方
    的唯一契约是 same<A, B>::value 是 true/false 的编译期常量。 */
template <typename A, typename B>
struct same
{
	static const bool value = false;
};

template <typename A>
struct same<A, A>
{
	static const bool value = true;
};

/* 最小 add_const / add_volatile / add_cv：只服务“cv 限定类型表的转发”。
   与 same 一样是 type_traits 模块合并前的临时件，合并后换成
   cxx14::add_const / add_volatile / add_cv（语义一致）。
   已知覆盖边界：函数类型元素不支持（C++98 无法给函数类型加 cv），
   类型表本来就不宜放函数类型，见文件末尾“已知局限”。 */
template <typename T>
struct add_const
{
	typedef const T type;
};

template <typename T>
struct add_const<T const>
{
	typedef T const type;
};

template <typename T>
struct add_const<T volatile>
{
	typedef T const volatile type;
};

template <typename T>
struct add_const<T const volatile>
{
	typedef T const volatile type;
};

template <typename T>
struct add_volatile
{
	typedef volatile T type;
};

template <typename T>
struct add_volatile<T volatile>
{
	typedef T volatile type;
};

template <typename T>
struct add_volatile<T const>
{
	typedef T const volatile type;
};

template <typename T>
struct add_volatile<T const volatile>
{
	typedef T const volatile type;
};

template <typename T>
struct add_cv
{
	typedef typename add_const<typename add_volatile<T>::type>::type type;
};

} // namespace detail

/* ==================================================================== */
/* 2. 查询算法                                                          */
/* ==================================================================== */

/** 类型表长度：空表为 0。 */
template <typename TL>
struct tuple_size;

template <>
struct tuple_size<null_type>
{
	static const ::std::size_t value = 0;
};

template <typename H, typename T>
struct tuple_size<typelist<H, T> >
{
	static const ::std::size_t value = 1 + tuple_size<T>::value;
};

/* cv 限定类型表：长度不变（对齐标准 tuple_size 的 cv 转发语义）。 */
template <typename TL>
struct tuple_size<const TL> : tuple_size<TL>
{
};

template <typename TL>
struct tuple_size<volatile TL> : tuple_size<TL>
{
};

template <typename TL>
struct tuple_size<const volatile TL> : tuple_size<TL>
{
};

/** 取第 I 个元素（I 从 0 计）。
    I 必须落在 [0, tuple_size<TL>) 内，否则没有匹配的特化，编译失败。 */
template < ::std::size_t I, typename TL>
struct tuple_element;

template <typename H, typename T>
struct tuple_element<0, typelist<H, T> >
{
	typedef H type;
};

template < ::std::size_t I, typename H, typename T>
struct tuple_element<I, typelist<H, T> >
{
	typedef typename tuple_element<I - 1, T>::type type;
};

/* cv 限定类型表：元素类型带相同的顶层 cv（对齐标准 tuple_element 语义）。 */
template < ::std::size_t I, typename TL>
struct tuple_element<I, const TL>
{
	typedef typename detail::add_const<
		typename tuple_element<I, TL>::type>::type type;
};

template < ::std::size_t I, typename TL>
struct tuple_element<I, volatile TL>
{
	typedef typename detail::add_volatile<
		typename tuple_element<I, TL>::type>::type type;
};

template < ::std::size_t I, typename TL>
struct tuple_element<I, const volatile TL>
{
	typedef typename detail::add_cv<
		typename tuple_element<I, TL>::type>::type type;
};

/** TL 是否包含类型 T（is_same 语义，不忽略 cv 限定）。
    分派走“头部匹配偏特化”：命中在编译期直接选更特化的特化，
    尾链不实例化（O(K)，K = 命中位置；未命中才 O(N)）。 */
template <typename TL, typename T>
struct contains;

template <typename T>
struct contains<null_type, T>
{
	static const bool value = false;
};

/* 一般节点：头不是 T，继续查尾。 */
template <typename H, typename Tail, typename T>
struct contains<typelist<H, Tail>, T>
{
	static const bool value = contains<Tail, T>::value;
};

/* 命中：头就是 T（比一般节点更特化，胜出且尾链不实例化）。 */
template <typename Tail, typename T>
struct contains<typelist<T, Tail>, T>
{
	static const bool value = true;
};

/* cv 限定类型表：转发后按元素恒等匹配（与 tuple_size/tuple_element 一致）。 */
template <typename TL, typename T>
struct contains<const TL, T> : contains<TL, T>
{
};

template <typename TL, typename T>
struct contains<volatile TL, T> : contains<TL, T>
{
};

template <typename TL, typename T>
struct contains<const volatile TL, T> : contains<TL, T>
{
};

/** TL 中 T 首次出现的下标（从 0 计）。
    未出现时 value == tuple_size<TL>::value（哨兵值，与 npos 同义，不是 -1）。
    分派走“头部匹配偏特化”：命中即止（O(K)），未命中才遍历到底（O(N)）。

    npos 的复杂度契约：npos 只是**声明**，定义在下方 out-of-class 处，
    只有真正读 npos（而不是读 value）时才实例化 tuple_size<TL>。这样
    “命中即止”不会被 npos 的“表长”语义拖回 O(N)——否则深表上 index_of
    首元素命中也会把 tuple_size 整表展开（Clang 会按此报模板深度超限）。 */
template <typename TL, typename T>
struct index_of;

template <typename T>
struct index_of<null_type, T>
{
	/* 相对终结符 0：上层每跳过一个元素 +1，故未命中时自然得到表长。 */
	static const ::std::size_t value = 0;
	/* 未找到的哨兵值（=表长）。声明不初始化：定义见下方 out-of-class
	   定义，只有真正使用 npos 时才实例化 tuple_size（见复杂度说明）。 */
	static const ::std::size_t npos;
};

template <typename T>
const ::std::size_t index_of<null_type, T>::npos = tuple_size<null_type>::value;

/* 一般节点：头不是 T，继续查尾。 */
template <typename H, typename Tail, typename T>
struct index_of<typelist<H, Tail>, T>
{
	static const ::std::size_t value = 1 + index_of<Tail, T>::value;
	static const ::std::size_t npos;
};

template <typename H, typename Tail, typename T>
const ::std::size_t
index_of<typelist<H, Tail>, T>::npos = tuple_size<typelist<H, Tail> >::value;

/* 命中：头就是 T（比一般节点更特化，胜出且尾链不实例化）。 */
template <typename Tail, typename T>
struct index_of<typelist<T, Tail>, T>
{
	static const ::std::size_t value = 0;
	static const ::std::size_t npos;
};

template <typename Tail, typename T>
const ::std::size_t
index_of<typelist<T, Tail>, T>::npos = tuple_size<typelist<T, Tail> >::value;

/* cv 限定类型表：转发后按元素恒等匹配（与 tuple_size/tuple_element 一致）。 */
template <typename TL, typename T>
struct index_of<const TL, T> : index_of<TL, T>
{
};

template <typename TL, typename T>
struct index_of<volatile TL, T> : index_of<TL, T>
{
};

template <typename TL, typename T>
struct index_of<const volatile TL, T> : index_of<TL, T>
{
};

/* ==================================================================== */
/* 3. 变换算法                                                          */
/* ==================================================================== */

/** 把类型 T 插到表首。 */
template <typename TL, typename T>
struct push_front;

template <typename T>
struct push_front<null_type, T>
{
	typedef typelist<T, null_type> type;
};

template <typename H, typename Tail, typename T>
struct push_front<typelist<H, Tail>, T>
{
	typedef typelist<T, typelist<H, Tail> > type;
};

/** 把类型 T 追加到表尾。 */
template <typename TL, typename T>
struct push_back;

template <typename T>
struct push_back<null_type, T>
{
	typedef typelist<T, null_type> type;
};

template <typename H, typename Tail, typename T>
struct push_back<typelist<H, Tail>, T>
{
	typedef typelist<H, typename push_back<Tail, T>::type> type;
};

/** 拼接两张表：concat<TL1, TL2>::type 把 TL2 接在 TL1 之后。 */
template <typename TL1, typename TL2>
struct concat;

template <typename TL2>
struct concat<null_type, TL2>
{
	typedef TL2 type;
};

template <typename H, typename Tail, typename TL2>
struct concat<typelist<H, Tail>, TL2>
{
	typedef typelist<H, typename concat<Tail, TL2>::type> type;
};

/** 反转类型表。 */
namespace detail
{
template <typename TL, typename Acc>
struct reverse_impl;

template <typename Acc>
struct reverse_impl<null_type, Acc>
{
	typedef Acc type;
};

template <typename H, typename Tail, typename Acc>
struct reverse_impl<typelist<H, Tail>, Acc>
{
	typedef typename reverse_impl<Tail, typelist<H, Acc> >::type type;
};
// 注：reverse 是类模板工具；因 <algorithm> 公开面需要 cxx14::reverse 算法
// 函数，二者在 C++98 不能同名共存——按 task-45 集成决定，typelist 工具移入
// cxx14::detail（原 cxx14::reverse 的调用点同步改 detail::reverse）。
template <typename TL>
struct reverse
{
	typedef typename reverse_impl<TL, null_type>::type type;
};

} // namespace detail
} // namespace cxx14

#endif // _CXX14_VARIADIC_TYPELIST_HPP
