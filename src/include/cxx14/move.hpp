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
//   本头用“显式标记 + 载体 + 调用点糖”三件套，把 C++14 的移动调用点形状
//   一一对应地复刻出来，使 GCC 源码可以逐行改造：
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
//   1) tag<T>    调用点标记，不拥有对象。
//                只把“这个 T& 可以被窃取”这件事带到调用点上，开销 = 一个指针。
//                - explicit tag(T&)：只能由 move() 显式产生，禁止隐式转换；
//                - T& get() const：即使是 const tag<T>&，get() 仍返回可写的 T&，
//                  因为“被标记的对象”必须允许被搬空（这正是移动的本意）。
//   2) rvalue<T> 载体 / 工厂返回值类型，派生自 tag<T>，拥有一个堆上的 T。
//                用于“函数按值返回一个（可能不可拷贝的）对象”这类 C++14 里靠
//                移动构造完成的场景：返回载体只搬指针，不拷贝 T；载体未被消费时
//                析构自动 delete 堆对象；被 T 的移动构造消费后，堆对象只剩空壳
//                （资源已被窃走），此时 delete 空壳是安全的。
//                - explicit rvalue(T*)：接管一个已经 new 好的对象；
//                - explicit rvalue(T&)：把左值复制（构造）到堆上；
//                - 复制即转移：C++98 没有移动构造，载体复制 = 所有权转移，
//                  源载体指针被置空；
//                - T* release()：交出所有权并置空，调用方负责 delete。
//   3) move(x)   调用点语法糖。
//                - move(T&)      -> tag<T>；
//                - move(tag<T>)  -> tag<T>（幂等：GCC 源码里“在移动构造中再次
//                  std::move 转调基类/成员”的写法可以原样保留）。
//                - 对 const 左值、字面量故意不提供可用重载，所以“移动一个
//                  const 对象”在 move() 调用点就是编译错误。
//
// 必须遵守的使用契约
//   * 载体必须**直接初始化**：
//         cxx14::rvalue<X> r(new X(...));      // 对：直接初始化
//         cxx14::rvalue<X> r = new X(...);     // 错：rvalue(T*) 是 explicit
//     强制直接初始化，是为了让“接管堆对象”这一步必须是显式的，防止误把指针
//     当作值来拷贝。
//   * 移动后源对象“有效但内容未指定”：
//         写移动构造/移动赋值的人必须把源对象的资源置空（指针置 0、尺寸置 0
//         等），使源对象仍然可以安全析构、可以再次赋值；但**不能假设它保留
//         原值**。对载体而言，搬空堆对象里的资源也正是载体析构能安全 delete
//         空壳的前提。
//   * 只有 move() 能产生 tag<T>（tag 的构造是 explicit 的）；tag 不拥有对象，
//     不要保存 tag 并让它比被标记的对象活得更久。move() 返回的 tag 只是“这一
//     条完整表达式内”的借用凭证。
//   * 不要把载体切片成 tag<T> 后长期保存：载体析构会 delete 堆对象，届时 tag
//     会悬空。需要长期保存资源请用 release()。
//
// 已知局限
//   * 没有引用折叠、没有完美转发：本模块不提供 forward；移植 GCC 源码时，原
//     std::forward 的调用点按“const 引用 + 值传递”改写即可。
//   * 载体把对象搬到堆上，比真正的移动多一次 new/delete —— 这是 C++98 复刻的
//     固有代价，只应用在“必须穿越函数返回值”的地方，普通传参直接用 tag<T>。
//   * 不提供 tag<Derived> -> tag<Base> 的跨类型转换：移植时写
//         cxx14::move(static_cast<Base&>(derived));
//   * 也没有把 tag<T> 隐式转换回 T& 的“方便转换”：那会让
//     T y(cxx14::move(x)) 在拷贝构造与移动构造之间产生二义性，必须保持显式。
//   * 移动语义不是语言自动提供的：被移动类型必须自己实现
//         T(const cxx14::tag<T>&);  T& operator=(const cxx14::tag<T>&);
//   * 本头不依赖 type_traits.hpp（该模块独立演进），自带最小的
//     enable_if / is_const / is_tag_impl 实现，可单独 include 编译。
// ===========================================================================

namespace cxx14
{

// 前置声明：下面的判定 trait 需要在不完整类型上做偏特化。
template<typename T> class tag;
template<typename T> class rvalue;

// 本模块私有的最小元编程设施。
// 注意：这里**故意**不定义 cxx14::true_type / cxx14::enable_if 等公共名字，
// 以免与将来（或并行的）type_traits.hpp 冲突。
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
// 公开 trait is_tag<> 用它；move(T&) 的排除条件也用它。
template<typename T> struct is_tag_impl : false_type { };
template<typename T> struct is_tag_impl<tag<T> > : true_type { };
template<typename T> struct is_tag_impl<rvalue<T> > : true_type { };

// 载体形态判定：只有 rvalue<U> 算载体（拥有资源的形态）。
template<typename T> struct is_rvalue_impl : false_type { };
template<typename T> struct is_rvalue_impl<rvalue<T> > : true_type { };

} // namespace move_detail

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
	// 供载体（rvalue<T>）用“已 new 好的对象”直接构造基类。
	explicit tag(T* p) : _M_ptr(p) { }

	// mutable：载体的“复制即转移”需要在 const rvalue& 形参上把源载体的指针
	// 置空；对普通 tag 而言本字段只读不写。
	mutable T* _M_ptr;
};

// ---------------------------------------------------------------------------
// rvalue<T>：拥有堆上 T 对象的载体（工厂返回值形态）
// ---------------------------------------------------------------------------
template<typename T>
class rvalue : public tag<T>
{
public:
	// 接管一个已经 new 好的对象；explicit，故载体必须直接初始化。
	explicit rvalue(T* p) : tag<T>(p) { }

	// 把左值复制（构造）到堆上；同样 explicit。
	// 注意：只有可拷贝的 T 才能用这个构造；不可拷贝的 T 用 rvalue(T*)。
	explicit rvalue(T& v) : tag<T>(new T(v)) { }

	// 复制即转移：C++98 没有移动构造，载体复制 = 所有权转移，
	// 源载体被置空（mutable，所以 const 形参也能清空）。
	rvalue(const rvalue& o) : tag<T>(o._M_ptr)
	{
		o._M_ptr = 0;
	}

	// 赋值同样是转移：先释放自己拥有的对象，再接管源载体的对象，最后把源
	// 载体置空。自赋值时什么也不做（否则会把自己的对象删掉）。
	rvalue& operator=(const rvalue& o)
	{
		if (this != &o)
		{
			delete this->_M_ptr;
			this->_M_ptr = o._M_ptr;
			o._M_ptr = 0;
		}
		return *this;
	}

	// 未被消费时析构回收：delete 堆上的 T。
	// 若已被消费（T 的移动构造已把堆对象的资源窃走），delete 的只是安全空壳。
	~rvalue()
	{
		delete this->_M_ptr;
	}

	// 交出所有权：返回堆对象指针并把载体置空，调用方负责 delete。
	T* release()
	{
		T* p = this->_M_ptr;
		this->_M_ptr = 0;
		return p;
	}

	// 载体是否仍持有对象（转移/release 之后为 true）。
	bool empty() const { return this->_M_ptr == 0; }

	// 说明：载体只有一个指针状态，统一放在基类 tag<T>::_M_ptr 里；
	// 复制/赋值已在上面显式定义为“转移”，所以不需要额外成员。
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

// 把可拷贝的左值复制到堆上（不可拷贝的 T 不要调用这个）。
template<typename T>
inline rvalue<T> make_rvalue_copy(T& v)
{
	return rvalue<T>(v);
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
