#ifndef _CXX14_MOVE_H
#define _CXX14_MOVE_H 1

// ===========================================================================
// cxx14/move.hpp —— 纯 C++98 的“移动语义”三件套（tag / rvalue / move）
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
//                - 未被消费时析构回收存储里的对象。
//   3) move_traits<T>  公开定制点：steal_from / destroy / move_to_heap。
//                默认真实实现按“T 是否有 tag 移动构造”分派（窃取 or 拷贝）；
//                没有 tag 移动构造又不可拷贝的类型，特化 move_traits<T> 即可
//                接入自定义转移协议（同参考项目 libs 的做法）。
//   4) move(x)   调用点语法糖：
//                - move(T&)      -> tag<T>；
//                - move(tag<T>)  -> tag<T>（幂等）。
//                - const 左值/字面量故意没有可用重载（移动 const 是错误）。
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
//   * 过对齐类型（alignment > 16，如部分 SIMD 类型）不在支持范围；普通
//     标量/指针/类类型（含 long double、unique_ptr、shared_ptr）都覆盖。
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

// tag 形态判定：tag<U> 与“载体”rvalue<U> 都算 tag 形态（载体派生自 tag）。
template<typename T> struct is_tag_impl : false_type { };
template<typename T> struct is_tag_impl<tag<T> > : true_type { };
template<typename T> struct is_tag_impl<rvalue<T> > : true_type { };

// 载体形态判定：只有 rvalue<U> 算载体（拥有资源的形态）。
template<typename T> struct is_rvalue_impl : false_type { };
template<typename T> struct is_rvalue_impl<rvalue<T> > : true_type { };

// ---------------------------------------------------------------------------
// 对齐存储（对齐就地持有 T，替代“载体里放 T* 指向堆对象”）
// ---------------------------------------------------------------------------
// C++98 没有 alignof：GCC/Clang 用扩展 __alignof__，其它编译器退化为 8。
// 对齐值映射到“对齐不小于它的基础类型”，用 union 抬高存储的对齐。
#if defined(__GNUC__) || defined(__clang__)
# define CXX14_MOVE_ALIGNOF(T) __alignof__(T)
#else
# define CXX14_MOVE_ALIGNOF(T) 8
#endif

template<std::size_t _A>
struct align_holder { typedef long double type; };	// 兜底：按 16 对齐
template<> struct align_holder<1> { typedef char type; };
template<> struct align_holder<2> { typedef short type; };
template<> struct align_holder<4> { typedef int type; };
template<> struct align_holder<8> { typedef double type; };
template<> struct align_holder<16> { typedef long double type; };

// T 的原始存储：大小 = sizeof(T)，对齐 = alignof(T)（>16 时按 16 兜底）。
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
		move_traits<T>::steal_from(_M_storage(), *__p);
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
	~rvalue() { _M_reset(); }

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
// move：调用点语法糖
// ---------------------------------------------------------------------------
// move(tag<T>)：幂等。GCC 源码里“在移动构造里再次 std::move 转调”的写法
// （例如 : __base(std::move(__r))）改造后就是 cxx14::move(__r)，此时 __r 已是
// const cxx14::tag<T>&，这里原样返回 tag<T>。
template<typename T>
inline tag<T> move(const tag<T>& t)
{
	return t;
}

// move(T&) -> tag<T>。
// 用 enable_if 排除三种情况，让它们都落到“无匹配函数”的编译错误上：
//   * const 左值    —— “移动 const 对象”是错误（const 对象的内容不允许被搬走）；
//   * volatile 对象 —— 没有意义；
//   * tag / 载体    —— 交给上面的幂等重载，避免 move(tag) 被推导成 tag<tag<T> >。
// 字面量/临时量（右值）连 T& 都绑不上，自然不会匹配。
template<typename T>
inline typename move_detail::enable_if<
	!move_detail::is_const<T>::value
	&& !move_detail::is_volatile<T>::value
	&& !move_detail::is_tag_impl<T>::value,
	tag<T> >::type
move(T& x)
{
	return tag<T>(x);
}

} // namespace cxx14

#endif // _CXX14_MOVE_H
