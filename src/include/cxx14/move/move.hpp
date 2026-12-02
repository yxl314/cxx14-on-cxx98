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
//                  空载体（已转移/已 release/由空指针构造）返回 0；
//                - 未被消费时析构回收存储里的对象；
//                - 空指针构造：rvalue<T>(0) 得到空载体（工厂可用它表示“没有
//                  对象”），消费端必须先 empty() 检查；
//                - 单次消费契约：载体被 T(const tag<T>&) 借用消费后，载体仍
//                  持有被搬空的 moved-from 空壳（empty() 仍为 false，直到转移/
//                  release/析构）；不要对空载体取 get() 或再次消费；
//                - 异常安全：steal 抛异常时先回收 T* 形参交进来的堆壳再重抛；
//                  destroy 违约抛异常时 ~rvalue 吞下（C++98 15.5.1）且载体先
//                  置空（绝不二次 destroy）；release 在该情况下回收搬回堆的
//                  副本后重抛，不泄漏。
//   3) move_traits<T>  公开定制点：steal_from / destroy / move_to_heap /
//                nothrow_move。默认协议实现见 move_traits_base<T>（move_traits
//                默认派生自它）；默认 nothrow_move 按“T 是否有 tag 移动构造”
//                自动判定（见 5)）。没有 tag 移动构造又不可拷贝的类型，特化
//                move_traits<T> 即可接入自定义转移协议（同参考项目 libs 的做法）。
//   3b) move_traits_base<T> 默认转移协议 + 默认 nothrow_move 申报位；特化
//                move_traits 时若只想覆盖某一项（典型：把可能抛的移动降级为
//                拷贝回退），派生本模板即可，不必重复实现三个转移操作。
//   4) move(x)   调用点语法糖（对齐 C++14 std::move 的合法实参形状）：
//                - move(T&)      非平凡资源左值 -> tag<T>；
//                - move(T&)      平凡类型（非类/联合、非数组、非函数：算术、
//                  指针、枚举、成员指针、long long 等扩展算术）-> T 副本
//                  （move 即拷贝，源不变）；
//                - move(tag<T>)  -> tag<T>（幂等）；
//                - move(rvalue<T>) -> tag<T>（转基类标记，转移推迟到消费）；
//                - move(T(&)[N]) 数组 -> 原样返回数组引用（no-op，含四 cv 形态）；
//                - move(const T&) -> const T&（const 左值降级：C++14 std::move 对
//                  const 实参给出 const T&&，本库给 const T&；消费端走拷贝，
//                  move-only 类型在消费端自然报错）；
//                - move(volatile T&) -> volatile T&（交付 volatile 引用 no-op，
//                  无法被正常消费——与 C++14 返回 volatile T&& 的失败面一致）；
//                - move(函数左值) -> 函数引用（no-op：函数没有可搬走的状态；
//                  也避免 tag<Fn> 构造在函数实参上二义）。
//                - 裸临时量/字面量仍不能作 move 实参（C++98 的 T& 绑不上右值，
//                  见“已知局限”）。
//   5) move_if_noexcept(T&)   C++14 std::move_if_noexcept 的近似：按公开定制点
//                move_traits<T>::nothrow_move 选择 tag<T>（移动分支）或
//                const T&（拷贝回退分支），规则与边界见同节注释。
//   6) fwd / forward          受限“保类别转发”（单跳工厂转发；不能完美转发）。
//   7) swap / exchange        move 感知 swap（类类型 + 数组）与 exchange 两入口。
//   declval 不在此头重复实现：它由 type_traits 模块提供（<cxx14/type_traits/
//   type_traits.hpp> 或伞头 <cxx14/cxx14.hpp> 可见）。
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
// B 类边界（对齐 docs/cxx14兼容说明.md §4 / docs/cxx14模拟-02-STL.md §4；
// B = 部分可模拟，以下边界必须显式保留、不得假装与 C++14 等价）
//   1) 移动必须显式：tag<T> 的构造是 explicit，只能由 cxx14::move(x)（或载体
//      / 手写 tag 直接初始化）产生。普通左值不会隐式变成 tag，因此不会“顺手”
//      触发移动；显式拷贝一个 tag<T> 只复制这条借用凭证，不移动被标记对象。
//   2) 不伪造 T&&：没有右值引用、引用折叠与完美转发；fwd/forward 只做单跳
//      “保类别转发”，泛型转发按 const T& 拷贝（兼容说明 §4.7）。
//   3) std 边界：tag<T> 不会触发 std 类型的移动入口（C++98 std 没有 tag 重载，
//      本库无法注入）。把 cxx14::move(x) 传给 std::vector::push_back 一类
//      “const T&”入口时：
//        - T 可拷贝且实现了 tag 移动构造：先经 T(const tag<T>&) 构造出临时
//          对象（源对象被搬空），再由 std 把临时对象拷进容器 —— 比 C++14 的
//          移动多一次拷贝，源对象状态与 C++14 相同（被搬空）；
//        - T 不可拷贝：std 容器要求拷贝，直接编译失败。
//      结论：跨 std 边界只能拷贝，不要依赖 tag 获得 std 容器的移动优化。
//   4) 退化（消费端）：const 左值经 move() 降级为 const T&（拷贝，源不变）；
//      纯拷贝类型（无 tag 移动构造）没有消费 tag 的入口，`T d(move(x))` 会
//      编译失败而不会静默拷贝 —— 这类类型请直接传左值（兼容说明 §4.5 的
//      “退化为拷贝”在 C++98 由调用点选择拷贝入口兑现，不是 move() 自动降级）。
//   5) noexcept / constexpr 拼写不模拟；move_if_noexcept 以公开定制点
//      move_traits<T>::nothrow_move 近似“不抛”判定（兼容说明 §4.6，规则见
//      本头 move_if_noexcept 一节）；C++14 的自动 noexcept 推导不可表达。
//   6) 载体形态：兼容说明 §4.2 的 rvalue<T> 示意代码是“拷贝持有”的简化形态；
//      本实现（承接参考项目 libs）是“就地存储 + 构造即窃取 + 未消费析构回收”
//      的持有式载体，get() 返回 T&，且不要求 T 可拷贝。两者的语义目标（工厂
//      安全返回、单次消费）一致；对外行为以本文件“构件”一节 2) 的说明为准。
//
// 已知局限
//   * 没有引用折叠、没有完美转发：fwd/forward 只做“单跳保类别转发”，不能转发到
//     任意函数，也无法保持实参的 cv/引用组合（见同节注释与能力对齐文档）。
//   * 裸临时量/字面量不能作为 move 实参（T& 无法绑定右值）；需要搬临时对象时
//     用工厂载体 rvalue<T>，或直接构造。const/volatile 左值可以 move，但结果是
//     const/volatile 引用，消费端仍需拷贝路径（move-only 类型因此消费失败）。
//   * noexcept/constexpr 拼写不模拟（C++98 语法）；move_if_noexcept 以公开定制点
//     move_traits<T>::nothrow_move 近似“noexcept 可移动”（默认值按“存在 tag 移动
//     入口”自动判定，显式特化可覆盖，规则见该节注释）。
//   * 派生类移动构造不能直接用 `base(cxx14::move(o))`（o 是 tag<Derived>，
//     tag 不做 Derived -> Base 跨类型转换）：按基类子对象重新打标，写成
//         base(cxx14::move(static_cast<base&>(o.get())))
//     （兼容说明 §4.3 约定 4 的 `base(cxx14::tag<base>(o))` 形态在本库不成立）。
//   * swap 的泛型重载只覆盖类类型（标量/指针请用 std::swap：智能指针内部有
//     `using std::swap; swap(指针, 指针)` 调用点，泛型重载若覆盖指针会与
//     std::swap 二义）。数组 swap 逐层递归到最内层元素（支持多维数组）；
//     const/volatile 对象与 const 元素数组不参与重载（编译期“无匹配”拒绝）。
//   * exchange(T&, const T&) 与 exchange(T&, const tag<T>&) 都有自交换保护：
//     旧值取出后不再对同一对象做自赋值；源对象按“已搬空”语义保留。
//   * 载体就地存储支持 alignment ≤ 128（1/2/4/8/16/32/64/128 桶）；>128 或
//     非 2 的幂的对齐在编译期显式报错（align_holder 主模板没有 type，不会
//     静默把对象放在错位地址上）。经 compiler.hpp 探测对齐设施：
//     GNU/Clang（__alignof__/__attribute__）与 MSVC（__alignof/__declspec）
//     都走精确对齐；无对齐设施的编译器退化为按 8 对齐（文档化边界）。
//   * 不把 tag<T> 隐式转换回 T&（会造成拷贝/移动重载二义性），保持显式。
//   * 本头不依赖 type_traits.hpp，自带最小元编程设施，可单独 include 编译。
// ===========================================================================

#include <cstddef>
#include <new>

/* 编译器设施统一封装（对齐/noreturn/builtin 的跨后端写法）。 */
#include <cxx14/detail/platform/compiler/compiler.hpp>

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

// SFINAE 尺寸探针（2 字节 = 命中，1 字节 = 落空）；供多个探测 trait 复用。
struct yes_type { char _M_pad[2]; };
struct no_type  { char _M_pad; };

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
template<typename T, ::std::size_t N> struct is_array<T[N]> : true_type { };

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
template<typename T>
struct is_function
{
	enum { value = (!is_array<T>::value && !is_const<const T>::value) ? 1 : 0 };
};

// 平凡移动判据（参考《移动语义》S13 白名单的保守子集，改为“补集”写法）：
//   * 平凡 = 非类/联合、非数组、非函数 —— 即算术类型、指针、枚举、成员指针、
//     以及编译器扩展算术（long long 等）都按“move 即拷贝”处理，与 C++14
//     std::move 对它们的可观察行为一致；
//   * 类/联合一律**不判平凡** —— 宁可走 tag 路径（不窃取），也不会把“平凡可
//     拷贝但声明了窃取协议”的类型误判成平凡，避免源状态相反与双删风险。
// （历史 bug：早期用“算术 + 指针”白名单，漏了枚举与成员指针，move(enum) /
//  move(member ptr) 返回的 tag 无法被消费；本轮改为补集判据一并修复。）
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

// 条件类型（C++98 无 std::conditional；供 move_if_noexcept 的返回类型选择）。
template<bool _B, typename _A, typename _B2>
struct conditional { typedef _A type; };

template<typename _A, typename _B2>
struct conditional<false, _A, _B2> { typedef _B2 type; };

// 去掉顶层 cv 后的 tag 形态判定（move 的 const/volatile 降级入口要排除
// const tag<T> / const rvalue<T>，否则会与幂等重载争抢实参）。
template<typename T>
struct is_tag_form : is_tag_impl<typename remove_cv<T>::type> { };

// 类类型判定：__is_class 是编译器内建（GCC 4.4+/Clang/MSVC 19.x 均可用，
// 经 compiler.hpp 的 CXX14_COMPILER_HAS_BUILTIN_IS_CLASS 探测）；其它编译器退化为
// “一律按类处理”。
// 用途：swap 泛型重载只对类类型启用，避免与 std::swap 在标量/指针实参上二义。
#if CXX14_COMPILER_HAS_BUILTIN_IS_CLASS
template<typename T> struct is_class_type { enum { value = __is_class(T) ? 1 : 0 }; };
#else
template<typename T> struct is_class_type { enum { value = 1 }; };
#endif

// ---------------------------------------------------------------------------
// 对齐存储（对齐就地持有 T，替代“载体里放 T* 指向堆对象”）
// ---------------------------------------------------------------------------
// C++98 没有 alignof：三族后端经 compiler.hpp 的 CXX14_ALIGNOF 表达
// （GCC/Clang __alignof__，MSVC __alignof）；无该设施的编译器退化为 8。
// 对齐值映射到“对齐恰好为 N 的空结构体桶”，用 union 抬高存储的对齐。
// 注意：对齐属性的 N 必须是字面量 —— GCC 4.4 对依赖表达式形式的 N 直接报错，
// 故这里每个桶写死字面量（不用模板参数拼）；MSVC 的 __declspec(align) 同理。
#if CXX14_COMPILER_HAS_ALIGNOF && CXX14_COMPILER_HAS_ALIGNAS
# define CXX14_DETAIL_MOVE_ALIGNOF(T) CXX14_ALIGNOF(T)
#else
# define CXX14_DETAIL_MOVE_ALIGNOF(T) 8
#endif

#if CXX14_COMPILER_HAS_ALIGNOF && CXX14_COMPILER_HAS_ALIGNAS
/* 注意：i386 的 long double 只有 4 字节对齐（sizeof 12），不能用它当 16 档；
   必须显式 16 对齐，否则 aligned_buffer<A16> 在 32 位下错位。 */
struct CXX14_ALIGNAS(8) move_align8 { char _M_c; };
struct CXX14_ALIGNAS(16) move_align16 { char _M_c; };
struct CXX14_ALIGNAS(32) move_align32 { char _M_c; };
struct CXX14_ALIGNAS(64) move_align64 { char _M_c; };
struct CXX14_ALIGNAS(128) move_align128 { char _M_c; };
#endif

// 主模板故意**没有 type**：CXX14_ALIGNOF(T) 落在支持档之外（>128 或非 2 的幂）
// 时，实例化 aligned_buffer<T> 即编译错误，而不是静默按 16 对齐（UB）。
template< ::std::size_t _A>
struct align_holder { };
template<> struct align_holder<1> { typedef char type; };
template<> struct align_holder<2> { typedef short type; };
template<> struct align_holder<4> { typedef int type; };
#if CXX14_COMPILER_HAS_ALIGNOF && CXX14_COMPILER_HAS_ALIGNAS
template<> struct align_holder<8> { typedef move_align8 type; };
template<> struct align_holder<16> { typedef move_align16 type; };
#else
template<> struct align_holder<8> { typedef double type; };
template<> struct align_holder<16> { typedef long double type; };
#endif
#if CXX14_COMPILER_HAS_ALIGNOF && CXX14_COMPILER_HAS_ALIGNAS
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
	typename align_holder<CXX14_DETAIL_MOVE_ALIGNOF(T)>::type _M_align;
};

// ---------------------------------------------------------------------------
// “T 是否能由 tag<T> 直接初始化”检测（即 T 是否实现了 tag 移动构造）。
// 探测放在函数形参类型里：`sizeof(T(*(tag<T>*)0))` 是直接初始化表达式，
// 无效时触发替换失败（SFINAE），于是落到省略号重载。
// ---------------------------------------------------------------------------
template<typename T>
struct has_tag_ctor
{
#if CXX14_COMPILER_MSVC
	/* MSVC 19.51 的 SFINAE 在**形参类型**里对依赖类型构造表达式做 sizeof 探测
	   会误判为不可构造（同表达式放进 decltype/尾置返回类型则正确；GCC/Clang
	   两种写法等价）。MSVC 侧改用 trailing return type + decltype，语义相同：
	   表达式合法 -> 匹配 int 重载返回 yes_type；不合法 -> 替换失败落省略号。 */
	template<typename U>
	static auto test(int) -> decltype(U(*(tag<U>*)0), yes_type());

	template<typename U>
	static no_type test(...);
#else
	template<typename U>
	static yes_type test(char (*)[sizeof(U(*(tag<U>*)0))]);

	template<typename U>
	static no_type test(...);
#endif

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
		if (__p == 0)
		{
			// 空对象：允许工厂用 rvalue<T>(0) 表示“没有可交付对象”。消费端必须
			// 先 empty() 检查（与单次消费契约一致；修复前会解引用空指针）。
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
	{ return static_cast<T*>(static_cast<void*>(&_M_buf)); }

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
// ⑥⑦ 是本轮为对齐 C++14 std::move 的 const/volatile 实参能力新增的降级入口）：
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
// 用 enable_if 排除以下情况（各有对应入口或编译错误）：
//   * 平凡类型（走 ①，返回副本）；数组（走 ⑤，数组重载更特殊）；
//   * const 左值    —— 走 ⑥（返回 const T&，消费端拷贝）；
//   * volatile 对象 —— 走 ⑦（返回 volatile T&，无法被正常消费）；
//   * tag / 载体    —— 交给 ③/④ 幂等重载，避免 move(tag) 被推导成 tag<tag<T> >。
// 字面量/临时量（右值）连 T& 都绑不上，自然不会匹配。
template<typename T>
inline typename move_detail::enable_if<
	!move_detail::is_trivial_for_move<T>::value
	&& !move_detail::is_array<T>::value
	&& !move_detail::is_function<T>::value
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
template<typename T, ::std::size_t N>
inline T (&move(T (&x)[N]))[N] { return x; }

template<typename T, ::std::size_t N>
inline const T (&move(const T (&x)[N]))[N] { return x; }

template<typename T, ::std::size_t N>
inline volatile T (&move(volatile T (&x)[N]))[N] { return x; }

template<typename T, ::std::size_t N>
inline const volatile T (&move(const volatile T (&x)[N]))[N] { return x; }

// ⑥ const 左值降级：C++14 std::move(const T&) 返回 const T&&（可绑定到
// const 引用，也可被拷贝构造消费）；C++98 没有右值引用，这里等价地返回
// const T&：move 本身不窃取、不复制，真正消费时走拷贝构造。对 move-only
// 类型，消费点会因“私有拷贝构造 / 无 tag 形参匹配”而编译失败——与 C++11
// 消费 const 右值的失败面一致。
// 排除数组（走 ⑤ 的 const 数组重载）与已包装形态（走 ③/④ 幂等重载）。
template<typename T>
inline typename move_detail::enable_if<
	!move_detail::is_array<T>::value
	&& !move_detail::is_tag_form<T>::value
	&& move_detail::is_const<T>::value,
	const T&>::type
move(T& x)
{
	return x;
}

// ⑦ volatile 左值降级：C++14 std::move(volatile T&) 返回 volatile T&&；
// 本库返回 volatile T&（no-op）。volatile 对象的内容不允许被搬走，也无法
// 绑定到普通的 const T& 拷贝入口，因此该结果不能被正常消费——与 C++11
// 消费 volatile 右值的失败面一致（负向用例 neg_move_volatile_store 固化）。
template<typename T>
inline typename move_detail::enable_if<
	!move_detail::is_array<T>::value
	&& !move_detail::is_tag_form<T>::value
	&& move_detail::is_volatile<T>::value
	&& !move_detail::is_const<T>::value,
	volatile T&>::type
move(T& x)
{
	return x;
}

// ⑧ 函数左值：函数不能被“移动”，按引用原样返回（no-op）。C++14 std::move(f)
// 返回 Fn&&，但函数没有可搬走的对象状态；本库等价地返回 Fn&，使
// “把函数左值送进受限转发/取地址”这类写法保持可用。
// （历史 bug：修复前 move(f) 会掉进 ② 的 tag<Fn> 分支，而 tag<Fn> 的构造同时
//  匹配 tag(T&) 与 tag(T*)，在函数实参上二义 → 编译错误。）
template<typename T>
inline typename move_detail::enable_if<
	move_detail::is_function<T>::value, T&>::type
move(T& x)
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
// 与 C++14 的差异（B 边界）：
//   * 无 noexcept 运算符，只能人工申报；默认值对“违反不抛契约”的 tag 移动构造
//     会给出乐观结论（契约之外的行为不在保证范围）；
//   * 不探测“是否可拷贝”：C++98 无法可靠探测私有拷贝构造（Clang 上是硬错误，
//     参考工程《移动语义》5.8 已记录），故只用 nothrow_move 一条判据；
//   * nothrow_move = 1 的前提是 T 有 tag 移动构造；若对无 tag 入口的类型申报 1，
//     返回的 tag 只能被 rvalue<T> 载体 / 自定义消费者消费，T 自身构造不了。
namespace move_detail
{

template<bool _UseMove>
struct move_if_noexcept_impl;

template<>
struct move_if_noexcept_impl<true>
{
	template<typename T>
	static tag<T> apply(T& x) { return tag<T>(x); }
};

template<>
struct move_if_noexcept_impl<false>
{
	template<typename T>
	static const T& apply(T& x) { return x; }
};

} // namespace move_detail

template<typename T>
inline typename move_detail::conditional<
	move_traits<T>::nothrow_move, tag<T>, const T&>::type
move_if_noexcept(T& x)
{
	return move_detail::move_if_noexcept_impl<
		(move_traits<T>::nothrow_move != 0)>::apply(x);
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
template<typename T>
inline tag<T> fwd(const tag<T>& t)
{
	return tag<T>(t.get());
}

template<typename T>
inline tag<T> fwd(const rvalue<T>& r)
{
	return tag<T>(r.get());
}

template<typename P>
inline const P& fwd(const P& p)
{
	return p;
}

template<typename T>
inline tag<T> forward(const tag<T>& t)
{
	return fwd(t);
}

template<typename T>
inline tag<T> forward(const rvalue<T>& r)
{
	return fwd(r);
}

template<typename P>
inline const P& forward(const P& p)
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

template<bool _HasTagCtor>
struct swap_dispatch;

template<>
struct swap_dispatch<true>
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
struct swap_dispatch<false>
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
template<typename T>
inline void swap_one(T& a, T& b)
{
	if (&a != &b)
	{
		swap_dispatch<has_tag_ctor<T>::value>::apply(a, b);
	}
}

// 数组元素分派：元素仍是数组时继续递归（多维数组），否则按单个元素交换。
// C++14 std::swap 的数组重载正是逐层递归到最内层元素；修复前多维数组
// cxx14::swap 会把“元素类型 = 数组”送进三交换，数组不能拷贝初始化 → 编译错误。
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

// 泛型 swap：类类型且非 const/volatile（C++14 std::swap 对 const 对象同样
// 不参与重载 / 编译拒绝；这里用 enable_if 让它干净地“无匹配”）。
template<typename T>
inline typename move_detail::enable_if<
	move_detail::is_class_type<T>::value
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
// exchange：C++14 std::exchange 的两个入口
// ---------------------------------------------------------------------------
// 1) exchange(T& obj, const T& new_value)：
//    旧值以移动（move_traits<T>::nothrow_move 为假时拷贝）取出并返回，再拷贝
//    赋值新值。旧值的取出直接复用 move_if_noexcept 的分派。
//    要求 T 可拷贝（C++98 按值返回要求可访问拷贝构造）；move-only 类型用入口 2。
template<typename T>
inline T exchange(T& obj, const T& new_value)
{
	T old(cxx14::move_if_noexcept(obj));
	// 自交换保护：旧值取出后 obj 已是“有效但内容未指定”；若 new_value 就是
	// obj 自身，不再对它做自赋值（避免对移动后对象做未定义的自拷贝）。
	if (&obj != &new_value)
	{
		obj = new_value;
	}
	return old;
}

// 2) exchange(T& obj, const tag<T>& new_value)：
//    旧值就地搬进 rvalue<T> 载体（零拷贝，支持 move-only），新值经移动赋值进
//    obj。语义与 std::exchange 等价，旧值的交付形式改为载体（C++98 无法按值
//    返回 move-only 类型：返回语句要求可访问拷贝构造）。
//    自交换（new_value 即 obj 自身）时只把旧值搬进载体、不再赋值。
template<typename T>
inline rvalue<T> exchange(T& obj, const tag<T>& new_value)
{
	rvalue<T> old(cxx14::move(obj));
	if (&obj != &new_value.get())
	{
		obj = cxx14::move(new_value);
	}
	return old;
}

} // namespace cxx14

// 内部宏清理（F7）：CXX14_DETAIL_MOVE_ALIGNOF 仅在本头内展开。
#undef CXX14_DETAIL_MOVE_ALIGNOF

#endif // _CXX14_MOVE_H
