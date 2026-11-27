#ifndef _CXX14_MOVE_H
#define _CXX14_MOVE_H 1

// ===========================================================================
// cxx14/move/move.hpp —— 纯 C++98 的“移动语义”三件套（tag / rvalue / move）
//
// 背景
//   本仓库的基线是从 GCC 6.4 libstdc++ 搬来的智能指针实现，按 C++14 编写。
//   要把它们改成纯 C++98，最大的障碍之一是“移动语义”：C++98 没有右值引用，
//   也就没有 T(T&&) / T& operator=(T&&) / std::move / std::forward。
//
//   本头用“显式标记 + 持有式载体 + 调用点糖”复刻 C++14 的移动调用点形状，
//   使 GCC 源码可以逐行改造：
//
//     C++14 源码                       改造后的 C++98 源码
//     -----------------------------     ------------------------------------
//     T y(std::move(x));           ->   T y(cxx14::move(x));
//     T(T&& __x)                   ->   T(const cxx14::tag<T>& __x)
//     T& operator=(T&&)            ->   T& operator=(const cxx14::tag<T>&)
//     f(std::move(__x)) 转调       ->   f(cxx14::move(__x))    // tag 幂等
//     return std::move(__x);       ->   return cxx14::move(__x);
//
// 构件
//   1) tag<T>    调用点标记，不拥有对象；只有一个指针，开销 ≈ 0。
//                - explicit tag(T&)：只能由 move() 显式产生；
//                - T& get() const：即使 const tag<T>&，get() 仍返回可写 T&
//                  （被标记的对象必须允许被搬空）。
//   2) rvalue<T> 持有式载体（工厂返回值形态），派生自 tag<T>：
//                **T 就地对齐存储在载体内部**（move_detail::aligned_buffer），
//                载体自身不再额外 new 一个堆对象 —— 这是与早期实现最重要的
//                区别（零额外堆分配）。
//                - explicit rvalue(T*)：接管堆对象（窃取内容后释放堆壳）；
//                - explicit rvalue(T&)：**构造即窃取**（T 有 tag 移动构造就用
//                  移动，否则退化为拷贝），源对象进入“有效但内容未指定”状态；
//                - rvalue(const tag<T>&)：非 explicit，从 tag 窃取，使
//                  `rvalue<T> d = cxx14::move(x);` 这种“存包装”copy-init 合法；
//                - rvalue(const rvalue&)：复制即转移（源载体被搬空）；
//                - T* release()：把内容搬回堆并交出所有权（调用方 delete）；
//                - 未被消费时析构回收存储里的对象；
//                - 异常安全：steal 抛异常时先回收 T* 形参交进来的堆壳再重抛；
//                  ~rvalue 里 destroy 抛异常被吞下（C++98 15.5.1，不传播）。
//   3) move_traits<T>  公开定制点：steal_from / destroy / move_to_heap。
//                默认真实实现按“T 是否有 tag 移动构造”分派（窃取 or 拷贝）；
//                没有 tag 移动构造又不可拷贝的类型，特化 move_traits<T> 即可
//                接入自定义转移协议（同参考项目 libs 的做法）。
//   4) move(x)   调用点语法糖（对齐 std::move 的合法实参形状，见下“入口表”）：
//                - move(T&)      非平凡资源左值 -> tag<T>；
//                - move(T&)      平凡类型（算术/指针） -> T 副本（move 即拷贝，源不变）；
//                - move(tag<T>)  -> tag<T>（幂等）；
//                - move(rvalue<T>) -> tag<T>（转基类标记，转移推迟到消费）；
//                - move(T(&)[N]) 数组 -> 原样返回引用（no-op，含四 cv 形态）。
//                - const 左值/volatile 左值/字面量故意没有可用重载
//                  （“移动 const / volatile 对象”是错误；字面量绑不到 T&）。
//
// 必须遵守的使用契约
//   * 载体与 tag 都要注意生命周期：tag 只是“一条完整表达式内”的借用凭证；
//     需要跨语句保存用 rvalue<T>（存包装）或 T 本身。
//   * 移动后源对象“有效但内容未指定”：写移动构造/赋值的人必须把源资源置空。
//   * 移动语义不是语言自动提供的：被移动类型需实现
//         T(const cxx14::tag<T>&);  T& operator=(const cxx14::tag<T>&);
//     或特化 cxx14::move_traits<T>。
//   * C++98 的 copy-init `T d = f()`（f 返回载体）仍不可用：它要求 T 的拷贝
//     构造可访问（C++98 8.5/14，即便拷贝被省略）。请用直接初始化
//         T d(f());
//     或先存包装再消费
//         rvalue<T> w = f();  T d(w);
//     （参考项目 libs 的《移动语义》文档对这几种形态有同样的结论。）
//
// 已知局限
//   * 没有引用折叠、没有完美转发（不提供 forward）。
//   * 载体就地存储支持 alignment ≤ 128（1/2/4/8/16/32/64/128 桶）；>128 或
//     非 2 的幂的对齐在编译期显式报错（align_holder 主模板没有 type，不会
//     静默把对象放在错位地址上）。非 GNU 系编译器缺 __alignof__ 时退化按 8
//     对齐（文档化边界）。
//   * 不提供 tag<Derived> -> tag<Base> 的跨类型转换；移植时写
//         cxx14::move(static_cast<Base&>(derived));
//   * 不把 tag<T> 隐式转换回 T&（会造成拷贝/移动重载二义性），保持显式。
//   * 本头不依赖 type_traits.hpp，自带最小元编程设施，可单独 include 编译。
// ===========================================================================

#include <cstddef>
#include <new>

namespace cxx14
{

// 前置声明：下面的判定 trait / 载体需要在不完整类型上做偏特化。
template<typename T> class tag;
template<typename T> class rvalue;
template<typename T> struct move_traits;

// 本模块私有的最小元编程设施。
// 注意：这里**故意**不定义 cxx14::true_type / cxx14::enable_if 等公共名字，
// 以免与 type_traits.hpp 冲突。
namespace move_detail
{

struct false_type { enum { value = 0 }; };
struct true_type  { enum { value = 1 }; };

template<bool b, typename t = void>
struct enable_if { };

template<typename t>
struct enable_if<true, t> { typedef t type; };

template<typename T> struct is_const : false_type { };
template<typename T> struct is_const<const T> : true_type { };

template<typename T> struct is_volatile : false_type { };
template<typename T> struct is_volatile<volatile T> : true_type { };

// 去掉顶层 cv（供公开 trait 使用；tag/载体自身没有 cv 语义）。
template<typename T> struct remove_cv { typedef T type; };
template<typename T> struct remove_cv<const T> { typedef typename remove_cv<T>::type type; };
template<typename T> struct remove_cv<volatile T> { typedef typename remove_cv<T>::type type; };
// const volatile 必须显式特化：否则对 const volatile 数组等类型，
// “const T”与“volatile T”两条偏特化同时匹配 → 二义（本次 E.2 数组入口触发）。
template<typename T> struct remove_cv<const volatile T> { typedef typename remove_cv<T>::type type; };

// tag 形态判定：tag<U> 与“载体”rvalue<U> 都算 tag 形态（载体派生自 tag）。
template<typename T> struct is_tag_impl : false_type { };
template<typename T> struct is_tag_impl<tag<T> > : true_type { };
template<typename T> struct is_tag_impl<rvalue<T> > : true_type { };

// 载体形态判定：只有 rvalue<U> 算载体（拥有资源的形态）。
template<typename T> struct is_rvalue_impl : false_type { };
template<typename T> struct is_rvalue_impl<rvalue<T> > : true_type { };

// ---- move 六入口分派用的判据（E.2） ---------------------------------------
template<bool _B> struct bool_constant { enum { value = _B ? 1 : 0 }; };

template<typename T> struct is_array : false_type { };
template<typename T> struct is_array<T[]> : true_type { };
template<typename T, std::size_t N> struct is_array<T[N]> : true_type { };

template<typename T> struct is_pointer_like : false_type { };
template<typename T> struct is_pointer_like<T*> : true_type { };

template<typename T> struct is_integral : false_type { };
template<> struct is_integral<bool> : true_type { };
template<> struct is_integral<char> : true_type { };
template<> struct is_integral<signed char> : true_type { };
template<> struct is_integral<unsigned char> : true_type { };
template<> struct is_integral<wchar_t> : true_type { };
template<> struct is_integral<short> : true_type { };
template<> struct is_integral<unsigned short> : true_type { };
template<> struct is_integral<int> : true_type { };
template<> struct is_integral<unsigned int> : true_type { };
template<> struct is_integral<long> : true_type { };
template<> struct is_integral<unsigned long> : true_type { };

template<typename T> struct is_floating_point : false_type { };
template<> struct is_floating_point<float> : true_type { };
template<> struct is_floating_point<double> : true_type { };
template<> struct is_floating_point<long double> : true_type { };

// 平凡移动判据（参考《移动语义》S13 白名单的保守子集）：算术类型 + 指针。
// 类/枚举/数组一律不判平凡 —— 宁可走 tag 路径（不窃取），也不会把“平凡可拷贝
// 但声明了窃取协议”的类型误判成平凡，从而避免“move 给副本、rvalue 给窃取”
// 的源状态相反与双删风险。
template<typename T>
struct is_trivial_for_move
{
private:
	typedef typename remove_cv<T>::type _M_base;
public:
	enum
	{
		value = (is_integral<_M_base>::value
		         || is_floating_point<_M_base>::value
		         || is_pointer_like<_M_base>::value)
		        && !is_array<T>::value
	};
};

// ---------------------------------------------------------------------------
// 对齐存储（对齐就地持有 T，替代“载体里放 T* 指向堆对象”）
// ---------------------------------------------------------------------------
// C++98 没有 alignof：GCC/Clang 用扩展 __alignof__，其它编译器退化为 8。
// 对齐值映射到“对齐恰好为 N 的空结构体桶”，用 union 抬高存储的对齐。
// 注意：__attribute__((aligned(N))) 的 N 必须是字面量 —— GCC 4.4 对依赖
// 表达式形式的 N 直接报错，故这里每个桶写死字面量（不用模板参数拼）。
#if defined(__GNUC__) || defined(__clang__)
# define CXX14_MOVE_ALIGNOF(T) __alignof__(T)
#else
# define CXX14_MOVE_ALIGNOF(T) 8
#endif

#if defined(__GNUC__) || defined(__clang__)
struct move_align32  { char _M_c; } __attribute__((aligned(32)));
struct move_align64  { char _M_c; } __attribute__((aligned(64)));
struct move_align128 { char _M_c; } __attribute__((aligned(128)));
#endif

// 主模板故意**没有 type**：__alignof__(T) 落在支持档之外（>128 或非 2 的幂）
// 时，实例化 aligned_buffer<T> 即编译错误，而不是静默按 16 对齐（UB）。
template<std::size_t _A>
struct align_holder { };
template<> struct align_holder<1> { typedef char type; };
template<> struct align_holder<2> { typedef short type; };
template<> struct align_holder<4> { typedef int type; };
template<> struct align_holder<8> { typedef double type; };
template<> struct align_holder<16> { typedef long double type; };
#if defined(__GNUC__) || defined(__clang__)
template<> struct align_holder<32> { typedef move_align32 type; };
template<> struct align_holder<64> { typedef move_align64 type; };
template<> struct align_holder<128> { typedef move_align128 type; };
#endif

// T 的原始存储：大小 = sizeof(T)，对齐 = alignof(T)（支持档见上）。
// union 大小 = max(sizeof(T), 对齐桶大小)：over-aligned 类型的载体相应变大，
// 属对齐存储的固有代价（与参考 aligned_storage 同性质）。
template<typename T>
union aligned_buffer
{
	char _M_bytes[sizeof(T)];
	typename align_holder<CXX14_MOVE_ALIGNOF(T)>::type _M_align;
};

// ---------------------------------------------------------------------------
// “T 是否能由 tag<T> 直接初始化”检测（即 T 是否实现了 tag 移动构造）。
// 探测放在函数形参类型里：`sizeof(T(*(tag<T>*)0))` 是直接初始化表达式，
// 无效时触发替换失败（SFINAE），于是落到省略号重载。
// ---------------------------------------------------------------------------
struct yes_type { char _M_pad[2]; };
struct no_type  { char _M_pad; };

template<typename T>
struct has_tag_ctor
{
	template<typename U>
	static yes_type test(char (*)[sizeof(U(*(tag<U>*)0))]);

	template<typename U>
	static no_type test(...);

	enum { value = sizeof(test<T>(0)) == sizeof(yes_type) };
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

} // namespace move_detail

// ---------------------------------------------------------------------------
// move_traits<T>：公开定制点（默认实现 + 全部转移操作的分派）
// ---------------------------------------------------------------------------
// 默认按“T 有没有 tag 移动构造”分派；既没有 tag 移动构造、又不可拷贝的类型，
// 可特化本模板接入自己的转移协议：
//   template<> struct cxx14::move_traits<MyResource> {
//       static void steal_from(MyResource* dst, MyResource& src) { ... }
//       static void destroy(MyResource* p) { ... }
//       static MyResource* move_to_heap(MyResource& src) { ... }
//   };
template<typename T>
struct move_traits
{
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

// ---------------------------------------------------------------------------
// tag<T>：调用点标记，不拥有对象
// ---------------------------------------------------------------------------
template<typename T>
class tag
{
public:
	// 由 move() 显式调用；explicit 保证不会有人靠隐式转换“顺手移动”。
	explicit tag(T& v) : _M_ptr(&v) { }

	// 注意返回 T&（不是 const T&）：即使拿到的是 const tag<T>&，
	// 被标记的对象也必须允许被搬空。
	T& get() const { return *_M_ptr; }

protected:
	// 供载体（rvalue<T>）指向自己的内部存储。
	explicit tag(T* p) : _M_ptr(p) { }

	// mutable：载体的“复制即转移”需要在 const 形参上把源载体置空；
	// 对普通 tag 而言本字段只读不写。
	mutable T* _M_ptr;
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
	explicit rvalue(T* __p) : tag<T>(0), _M_live(false)
	{
#if defined(__EXCEPTIONS)
		try
		{
#endif
			move_traits<T>::steal_from(_M_storage(), *__p);
#if defined(__EXCEPTIONS)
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
	explicit rvalue(T& __v) : tag<T>(0), _M_live(false)
	{
		move_traits<T>::steal_from(_M_storage(), __v);
		tag<T>::_M_ptr = _M_storage();
		_M_live = true;
	}

	// 从调用点标记窃取：非 explicit，因此
	//     cxx14::rvalue<T> d = cxx14::move(x);
	// 这种 copy-init“存包装”形态合法（与参考实现 libs 一致）。
	rvalue(const tag<T>& __o) : tag<T>(0), _M_live(false)
	{
		move_traits<T>::steal_from(_M_storage(), __o.get());
		tag<T>::_M_ptr = _M_storage();
		_M_live = true;
	}

	// 复制即转移：C++98 没有移动构造，载体复制 = 所有权转移，源载体被搬空。
	rvalue(const rvalue& __o) : tag<T>(0), _M_live(false)
	{
		if (__o._M_live)
		{
			move_traits<T>::steal_from(_M_storage(), __o.get());
			tag<T>::_M_ptr = _M_storage();
			_M_live = true;
			__o._M_reset();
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
				__o._M_reset();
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
#if defined(__EXCEPTIONS)
		try
		{
#endif
			_M_reset();
#if defined(__EXCEPTIONS)
		}
		catch (...)
		{
			// 尽力吞下，避免栈展开期间 terminate。
		}
#endif
	}

	// 交出所有权：把内容搬回堆并返回指针，调用方负责 delete。
	T* release()
	{
		T* __p = move_traits<T>::move_to_heap(*tag<T>::_M_ptr);
		_M_reset();
		return __p;
	}

	// 载体是否仍持有对象（转移/release 之后为 true）。
	bool empty() const { return !_M_live; }

private:
	// 内部存储地址（未构造状态也可取地址）。
	T* _M_storage()
	{ return static_cast<T*>(static_cast<void*>(&_M_buf)); }

	// 销毁存储中的对象并置为空态。
	// const：载体复制/赋值是“从 const 源搬空”，与 tag<T>::get() 的
	// const 可写语义一致（_M_live 因此是 mutable）。
	void _M_reset() const
	{
		if (_M_live)
		{
			move_traits<T>::destroy(tag<T>::_M_ptr);
			_M_live = false;
			tag<T>::_M_ptr = 0;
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
// move：调用点语法糖（六入口分派的 ①②③④⑤，⑥ 有意不支持）
// ---------------------------------------------------------------------------
// 入口表（对齐参考项目 libs《移动语义》6.17 的六入口；本轮落 ①②③④⑤）：
//   ① 平凡类型（算术/指针）         -> T 副本（move 即拷贝，源不变）
//   ② 非平凡资源左值                -> tag<T>
//   ③ tag<T>                        -> tag<T>（幂等）
//   ④ rvalue<T>                     -> tag<T>（转基类标记，转移推迟到消费）
//   ⑤ 数组 T(&)[N]（含四 cv 形态）  -> 原样返回数组引用（no-op）
//   ⑥ const/volatile 左值、字面量   -> 不提供可用重载（编译错误；有意更严）
//
// ① 平凡类型：返回副本（源不变）。与 ② 用 enable_if 互斥；
// const/volatile 平凡对象仍走“无匹配函数”（保持“移动 const 是错误”的约束）。
template<typename T>
inline typename move_detail::enable_if<
	move_detail::is_trivial_for_move<T>::value
	&& !move_detail::is_const<T>::value
	&& !move_detail::is_volatile<T>::value,
	T>::type
move(T& x)
{
	return x;
}

// ② 非平凡资源左值 -> tag<T>。
// 用 enable_if 排除以下情况，让它们落到“无匹配函数”的编译错误上：
//   * 平凡类型（走 ①，返回副本）；数组（走 ⑤，数组重载更特殊）；
//   * const 左值    —— “移动 const 对象”是错误（const 对象的内容不允许被搬走）；
//   * volatile 对象 —— 没有意义；
//   * tag / 载体    —— 交给 ③/④ 幂等重载，避免 move(tag) 被推导成 tag<tag<T> >。
// 字面量/临时量（右值）连 T& 都绑不上，自然不会匹配。
template<typename T>
inline typename move_detail::enable_if<
	!move_detail::is_trivial_for_move<T>::value
	&& !move_detail::is_array<T>::value
	&& !move_detail::is_const<T>::value
	&& !move_detail::is_volatile<T>::value
	&& !move_detail::is_tag_impl<T>::value,
	tag<T> >::type
move(T& x)
{
	return tag<T>(x);
}

// ③ move(tag<T>)：幂等。GCC 源码里“在移动构造里再次 std::move 转调”的写法
// （例如 : __base(std::move(__r))）改造后就是 cxx14::move(__r)，此时 __r 已是
// const cxx14::tag<T>&，这里原样返回 tag<T>。
template<typename T>
inline tag<T> move(const tag<T>& t)
{
	return t;
}

// ④ move(rvalue<T>)：载体 -> 基类标记。只记录引用、零副作用，转移仍发生在
// 消费点；因此“载体临时量经 move() 再消费”与“直接消费载体”等价。
template<typename T>
inline tag<T> move(const rvalue<T>& r)
{
	return tag<T>(r.get());
}

// ⑤ 数组：原样返回数组引用（no-op），四种 cv 形态都接住。
// 数组不是“可窃取的资源对象”（没有搬走整个数组的语义），C++11 的 std::move
// 对数组也只是返回右值引用；这里等价地返回引用本身。
template<typename T, std::size_t N>
inline T (&move(T (&x)[N]))[N] { return x; }

template<typename T, std::size_t N>
inline const T (&move(const T (&x)[N]))[N] { return x; }

template<typename T, std::size_t N>
inline volatile T (&move(volatile T (&x)[N]))[N] { return x; }

template<typename T, std::size_t N>
inline const volatile T (&move(const volatile T (&x)[N]))[N] { return x; }

} // namespace cxx14

#endif // _CXX14_MOVE_H
