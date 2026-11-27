#ifndef CXX14_VARIADIC_HPP
#define CXX14_VARIADIC_HPP

/** @file variadic.hpp
    @brief 纯 C++98 可变参数模拟：递归类型表 + 固定元数构造分派。

    C++98 没有可变参数模板，GCC 6.4 libstdc++ 里
    `template<typename... _Args> make_shared(_Args&&...)` 一类接口无法直接
    照搬。本模块把“一次调用的实参类型序列”显式编码成类型表，再用固定元数
    特化把类型表映射回 `new T(args...)`：

    - @c cxx14::null_type        类型表终结符（空表）
    - @c cxx14::typelist<H, T>   尾递归类型表，T 默认 @c null_type
    - 查询：@c tuple_size / @c tuple_element / @c contains / @c index_of
             （均含 cv 限定类型表的转发；contains/index_of 命中即止）
    - 变换：@c push_front / @c push_back / @c concat / @c reverse
    - 构造：@c cxx14::variadic::construct<T, TL>::apply(args...)
             （0~8 元；另有 in_place() 就地构造，供 make_shared 的
             “单次分配 + 就地构造”路径使用）
    - 元数宏：@c CXX14_TYPELIST_1 .. @c CXX14_TYPELIST_8，
             以及计数入口 @c CXX14_TYPELIST(...)（定义在扩展小头
             <cxx14/variadic_pp.hpp>，本头底部自动引入）

    本头自足：只依赖 C++98 的 <cstddef> 与 <new>，不 include 库内其它模块。
    接口边界与已知局限见文件末尾。
*/

#include <cstddef>
#include <new>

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
	static const std::size_t value = 0;
};

template <typename H, typename T>
struct tuple_size<typelist<H, T> >
{
	static const std::size_t value = 1 + tuple_size<T>::value;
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
template <std::size_t I, typename TL>
struct tuple_element;

template <typename H, typename T>
struct tuple_element<0, typelist<H, T> >
{
	typedef H type;
};

template <std::size_t I, typename H, typename T>
struct tuple_element<I, typelist<H, T> >
{
	typedef typename tuple_element<I - 1, T>::type type;
};

/* cv 限定类型表：元素类型带相同的顶层 cv（对齐标准 tuple_element 语义）。 */
template <std::size_t I, typename TL>
struct tuple_element<I, const TL>
{
	typedef typename detail::add_const<
		typename tuple_element<I, TL>::type>::type type;
};

template <std::size_t I, typename TL>
struct tuple_element<I, volatile TL>
{
	typedef typename detail::add_volatile<
		typename tuple_element<I, TL>::type>::type type;
};

template <std::size_t I, typename TL>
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

/** TL 中 T 首次出现的下标（从 0 计）。
    未出现时 value == tuple_size<TL>::value（哨兵值，与 npos 同义，不是 -1）。
    分派走“头部匹配偏特化”：命中即止（O(K)），未命中才遍历到底（O(N)）。 */
namespace detail
{
/* npos 基座：所有特化共享“未找到 = 表长”的语义。 */
template <typename TL>
struct index_of_npos
{
	static const std::size_t npos = tuple_size<TL>::value;
};
} // namespace detail

template <typename TL, typename T>
struct index_of;

template <typename T>
struct index_of<null_type, T> : detail::index_of_npos<null_type>
{
	/* 相对终结符 0：上层每跳过一个元素 +1，故未命中时自然得到表长。 */
	static const std::size_t value = 0;
};

/* 一般节点：头不是 T，继续查尾。 */
template <typename H, typename Tail, typename T>
struct index_of<typelist<H, Tail>, T>
	: detail::index_of_npos<typelist<H, Tail> >
{
	static const std::size_t value = 1 + index_of<Tail, T>::value;
};

/* 命中：头就是 T（比一般节点更特化，胜出且尾链不实例化）。 */
template <typename Tail, typename T>
struct index_of<typelist<T, Tail>, T>
	: detail::index_of_npos<typelist<T, Tail> >
{
	static const std::size_t value = 0;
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
} // namespace detail

template <typename TL>
struct reverse
{
	typedef typename detail::reverse_impl<TL, null_type>::type type;
};

/* ==================================================================== */
/* 4. 固定元数构造分派                                                  */
/* ==================================================================== */

/* move.hpp 的调用点标记：tag<X> 持有“可被当作右值消费的 X 左值”，
   get() 取回 X&。本模块不 include move.hpp（避免模块间依赖），在这里只做
   前向声明：tag 形态的实参由 construct 以 const tag<X>& 接收并原样透传，
   由目标类型的构造函数自行 get()/take()。模板前置声明可重复，故与 move.hpp
   同时出现、任意包含顺序都合法；唯一要求是 move.hpp 里 tag 的模板头与本
   声明一致（`template <typename T> class tag`，参考实现正是如此）。 */
template <typename T>
class tag;

namespace variadic
{

/** 构造分派器。
    以“目标类型 T + 实参类型表 TL”为键，按 TL 的元数选中一个固定元数
    特化（0~8 元），把实参逐个以 `const Ai&` 转发给 T 的构造函数：

    @code
    typedef cxx14::typelist<int, cxx14::typelist<const char*> > args2;
    widget* p = cxx14::variadic::construct<widget, args2>::apply(1, "x");
    // 等价于 widget* p = new widget(1, "x");
    @endcode

    0~8 元的特化在下方给出；其它元数没有特化，主模板保持不完整类型，
    使用处会直接编译失败（见末尾“已知局限”）。

    需要移动语义的实参：把类型表该元写成 cxx14::tag<X>，调用点传
    cxx14::move(x)（move.hpp 返回 tag<X>），T 侧提供
    `T(const cxx14::tag<X>&)` 构造函数消费。本模块只透传，不解读 tag。
*/
template <typename T, typename TL>
struct construct;

/** 0 元：new T()。 */
template <typename T>
struct construct<T, null_type>
{
	typedef T value_type;
	typedef null_type typelist_type;
	enum
	{
		arity = 0
	};

	/** 堆分配构造，返回新对象；分配失败由 operator new 抛异常。 */
	static T* apply()
	{
		return new T();
	}

	/** 就地构造：在 storage 指向的原始内存上 placement new 并返回对象
	    起始地址（供 make_shared 的单次分配路径使用）。 */
	static T* in_place(void* storage)
	{
		return ::new (storage) T();
	}
};

/** 1 元。 */
template <typename T, typename A1>
struct construct<T, typelist<A1, null_type> >
{
	typedef T value_type;
	typedef typelist<A1, null_type> typelist_type;
	enum
	{
		arity = 1
	};

	static T* apply(const A1& a1)
	{
		return new T(a1);
	}

	static T* in_place(void* storage, const A1& a1)
	{
		return ::new (storage) T(a1);
	}
};

/** 2 元。 */
template <typename T, typename A1, typename A2>
struct construct<T, typelist<A1, typelist<A2, null_type> > >
{
	typedef T value_type;
	typedef typelist<A1, typelist<A2, null_type> > typelist_type;
	enum
	{
		arity = 2
	};

	static T* apply(const A1& a1, const A2& a2)
	{
		return new T(a1, a2);
	}

	static T* in_place(void* storage, const A1& a1, const A2& a2)
	{
		return ::new (storage) T(a1, a2);
	}
};

/** 3 元。 */
template <typename T, typename A1, typename A2, typename A3>
struct construct<
	T, typelist<A1, typelist<A2, typelist<A3, null_type> > > >
{
	typedef T value_type;
	typedef typelist<A1, typelist<A2, typelist<A3, null_type> > > typelist_type;
	enum
	{
		arity = 3
	};

	static T* apply(const A1& a1, const A2& a2, const A3& a3)
	{
		return new T(a1, a2, a3);
	}

	static T* in_place(void* storage, const A1& a1, const A2& a2, const A3& a3)
	{
		return ::new (storage) T(a1, a2, a3);
	}
};

/** 4 元。 */
template <typename T, typename A1, typename A2, typename A3, typename A4>
struct construct<
	T, typelist<A1, typelist<A2, typelist<A3, typelist<A4, null_type> > > > >
{
	typedef T value_type;
	typedef typelist<A1, typelist<A2, typelist<A3, typelist<A4, null_type> > > >
		typelist_type;
	enum
	{
		arity = 4
	};

	static T* apply(const A1& a1, const A2& a2, const A3& a3, const A4& a4)
	{
		return new T(a1, a2, a3, a4);
	}

	static T* in_place(void* storage, const A1& a1, const A2& a2, const A3& a3,
					   const A4& a4)
	{
		return ::new (storage) T(a1, a2, a3, a4);
	}
};

/** 5 元。 */
template <typename T, typename A1, typename A2, typename A3, typename A4,
		  typename A5>
struct construct<
	T, typelist<A1, typelist<A2, typelist<A3, typelist<A4,
			 typelist<A5, null_type> > > > > >
{
	typedef T value_type;
	typedef typelist<A1, typelist<A2, typelist<A3, typelist<A4,
			 typelist<A5, null_type> > > > > typelist_type;
	enum
	{
		arity = 5
	};

	static T* apply(const A1& a1, const A2& a2, const A3& a3, const A4& a4,
					const A5& a5)
	{
		return new T(a1, a2, a3, a4, a5);
	}

	static T* in_place(void* storage, const A1& a1, const A2& a2, const A3& a3,
					   const A4& a4, const A5& a5)
	{
		return ::new (storage) T(a1, a2, a3, a4, a5);
	}
};

/** 6 元。 */
template <typename T, typename A1, typename A2, typename A3, typename A4,
		  typename A5, typename A6>
struct construct<
	T, typelist<A1, typelist<A2, typelist<A3, typelist<A4,
			 typelist<A5, typelist<A6, null_type> > > > > > >
{
	typedef T value_type;
	typedef typelist<A1, typelist<A2, typelist<A3, typelist<A4,
			 typelist<A5, typelist<A6, null_type> > > > > > typelist_type;
	enum
	{
		arity = 6
	};

	static T* apply(const A1& a1, const A2& a2, const A3& a3, const A4& a4,
					const A5& a5, const A6& a6)
	{
		return new T(a1, a2, a3, a4, a5, a6);
	}

	static T* in_place(void* storage, const A1& a1, const A2& a2, const A3& a3,
					   const A4& a4, const A5& a5, const A6& a6)
	{
		return ::new (storage) T(a1, a2, a3, a4, a5, a6);
	}
};

/** 7 元。 */
template <typename T, typename A1, typename A2, typename A3, typename A4,
		  typename A5, typename A6, typename A7>
struct construct<
	T, typelist<A1, typelist<A2, typelist<A3, typelist<A4,
			 typelist<A5, typelist<A6, typelist<A7, null_type> > > > > > > >
{
	typedef T value_type;
	typedef typelist<A1, typelist<A2, typelist<A3, typelist<A4,
			 typelist<A5, typelist<A6, typelist<A7, null_type> > > > > > >
		typelist_type;
	enum
	{
		arity = 7
	};

	static T* apply(const A1& a1, const A2& a2, const A3& a3, const A4& a4,
					const A5& a5, const A6& a6, const A7& a7)
	{
		return new T(a1, a2, a3, a4, a5, a6, a7);
	}

	static T* in_place(void* storage, const A1& a1, const A2& a2, const A3& a3,
					   const A4& a4, const A5& a5, const A6& a6, const A7& a7)
	{
		return ::new (storage) T(a1, a2, a3, a4, a5, a6, a7);
	}
};

/** 8 元（本模块上限）。 */
template <typename T, typename A1, typename A2, typename A3, typename A4,
		  typename A5, typename A6, typename A7, typename A8>
struct construct<
	T, typelist<A1, typelist<A2, typelist<A3, typelist<A4,
			 typelist<A5, typelist<A6, typelist<A7,
			 typelist<A8, null_type> > > > > > > > >
{
	typedef T value_type;
	typedef typelist<A1, typelist<A2, typelist<A3, typelist<A4,
			 typelist<A5, typelist<A6, typelist<A7,
			 typelist<A8, null_type> > > > > > > > typelist_type;
	enum
	{
		arity = 8
	};

	static T* apply(const A1& a1, const A2& a2, const A3& a3, const A4& a4,
					const A5& a5, const A6& a6, const A7& a7, const A8& a8)
	{
		return new T(a1, a2, a3, a4, a5, a6, a7, a8);
	}

	static T* in_place(void* storage, const A1& a1, const A2& a2, const A3& a3,
					   const A4& a4, const A5& a5, const A6& a6, const A7& a7,
					   const A8& a8)
	{
		return ::new (storage) T(a1, a2, a3, a4, a5, a6, a7, a8);
	}
};

} // namespace variadic

} // namespace cxx14

/* ==================================================================== */
/* 5. 手写类型表的元数宏                                                */
/* ==================================================================== */

/* C++98 下变参宏（__VA_ARGS__）只是 GNU 扩展，-pedantic 会告警，故这里用
   固定元数宏枚举：CXX14_TYPELIST_n 覆盖 1~8 元，避免把逗号交给编译器扩展。
   需要按实参个数自动分派的写法用 CXX14_TYPELIST(...)（定义在
   <cxx14/variadic_pp.hpp>：无 include 的独立系统头，靠 #pragma GCC
   system_header 抑制变参宏定义告警，本头底部自动引入）。
   宏实参里若含裸逗号（如 std::pair<int, int>），请先用 typedef 起别名，
   或整体加一层括号后手动展开。 */

#define CXX14_TYPELIST_1(T1) cxx14::typelist<T1, cxx14::null_type>
#define CXX14_TYPELIST_2(T1, T2) cxx14::typelist<T1, CXX14_TYPELIST_1(T2)>
#define CXX14_TYPELIST_3(T1, T2, T3)                                           \
	cxx14::typelist<T1, CXX14_TYPELIST_2(T2, T3)>
#define CXX14_TYPELIST_4(T1, T2, T3, T4)                                       \
	cxx14::typelist<T1, CXX14_TYPELIST_3(T2, T3, T4)>
#define CXX14_TYPELIST_5(T1, T2, T3, T4, T5)                                   \
	cxx14::typelist<T1, CXX14_TYPELIST_4(T2, T3, T4, T5)>
#define CXX14_TYPELIST_6(T1, T2, T3, T4, T5, T6)                               \
	cxx14::typelist<T1, CXX14_TYPELIST_5(T2, T3, T4, T5, T6)>
#define CXX14_TYPELIST_7(T1, T2, T3, T4, T5, T6, T7)                           \
	cxx14::typelist<T1, CXX14_TYPELIST_6(T2, T3, T4, T5, T6, T7)>
#define CXX14_TYPELIST_8(T1, T2, T3, T4, T5, T6, T7, T8)                       \
	cxx14::typelist<T1, CXX14_TYPELIST_7(T2, T3, T4, T5, T6, T7, T8)>

/* ==================================================================== */
/* 6. 已知局限（使用前必读）                                            */
/* ==================================================================== */

/* 1) 元数上限 8。construct 只特化 0~8 元；9 元以上需要手写一段同形特化，
      没有变参宏可自动扩展。类型表本身没有元数上限（递归深度受编译器
      模板实例化深度限制）。
   2) 实参一律按 const Ai& 接收（C++98 没有转发引用），因此目标类型的构造
      参数必须能从 const 左值绑定。需要“移动/独占”语义时，把类型表相应元
      写成 cxx14::tag<X>，调用点传 cxx14::move(x)（move.hpp），由 T 的
      `T(const tag<X>&)` 构造函数自行 get()/take()；本模块只透传不解读。
      注意 tag 只做前向声明，真正使用 tag 形态时调用方必须包含 move.hpp
      （或自行提供模板头一致的 tag）。
   3) 类型表必须精确描述实参（去掉引用后的）类型，且不等同于重载决议：
      construct 只按类型表选元数，再把实参交给 `new T(...)` 重载解析。若 T
      的构造有多组候选（例如 `const char*` 与 `std::string`），调用方需自行
      保证类型表里的类型能唯一命中，必要时在包装层做显式转换。
   4) 数组、引用、cv 限定的类型不宜写进类型表：`const Ai&` 对引用类型会发生
      引用折叠以外的意外绑定；请用值类型或指针。
   5) tuple_size/tuple_element 已支持 cv 限定类型表；但 index_of/contains
      不做 cv/引用归一化（元素按恒等匹配），且函数类型元素不能加 cv
      （detail::add_const/add_volatile 的覆盖边界）。
   6) index_of 未命中返回 tuple_size（哨兵），不是 -1；contains/index_of
      已改头部匹配偏特化（命中即止），使用模块内最小 detail::same。
   7) detail::same / add_const / add_volatile / add_cv 是 type_traits 模块
      合并前的临时件；合并后换成 cxx14::is_same / add_const 等即可
      （语义一致，调用点只要求 ::value / ::type）。
   8) CXX14_TYPELIST(...) 统一入口（<cxx14/variadic_pp.hpp>）依赖 C99 变参宏
      扩展，仅 g++/clang++ 支持；它只是便利层，严格标准路径仍是固定元数宏
      CXX14_TYPELIST_1..8。空表请直接写 cxx14::null_type（不提供 0 元宏）。 */

/* 扩展小头：CXX14_PP_NARG / CXX14_TYPELIST(...) 等计数分派宏。
   放在末尾是因为它要用本头前面定义的 CXX14_TYPELIST_1..8；它自身无
   include，仅靠 #pragma GCC system_header 抑制变参宏定义在 -pedantic
   下的告警（与 ext_shim_variadic.hpp 同一手法）。 */
#include <cxx14/variadic_pp.hpp>

#endif // CXX14_VARIADIC_HPP
