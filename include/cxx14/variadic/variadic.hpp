// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_VARIADIC_HPP
#define CXX14_VARIADIC_HPP 1

/** @file cxx14/variadic/variadic.hpp
    @brief 可变参数模块聚合头：类型表 + 固定元数构造分派 + 元数宏。

    C++98 无变参模板：本模块把实参类型序列显式编码成类型表
    （<cxx14/variadic/typelist.hpp>），再用固定元数特化映射回 `new T(args...)`。
    构造入口 cxx14::variadic::construct<T, TL>::apply(args...)（0~8 元，另有
    in_place() 就地构造）；元数宏 CXX14_TYPELIST_1..8 与 CXX14_TYPELIST(...)
    （定义在 detail 扩展小头，本头底部自动引入）。消费者只包含本聚合头或伞头
    <cxx14/cxx14.hpp>，不要直接包含 typelist.hpp / detail 细头。

    B 类边界（部分可模拟，不得假装与 C++14 等价）：元数上限 0~8（全库统一，
    9 元及以上无特化 → 使用处编译失败，不静默截断、不私扩）；实参按 const A&
    （引用元素按引用）转发，不模拟转发引用/引用折叠，移动语义把类型表该元写成
    cxx14::tag<X> 并在调用点显式 cxx14::move(x)；跨 std 边界只能拷贝；C 类
    可变参数模板语法/initializer_list/参数包展开/引用折叠/完美转发不模拟，
    D 类废弃接口不提供。
*/

#include <cstddef>
#include <new>

#include <cxx14/variadic/typelist.hpp>

namespace cxx14
{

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

namespace detail
{

/* apply()/in_place() 的形参类型。
   一般元素用 `const A&` 绑定（零拷贝）；**引用元素**必须原样按引用传递：
   C++98 里 `const (A&)&` 是非法“引用的引用”（GCC 直接报错、Clang 只是
   宽进），若沿用 `const A&` 会让 typelist<int&> 这类类型表在 GCC 上根本
   无法实例化。函数类型同理（函数类型不能加 cv，只能引用传递）。
   有了它，构造函数要求非 const 左值引用（T(int&)）的场景也能通过
   `typelist<int&>` 正确绑定，不需要额外的 pass/mut_ref 包装。 */
template <typename A>
struct construct_param
{
	typedef const A& type;
};

template <typename A>
struct construct_param<A&>
{
	typedef A& type;
};

/* 函数类型元素：按“函数左值引用”传递（调用点传函数名即可，随后按普通
   重载决议衰变成函数指针或引用）。覆盖 0~8 个形参的函数类型，与模块的
   元数上限一致。 */
template <typename R>
struct construct_param<R()>
{
	typedef R (&type)();
};

template <typename R, typename A1>
struct construct_param<R(A1)>
{
	typedef R (&type)(A1);
};

template <typename R, typename A1, typename A2>
struct construct_param<R(A1, A2)>
{
	typedef R (&type)(A1, A2);
};

template <typename R, typename A1, typename A2, typename A3>
struct construct_param<R(A1, A2, A3)>
{
	typedef R (&type)(A1, A2, A3);
};

template <typename R, typename A1, typename A2, typename A3, typename A4>
struct construct_param<R(A1, A2, A3, A4)>
{
	typedef R (&type)(A1, A2, A3, A4);
};

template <typename R, typename A1, typename A2, typename A3, typename A4,
		  typename A5>
struct construct_param<R(A1, A2, A3, A4, A5)>
{
	typedef R (&type)(A1, A2, A3, A4, A5);
};

template <typename R, typename A1, typename A2, typename A3, typename A4,
		  typename A5, typename A6>
struct construct_param<R(A1, A2, A3, A4, A5, A6)>
{
	typedef R (&type)(A1, A2, A3, A4, A5, A6);
};

template <typename R, typename A1, typename A2, typename A3, typename A4,
		  typename A5, typename A6, typename A7>
struct construct_param<R(A1, A2, A3, A4, A5, A6, A7)>
{
	typedef R (&type)(A1, A2, A3, A4, A5, A6, A7);
};

template <typename R, typename A1, typename A2, typename A3, typename A4,
		  typename A5, typename A6, typename A7, typename A8>
struct construct_param<R(A1, A2, A3, A4, A5, A6, A7, A8)>
{
	typedef R (&type)(A1, A2, A3, A4, A5, A6, A7, A8);
};

} // namespace detail

/** 构造分派器。
    以“目标类型 T + 实参类型表 TL”为键，按 TL 的元数选中一个固定元数
    特化（0~8 元），把实参逐个以 `const Ai&` 转发给 T 的构造函数：

    @code
    typedef cxx14::typelist<int, cxx14::typelist<const char*> > args2;
    widget* p = cxx14::variadic::construct<widget, args2>::apply(1, "x");
    // 等价于 widget* p = new widget(1, "x");
    @endcode

    0~8 元的特化在下方给出；其它元数没有特化，主模板保持不完整类型，
    使用处会直接编译失败（见末尾“已知局限”）。移动语义见文件头 B 类边界。
*/
template <typename T, typename TL>
struct construct;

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

template <typename T, typename A1>
struct construct<T, typelist<A1, null_type> >
{
	typedef T value_type;
	typedef typelist<A1, null_type> typelist_type;
	enum
	{
		arity = 1
	};

	typedef typename detail::construct_param<A1>::type param1;

	static T* apply(param1 a1)
	{
		return new T(a1);
	}

	static T* in_place(void* storage, param1 a1)
	{
		return ::new (storage) T(a1);
	}
};

template <typename T, typename A1, typename A2>
struct construct<T, typelist<A1, typelist<A2, null_type> > >
{
	typedef T value_type;
	typedef typelist<A1, typelist<A2, null_type> > typelist_type;
	enum
	{
		arity = 2
	};

	typedef typename detail::construct_param<A1>::type param1;
	typedef typename detail::construct_param<A2>::type param2;

	static T* apply(param1 a1, param2 a2)
	{
		return new T(a1, a2);
	}

	static T* in_place(void* storage, param1 a1, param2 a2)
	{
		return ::new (storage) T(a1, a2);
	}
};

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

	typedef typename detail::construct_param<A1>::type param1;
	typedef typename detail::construct_param<A2>::type param2;
	typedef typename detail::construct_param<A3>::type param3;

	static T* apply(param1 a1, param2 a2, param3 a3)
	{
		return new T(a1, a2, a3);
	}

	static T* in_place(void* storage, param1 a1, param2 a2, param3 a3)
	{
		return ::new (storage) T(a1, a2, a3);
	}
};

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

	typedef typename detail::construct_param<A1>::type param1;
	typedef typename detail::construct_param<A2>::type param2;
	typedef typename detail::construct_param<A3>::type param3;
	typedef typename detail::construct_param<A4>::type param4;

	static T* apply(param1 a1, param2 a2, param3 a3, param4 a4)
	{
		return new T(a1, a2, a3, a4);
	}

	static T* in_place(void* storage, param1 a1, param2 a2, param3 a3,
					   param4 a4)
	{
		return ::new (storage) T(a1, a2, a3, a4);
	}
};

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

	typedef typename detail::construct_param<A1>::type param1;
	typedef typename detail::construct_param<A2>::type param2;
	typedef typename detail::construct_param<A3>::type param3;
	typedef typename detail::construct_param<A4>::type param4;
	typedef typename detail::construct_param<A5>::type param5;

	static T* apply(param1 a1, param2 a2, param3 a3, param4 a4,
					param5 a5)
	{
		return new T(a1, a2, a3, a4, a5);
	}

	static T* in_place(void* storage, param1 a1, param2 a2, param3 a3,
					   param4 a4, param5 a5)
	{
		return ::new (storage) T(a1, a2, a3, a4, a5);
	}
};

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

	typedef typename detail::construct_param<A1>::type param1;
	typedef typename detail::construct_param<A2>::type param2;
	typedef typename detail::construct_param<A3>::type param3;
	typedef typename detail::construct_param<A4>::type param4;
	typedef typename detail::construct_param<A5>::type param5;
	typedef typename detail::construct_param<A6>::type param6;

	static T* apply(param1 a1, param2 a2, param3 a3, param4 a4,
					param5 a5, param6 a6)
	{
		return new T(a1, a2, a3, a4, a5, a6);
	}

	static T* in_place(void* storage, param1 a1, param2 a2, param3 a3,
					   param4 a4, param5 a5, param6 a6)
	{
		return ::new (storage) T(a1, a2, a3, a4, a5, a6);
	}
};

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

	typedef typename detail::construct_param<A1>::type param1;
	typedef typename detail::construct_param<A2>::type param2;
	typedef typename detail::construct_param<A3>::type param3;
	typedef typename detail::construct_param<A4>::type param4;
	typedef typename detail::construct_param<A5>::type param5;
	typedef typename detail::construct_param<A6>::type param6;
	typedef typename detail::construct_param<A7>::type param7;

	static T* apply(param1 a1, param2 a2, param3 a3, param4 a4,
					param5 a5, param6 a6, param7 a7)
	{
		return new T(a1, a2, a3, a4, a5, a6, a7);
	}

	static T* in_place(void* storage, param1 a1, param2 a2, param3 a3,
					   param4 a4, param5 a5, param6 a6, param7 a7)
	{
		return ::new (storage) T(a1, a2, a3, a4, a5, a6, a7);
	}
};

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

	typedef typename detail::construct_param<A1>::type param1;
	typedef typename detail::construct_param<A2>::type param2;
	typedef typename detail::construct_param<A3>::type param3;
	typedef typename detail::construct_param<A4>::type param4;
	typedef typename detail::construct_param<A5>::type param5;
	typedef typename detail::construct_param<A6>::type param6;
	typedef typename detail::construct_param<A7>::type param7;
	typedef typename detail::construct_param<A8>::type param8;

	static T* apply(param1 a1, param2 a2, param3 a3, param4 a4,
					param5 a5, param6 a6, param7 a7, param8 a8)
	{
		return new T(a1, a2, a3, a4, a5, a6, a7, a8);
	}

	static T* in_place(void* storage, param1 a1, param2 a2, param3 a3,
					   param4 a4, param5 a5, param6 a6, param7 a7,
					   param8 a8)
	{
		return ::new (storage) T(a1, a2, a3, a4, a5, a6, a7, a8);
	}
};

} // namespace variadic

} // namespace cxx14

/* ==================================================================== */
/* 5. 手写类型表的元数宏                                                */
/* ==================================================================== */

/* C++98 下变参宏（__VA_ARGS__）只是 GNU 扩展，-pedantic 会告警，故用固定元数宏
   枚举 1~8 元；需要按实参个数自动分派时用 CXX14_TYPELIST(...)（定义在
   detail/platform/support/variadic_pp.hpp，靠 #pragma GCC system_header 抑制
   变参宏告警，本头底部自动引入）。
   宏实参里若含裸逗号（如 std::pair<int, int>）必须先 typedef 中转。注意“整体
   加一层括号”不可用：括号只影响预处理器计数，展开到语言层时括号不是合法
   type-id，g++/clang++ 均报错。 */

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

/* 1) 元数上限 8：construct 只特化 0~8 元，9 元以上需手写同形特化；类型表本身
      无元数上限（受编译器模板实例化深度限制）。
   2) 值类型实参按 const Ai& 接收，目标构造参数必须能从 const 左值绑定；移动/
      独占语义把类型表该元写成 cxx14::tag<X> 并在调用点传 cxx14::move(x)，由 T
      的 `T(const tag<X>&)` 自行 get()/take()（本模块只透传不解读；tag 仅前向
      声明，使用 tag 形态时调用方必须包含 move.hpp）。要求非 const 左值引用时
      把该元写成引用类型（typelist<int&>），避免 C++98 非法“引用的引用”。
   3) 类型表必须精确描述实参（去掉引用后）的类型，且不等同于重载决议：construct
      只按类型表选元数，再交给 `new T(...)` 重载解析；多组候选（如
      `const char*` 与 `std::string`）时由调用方保证类型表能唯一命中。
   4) 引用/数组/函数元素分别按原引用、`const A(&)[N]`、`R(&)(...)` 绑定（函数
      类型 0~8 个形参，更多用函数指针）；cv 限定元素可写，cv 限定类型表只支持
      查询（tuple_size/tuple_element/contains/index_of），变换算法与 construct
      要求表本身是无限定的 typelist/null_type。
   5) index_of/contains 不做 cv/引用归一化（元素按恒等匹配），函数类型元素不能
      加 cv；index_of 未命中返回 tuple_size（哨兵），不是 -1。
   6) CXX14_TYPELIST(...) 依赖 C99 变参宏扩展，仅 g++/clang++ 支持，是便利层，
      严格标准路径仍是固定元数宏 1..8。空表直接写 cxx14::null_type（无 0 元宏）。
   7) 预处理固有限制：CXX14_TYPELIST(...) 实参若先展开出裸逗号会错算元数，改用
      固定元数宏或先 typedef；模板实参裸逗号（如 std::pair<int, int>）同理。 */

/* 扩展小头：CXX14_PP_NARG / CXX14_TYPELIST(...) 等计数分派宏。放在末尾是因为
   它要用本头前面定义的 CXX14_TYPELIST_1..8；自身无 include，仅靠
   #pragma GCC system_header 抑制变参宏定义在 -pedantic 下的告警。 */
#include <cxx14/variadic/detail/variadic_pp_include.hpp>

#endif // CXX14_VARIADIC_HPP
