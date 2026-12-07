#ifndef _CXX14_VARIADIC_HPP
#define _CXX14_VARIADIC_HPP 1

/** @file cxx14/variadic/variadic.hpp
    @brief 可变参数模块聚合头：类型表 + 固定元数构造分派 + 元数宏。

    C++98 没有可变参数模板，GCC 6.4 libstdc++ 里
    `template<typename... _Args> make_shared(_Args&&...)` 一类接口无法直接
    照搬。本模块把“一次调用的实参类型序列”显式编码成类型表（见
    <cxx14/variadic/typelist.hpp>），再用固定元数特化把类型表映射回
    `new T(args...)`：

    - 构造：@c cxx14::variadic::construct<T, TL>::apply(args...)
             （0~8 元；另有 in_place() 就地构造，供 make_shared 的
             “单次分配 + 就地构造”路径使用）
    - 元数宏：@c CXX14_TYPELIST_1 .. @c CXX14_TYPELIST_8，
             以及计数入口 @c CXX14_TYPELIST(...)（定义在扩展小头
             <cxx14/detail/platform/support/variadic_pp.hpp>，本头底部自动引入）

    消费者请包含模块聚合头（本文件）或伞头 <cxx14/cxx14.hpp>，不要直接
    包含 typelist.hpp / detail/variadic_pp.hpp 等细头。

    B 类边界（对齐 docs/cxx14兼容说明.md §5 / docs/cxx14模拟-02-STL.md §4；
    B = 部分可模拟，以下边界必须显式保留、不得假装与 C++14 等价）
    1) 元数上限 0~8，全库统一（thread/async/bind/call_once/emplace/
       make_shared/make_unique/packaged_task 同一上限，见兼容说明 §5.4）。
       construct 只有 0~8 元特化，9 元及以上没有特化 → 使用处编译失败
       （诚实不可用：不静默截断、不私扩到 16、不提供“第 9 元起丢弃”的假实现）。
    2) 实参按 const A&（引用元素按引用）转发，不模拟转发引用/引用折叠：目标
       构造函数必须能由 const 左值（或类型表声明的引用）绑定。要表达“移动/
       独占”实参，把类型表该元写成 cxx14::tag<X>，调用点**显式**写
       cxx14::move(x)（tag 构造是 explicit，不会隐式产生标记），由目标类型的
       `T(const cxx14::tag<X>&)` 构造函数自行 get()/take()；本模块只透传不解读。
    3) 跨 std 边界只能拷贝：construct 只把实参逐个转交给 T 的构造函数，没有
       转发引用可保持；std 类型（std::string 等）实参按 const 左值参与构造/
       拷贝，本模块不向 std 类型注入移动语义。
    4) 不模拟的 C 类能力：可变参数模板语法本身、initializer_list、参数包
       展开、引用折叠、完美转发；D 类废弃接口不提供。

    接口边界与已知局限见文件末尾。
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

/* C++98 下变参宏（__VA_ARGS__）只是 GNU 扩展，-pedantic 会告警，故这里用
   固定元数宏枚举：CXX14_TYPELIST_n 覆盖 1~8 元，避免把逗号交给编译器扩展。
   需要按实参个数自动分派的写法用 CXX14_TYPELIST(...)（定义在
   <cxx14/detail/platform/support/variadic_pp.hpp>：无 include 的独立系统头，靠 #pragma GCC
   system_header 抑制变参宏定义告警，本头底部自动引入）。
   宏实参里若含裸逗号（如 std::pair<int, int>），**必须先用 typedef 起别名
   中转**（例：typedef std::pair<int, int> pair_ii; CXX14_TYPELIST(pair_ii, int)）。
   注意：“整体加一层括号”不是可用的 workaround —— 括号只影响预处理器计数
   （把裸逗号藏进 1 个实参），到语言层展开成 typelist<(pair<int,int>), ...>
   时括号不是合法 type-id 的一部分，g++/clang++ 均报错（VARIADIC-001；负向
   neg_variadic_paren_workaround.cpp 固化该边界）。 */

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
   2) 值类型实参一律按 const Ai& 接收（C++98 没有转发引用），因此目标类型
      的构造参数必须能从 const 左值绑定。需要“移动/独占”语义时，把类型表
      相应元写成 cxx14::tag<X>，调用点传 cxx14::move(x)（move.hpp），由 T 的
      `T(const tag<X>&)` 构造函数自行 get()/take()；本模块只透传不解读。
      注意 tag 只做前向声明，真正使用 tag 形态时调用方必须包含 move.hpp
      （或自行提供模板头一致的 tag）。
      构造函数要求非 const 左值引用（如 T(int&)）时，把类型表该元写成
      引用类型（typelist<int&>），apply()/in_place() 会按引用原样传递，
      不再出现 C++98 非法的“引用的引用”。
   3) 类型表必须精确描述实参（去掉引用后的）类型，且不等同于重载决议：
      construct 只按类型表选元数，再把实参交给 `new T(...)` 重载解析。若 T
      的构造有多组候选（例如 `const char*` 与 `std::string`），调用方需自行
      保证类型表里的类型能唯一命中，必要时在包装层做显式转换。
   4) 类型表元素可以是引用/数组/函数/成员指针类型：引用元素按原引用传递
      （见上条），数组元素按 `const A(&)[N]` 绑定，函数类型元素按
      `R(&)(...)` 绑定（0~8 个形参的函数类型；更多形参请改用函数指针
      类型表元）。cv 限定的**元素**可以写；cv 限定的**类型表**只支持查询
      （tuple_size/tuple_element/contains/index_of），变换算法（push_front/push_back/concat/reverse）与 construct 要求表本身是无限定的 typelist/null_type。
   5) tuple_size/tuple_element 已支持 cv 限定类型表；但 index_of/contains
      不做 cv/引用归一化（元素按恒等匹配），且函数类型元素不能加 cv
      （detail::add_const/add_volatile 的覆盖边界）。
   6) index_of 未命中返回 tuple_size（哨兵），不是 -1；contains/index_of
      已改头部匹配偏特化（命中即止），使用模块内最小 detail::same。
   7) detail::same / add_const / add_volatile / add_cv 是 type_traits 模块
      合并前的临时件；合并后换成 cxx14::is_same / add_const 等即可
      （语义一致，调用点只要求 ::value / ::type）。
   8) CXX14_TYPELIST(...) 统一入口（<cxx14/detail/platform/support/variadic_pp.hpp>）依赖 C99 变参宏
      扩展，仅 g++/clang++ 支持；它只是便利层，严格标准路径仍是固定元数宏
      CXX14_TYPELIST_1..8。空表请直接写 cxx14::null_type（不提供 0 元宏）。
   9) 预处理固有限制：CXX14_TYPELIST(...) 的实参若在展开时先展开出裸逗号
      （如 CXX14_TYPELIST(CXX14_TYPELIST_1(int), char)），计数会把内层展开
      后的逗号一起数进去 → 元数错算。请改用固定元数宏 CXX14_TYPELIST_2(...)，
      或先把内层类型 typedef 掉；模板实参裸逗号（如 std::pair<int, int>）
      同理先 typedef。上述嵌套/裸逗号边界不做模拟也不静默修正（预处理器
      阶段无法区分“展开出的逗号”与“实参分隔逗号”）。 */

/* 扩展小头：CXX14_PP_NARG / CXX14_TYPELIST(...) 等计数分派宏。
   放在末尾是因为它要用本头前面定义的 CXX14_TYPELIST_1..8；它自身无
   include，仅靠 #pragma GCC system_header 抑制变参宏定义在 -pedantic
   下的告警（与 ext_shim_variadic.hpp 同一手法）。 */
#include <cxx14/variadic/detail/variadic_pp_include.hpp>

#endif // CXX14_VARIADIC_HPP

