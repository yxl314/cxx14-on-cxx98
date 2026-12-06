// ===========================================================================
// ⑤ 类型萃取（<type_traits>）示例
//
// 依据：docs/cxx14差分-01-类型萃取.md（120 条目判定）与
//       docs/cxx14模拟-01-类型萃取.md（A/B/C/D 逐组判定）以及
//       <cxx14/type_traits/type_traits.hpp> 的头注释。
//
// 本域的教学重点：
//   * A 类（可等价模拟）：类别判定、类型变换、integral_constant、rank/extent、
//     enable_if/conditional/common_type 等 —— 纯模板，C++98 完全等价；
//   * B 类（有边界，依赖编译器内建）：可构造/可赋值/可析构 8 项、
//     trivial 族、nothrow 族、underlying_type、对齐设施 —— 有内建时精确，
//     无内建时退化为纯模板近似（可能误判，库在头注释逐项标注）；
//   * C 类（不可诚实模拟）：23 个 `_t` 别名模板（C++98 无 alias template）、
//     is_null_pointer（无 nullptr_t）、is_final（无 final 语义）—— **不提供**，
//     本例用 `X<T>::type` 的等价写法演示（依赖上下文才加 typename）；
//   * D 类（C++17 起废弃/移除）：is_pod / is_literal_type / result_of /
//     has_trivial_* 族 —— **不提供**，本例不调用（代码里也不出现）。
//
// 示例风格：把 trait 的观测值直接打印出来当"活文档"；B 类结果随编译器内建
// 能力不同而可能不同，注释说明差异即可，不在示例里做断言。
// ===========================================================================

#include "examples.hpp"

#include <cxx14/cxx14.hpp>

#include <cstdio>

namespace
{

// 打印 bool 值的可读形式。
const char *
yes(bool v)
{
  return v ? "是" : "否";
}

// 打印 "trait<实参> = 值" 一行，格式统一便于对照。
void
show(const char *expr, bool value)
{
  std::printf("  %-44s = %s\n", expr, yes(value));
}

// ---- 供 trait 观测的类型（全部是完整类型，满足 trait 对完整性的要求）----
struct Empty
{
};

union UnionType
{
  int i;
  double d;
};

enum Color
{
  RED = 3,
  GREEN = 4
};

struct PolymorphicBase
{
  virtual ~PolymorphicBase() {}
  virtual void run() {}
};

struct AbstractType
{
  virtual void run() = 0;
};

struct HasVirtualDtor
{
  virtual ~HasVirtualDtor() {}
};

struct Derived : PolymorphicBase
{
};

struct TrivialPod
{
  int a;
  double b;
};

struct NonTrivial
{
  NonTrivial() : a(0) {}
  int a;
};

struct OnlyIntCtor
{
  explicit OnlyIntCtor(int) {}
};

struct TwoArgCtor
{
  TwoArgCtor(int, int) {}
};

struct MemberHolder
{
  int value;
  int add(int x) const { return value + x; }
};

// ---- A 类：enable_if 的典型用法 -------------------------------------------
// C++98 没有 concepts/约束语法：用 enable_if 把函数模板限制为"只接受整型"。
// 实参不是整型时该重载从候选集消失（SFINAE），这是 C++14 也常用的写法。
template <typename T>
typename cxx14::enable_if<cxx14::is_integral<T>::value, T>::type
twice(T x)
{
  return x + x;
}

// ---- A 类：conditional 在编译期二选一 -------------------------------------
typedef cxx14::conditional<cxx14::is_integral<int>::value, int, double>::type
    integral_or_double;

// ---- A 类：common_type 求公共类型（支持 1~8 元定长，0 元形态不可表达）----
typedef cxx14::common_type<int, double>::type common_int_double;

// ---- B 类：underlying_type 依赖编译器内建 __underlying_type ----------------
// 头注释明确：无该内建的老编译器**不提供 type**（诚实失败，不伪造 int）。
// 因此这里用能力宏 CXX14_HAS_TT_UNDERLYING_TYPE 分支，而不是无条件使用。
#if defined(CXX14_HAS_TT_UNDERLYING_TYPE)
typedef cxx14::underlying_type<Color>::type color_underlying;
#endif

// ---- 编译期断言的使用演示（CXX14_STATIC_ASSERT 是文档化的公开宏）----------
// 这几条是"使用方式"演示：把 A 类语义钉在编译期，违反时直接编译失败。
// 断言不通过就没有可运行产物，因此示例本身不需要运行期检查。
CXX14_STATIC_ASSERT((cxx14::is_same<int, int>::value), tt_same);
CXX14_STATIC_ASSERT(
    (cxx14::is_same<cxx14::remove_const<const int>::type, int>::value),
    tt_remove_const);
CXX14_STATIC_ASSERT(
    (cxx14::is_same<cxx14::decay<int[3]>::type, int *>::value), tt_decay);
CXX14_STATIC_ASSERT((cxx14::is_base_of<PolymorphicBase, Derived>::value),
                    tt_base_of);

// ---------------------------------------------------------------------------
// 1. 类别判定（A 类，30 项中的代表）
//    演示什么：is_void/is_integral/is_floating_point/is_pointer/is_reference/
//               is_array/is_enum/is_union/is_class/is_function/is_member_pointer。
//    为什么：这些是纯模板偏特化，C++98 可完整等价实现，是其他 trait 的地基。
//    边界：C++11 新增的 is_null_pointer 属 C 类（C++98 无 nullptr_t），不提供。
// ---------------------------------------------------------------------------
void
demo_category_traits()
{
  std::printf("1. 类别判定（A 类：纯模板特化，语义与 C++14 等价）\n");
  show("is_void<void>", cxx14::is_void<void>::value);
  show("is_void<int>", cxx14::is_void<int>::value);
  show("is_integral<unsigned long>", cxx14::is_integral<unsigned long>::value);
  show("is_floating_point<float>", cxx14::is_floating_point<float>::value);
  show("is_pointer<int*>", cxx14::is_pointer<int *>::value);
  show("is_reference<const int&>", cxx14::is_reference<const int &>::value);
  show("is_array<int[3]>", cxx14::is_array<int[3]>::value);
  show("is_enum<Color>", cxx14::is_enum<Color>::value);
  show("is_union<UnionType>", cxx14::is_union<UnionType>::value);
  show("is_class<Empty>（union 为否）", cxx14::is_class<Empty>::value);
  show("is_class<UnionType>", cxx14::is_class<UnionType>::value);
  show("is_function<void()>", cxx14::is_function<void()>::value);
  show("is_member_pointer<int Empty::*>",
       cxx14::is_member_pointer<int Empty::*>::value);
  show("is_member_object_pointer<int MemberHolder::*>",
       cxx14::is_member_object_pointer<int MemberHolder::*>::value);
  show("is_member_function_pointer<int (MemberHolder::*)(int) const>",
       cxx14::is_member_function_pointer<
           int (MemberHolder::*)(int) const>::value);
}

// ---------------------------------------------------------------------------
// 2. 复合类别与类型属性（A 类）
//    演示什么：is_fundamental/is_arithmetic/is_scalar/is_object/is_compound、
//               is_const/is_volatile/is_signed/is_unsigned/is_same/is_base_of/
//               is_convertible/is_empty。
//    边界：is_convertible/is_base_of 的**访问检查不参与 SFINAE**（C++98 语言层
//          限制）：探测私有基类/私有拷贝构造会变成硬错误而不是 false，库用
//          负向测试固化；示例只用公有继承/公有转换这类合法实参。
// ---------------------------------------------------------------------------
void
demo_property_traits()
{
  std::printf("2. 复合类别与类型属性（A 类）\n");
  show("is_fundamental<int>", cxx14::is_fundamental<int>::value);
  show("is_arithmetic<double>", cxx14::is_arithmetic<double>::value);
  show("is_scalar<int*>", cxx14::is_scalar<int *>::value);
  show("is_object<Empty>", cxx14::is_object<Empty>::value);
  show("is_compound<Empty>", cxx14::is_compound<Empty>::value);
  show("is_const<const int>", cxx14::is_const<const int>::value);
  show("is_volatile<volatile int>", cxx14::is_volatile<volatile int>::value);
  show("is_signed<signed char>", cxx14::is_signed<signed char>::value);
  show("is_unsigned<unsigned short>",
       cxx14::is_unsigned<unsigned short>::value);
  show("is_same<Derived, PolymorphicBase>",
       cxx14::is_same<Derived, PolymorphicBase>::value);
  show("is_base_of<PolymorphicBase, Derived>",
       cxx14::is_base_of<PolymorphicBase, Derived>::value);
  show("is_convertible<Derived*, PolymorphicBase*>",
       cxx14::is_convertible<Derived *, PolymorphicBase *>::value);
  show("is_empty<Empty>", cxx14::is_empty<Empty>::value);

  // B 类说明：is_polymorphic/is_abstract/has_virtual_destructor 有内建时精确，
  // 无内建时按保守规则近似（宁可判 false，不把普通类型误判成多态/抽象）。
  // 这三个只展示观测值，注释说明边界即可。
  std::printf("  —— 以下 3 项属 B 类（无编译器内建时只能近似）：\n");
  show("is_polymorphic<PolymorphicBase>",
       cxx14::is_polymorphic<PolymorphicBase>::value);
  show("is_abstract<AbstractType>", cxx14::is_abstract<AbstractType>::value);
  show("has_virtual_destructor<HasVirtualDtor>",
       cxx14::has_virtual_destructor<HasVirtualDtor>::value);
}

// ---------------------------------------------------------------------------
// 3. 类型变换与编译期常量（A 类）
//    演示什么：remove_*/add_*/make_signed/make_unsigned/decay/conditional/
//               enable_if/common_type/rank/extent/alignment_of/aligned_storage、
//               integral_constant/true_type/false_type。
//    C 类对照：C++14 的 `_t` 别名模板（remove_const_t 等）**不提供**（C++98
//               没有 alias template）；等价写法是 `X<T>::type`：非依赖上下文
//               直接写类型名，模板内的依赖上下文才加 typename。本例即用这种
//               写法——这也是阅读老代码时最常需要的替换。
// ---------------------------------------------------------------------------
void
demo_transformations()
{
  std::printf("3. 类型变换、编译期常量与对齐设施（A 类 + B 类对齐）\n");

  // integral_constant/true_type/false_type。
  std::printf("  integral_constant<int, 7>::value      = %d\n",
              (int)cxx14::integral_constant<int, 7>::value);
  std::printf("  true_type::value / false_type::value  = %s / %s\n",
              yes(cxx14::true_type::value == true),
              yes(cxx14::false_type::value == true));

  // remove_*/add_*：C++98 的等价写法是 X<T>::type（没有 _t 别名；依赖上下文加 typename）。
  show("remove_const<const int>::type 与 int 同型",
       cxx14::is_same<cxx14::remove_const<const int>::type,
                      int>::value);
  show("remove_volatile<volatile int>::type 与 int 同型",
       cxx14::is_same<cxx14::remove_volatile<volatile int>::type,
                      int>::value);
  show("remove_cv<const volatile int>::type 与 int 同型",
       cxx14::is_same<cxx14::remove_cv<const volatile int>::type,
                      int>::value);
  show("remove_reference<int&>::type 与 int 同型",
       cxx14::is_same<cxx14::remove_reference<int &>::type,
                      int>::value);
  show("remove_pointer<int*>::type 与 int 同型",
       cxx14::is_same<cxx14::remove_pointer<int *>::type,
                      int>::value);
  show("remove_extent<int[2][3]>::type 与 int[3] 同型",
       cxx14::is_same<cxx14::remove_extent<int[2][3]>::type,
                      int[3]>::value);
  show("remove_all_extents<int[2][3]>::type 与 int 同型",
       cxx14::is_same<cxx14::remove_all_extents<int[2][3]>::type,
                      int>::value);
  show("add_const<int>::type 与 const int 同型",
       cxx14::is_same<cxx14::add_const<int>::type, const int>::value);
  show("add_lvalue_reference<int>::type 与 int& 同型",
       cxx14::is_same<cxx14::add_lvalue_reference<int>::type,
                      int &>::value);
  show("add_pointer<int>::type 与 int* 同型",
       cxx14::is_same<cxx14::add_pointer<int>::type, int *>::value);
  show("make_signed<unsigned int>::type 与 int 同型",
       cxx14::is_same<cxx14::make_signed<unsigned int>::type,
                      int>::value);
  show("make_unsigned<int>::type 与 unsigned int 同型",
       cxx14::is_same<cxx14::make_unsigned<int>::type,
                      unsigned int>::value);
  show("decay<const int&>::type 与 int 同型",
       cxx14::is_same<cxx14::decay<const int &>::type, int>::value);
  show("decay<int[3]>::type 与 int* 同型",
       cxx14::is_same<cxx14::decay<int[3]>::type, int *>::value);

  // conditional / enable_if / common_type：C++11 的"编译期 if / 约束 / 公共类型"。
  show("conditional<true, int, double>::type 与 int 同型",
       cxx14::is_same<integral_or_double, int>::value);
  std::printf("  enable_if 约束的模板函数 twice(21)     = %d\n", twice(21));
  show("common_type<int, double>::type 与 double 同型",
       cxx14::is_same<common_int_double, double>::value);

  // 数组维度 / 对齐设施（alignment_of/aligned_storage 属 B 类：依赖
  // __alignof__ 与 __attribute__((aligned))，跨编译器属性支持不一致）。
  std::printf("  rank<int> / rank<int[2][3]>           = %d / %d\n",
              (int)cxx14::rank<int>::value,
              (int)cxx14::rank<int[2][3]>::value);
  std::printf("  extent<int[2][3], 0> / <..., 1>       = %d / %d\n",
              (int)cxx14::extent<int[2][3], 0>::value,
              (int)cxx14::extent<int[2][3], 1>::value);
  std::printf("  alignment_of<double>::value           = %d\n",
              (int)cxx14::alignment_of<double>::value);
  std::printf("  sizeof(aligned_storage<16, 8>::type)  = %d（>= 16 即可用）\n",
              (int)sizeof(cxx14::aligned_storage<16, 8>::type));

#if defined(CXX14_HAS_TT_UNDERLYING_TYPE)
  // B 类：underlying_type 依赖 __underlying_type；无该内建时本类型不存在（诚实）。
  // 注意：枚举的底层类型由编译器按取值选择（这里全为非负值，可能是 unsigned
  // int 而不是 int），所以只演示"底层类型是整型"，不断言具体是哪个整型。
  show("underlying_type<Color>::type 是整型",
       cxx14::is_integral<color_underlying>::value);
#else
  std::printf("  underlying_type：本编译器无 __underlying_type，库诚实不提供 type\n");
#endif
}

// ---------------------------------------------------------------------------
// 4. 构造/赋值/析构 + trivial/nothrow 族（B 类：有边界的重点）
//    演示什么：is_default/copy/move_constructible、is_constructible（0~8 元
//               定长）、is_assignable、is_destructible、is_trivial、
//               is_trivially_copyable、is_standard_layout、
//               is_trivially_default_constructible、is_trivially_destructible、
//               is_nothrow_default_constructible。
//    为什么是 B 类：这些语义在 C++98 无法用模板完整表达（需要语言的
//               "平凡性/不抛性"元数据），必须依赖编译器内建；有内建时精确，
//               无内建时退回纯模板近似，可能误判（库选择"宁可假阴性，不返回
//               误导性 true"）。
//    边界：本例只打印观测值、不做断言 —— 同一段代码在 GCC 4.4（无现代内建）与
//               GCC 15/Clang 22（有内建）上可能得到不同的 B 类结果，这不是 bug。
//               另外 C++98 没有 noexcept 关键字：nothrow 族对"用户自定义构造/
//               析构"只能按 throw() 动态异常规范或内建判定，默认偏保守。
// ---------------------------------------------------------------------------
void
demo_bclass_traits()
{
  std::printf("4. 构造/赋值/析构 + trivial/nothrow 族（B 类：有边界）\n");
  std::printf("  本编译器能力宏（1=有内建精确判定，0=纯模板近似）：\n");
  std::printf("    CXX14_HAS_TT_CONSTRUCTIBLE         = %d\n",
#if defined(CXX14_HAS_TT_CONSTRUCTIBLE)
              1
#else
              0
#endif
  );
  std::printf("    CXX14_HAS_TT_TRIVIAL               = %d\n",
#if defined(CXX14_HAS_TT_TRIVIAL)
              1
#else
              0
#endif
  );
  std::printf("    CXX14_HAS_TT_NOTHROW_CONSTRUCTIBLE = %d\n",
#if defined(CXX14_HAS_TT_NOTHROW_CONSTRUCTIBLE)
              1
#else
              0
#endif
  );
  std::printf("    CXX14_HAS_TT_UNDERLYING_TYPE       = %d\n",
#if defined(CXX14_HAS_TT_UNDERLYING_TYPE)
              1
#else
              0
#endif
  );

  std::printf("  可构造/可赋值/可析构（8 项代表）：\n");
  show("is_default_constructible<NonTrivial>",
       cxx14::is_default_constructible<NonTrivial>::value);
  show("is_default_constructible<OnlyIntCtor>（只有 int 构造）",
       cxx14::is_default_constructible<OnlyIntCtor>::value);
  show("is_copy_constructible<TrivialPod>",
       cxx14::is_copy_constructible<TrivialPod>::value);
  show("is_move_constructible<int>（C++98：移动即拷贝）",
       cxx14::is_move_constructible<int>::value);
  show("is_constructible<TwoArgCtor, int, int>（0~8 元定长）",
       cxx14::is_constructible<TwoArgCtor, int, int>::value);
  show("is_assignable<int&, int>", cxx14::is_assignable<int &, int>::value);
  show("is_destructible<int>", cxx14::is_destructible<int>::value);

  std::printf("  trivial / standard_layout / nothrow 族：\n");
  show("is_trivial<TrivialPod>", cxx14::is_trivial<TrivialPod>::value);
  show("is_trivial<NonTrivial>（有用户构造）",
       cxx14::is_trivial<NonTrivial>::value);
  show("is_trivially_copyable<TrivialPod>",
       cxx14::is_trivially_copyable<TrivialPod>::value);
  show("is_standard_layout<TrivialPod>",
       cxx14::is_standard_layout<TrivialPod>::value);
  show("is_trivially_default_constructible<TrivialPod>",
       cxx14::is_trivially_default_constructible<TrivialPod>::value);
  show("is_trivially_destructible<TrivialPod>",
       cxx14::is_trivially_destructible<TrivialPod>::value);
  show("is_nothrow_default_constructible<NonTrivial>",
       cxx14::is_nothrow_default_constructible<NonTrivial>::value);

  // B 类近似的方向（头注释已声明）：无现代内建的编译器上，is_trivial/
  // is_standard_layout 等按 __has_trivial_*/__is_pod 近似，方向偏向假阴性
  //（把可判定的判 false），不会把非平凡类型误报为 true；因此依赖 B 类 trait
  // 分派的代码在 C++98 下应保证"返回 false 也安全"（例如走拷贝回退）。
  std::printf("  注：Nothrow 列为 %s（C++98 无 noexcept；用户构造无 throw() 时偏保守）。\n",
              yes(cxx14::is_nothrow_default_constructible<NonTrivial>::value));
}

// ---------------------------------------------------------------------------
// 5. 诚实边界汇总（C 类不提供 / D 类不模拟 / C++98 语言层差异）
//    "库没有什么"也是使用契约的一部分：
//    * C 类不提供：`_t` 别名模板、is_null_pointer、is_final、constexpr 求值承诺；
//    * D 类按废弃不模拟：is_pod、is_literal_type、result_of、has_trivial_* 族；
//    * C++98 语言层差异：is_rvalue_reference 恒 false（没有右值引用语法）、
//      add_rvalue_reference 与 add_lvalue_reference 同值。
// ---------------------------------------------------------------------------
void
demo_boundaries()
{
  std::printf("5. 诚实边界：C 类不提供 / D 类不模拟 / C++98 语言层差异\n");
  show("is_rvalue_reference<int&>（C++98 无右值引用）",
       cxx14::is_rvalue_reference<int &>::value);
  show("is_rvalue_reference<int>", cxx14::is_rvalue_reference<int>::value);
  std::printf("  C 类（不提供）：remove_const_t 等 23 个 _t 别名模板、"
              "is_null_pointer、is_final\n");
  std::printf("    等价写法：cxx14::remove_const<const int>::type"
              "（本示例第 3 节已用；模板依赖上下文才需要 typename）；\n");
  std::printf("    C++98 没有 alias template / nullptr_t / final 语法，"
              "伪造同名接口只会误导。\n");
  std::printf("  D 类（C++17 起废弃/移除，不模拟）：is_pod、is_literal_type、"
              "result_of、has_trivial_* 族。\n");
  std::printf("  C++98 语言层：无 constexpr 求值承诺"
              "（integral_constant 用 static const/枚举给编译期常量）。\n");
  std::printf("  结论：A 类可放心照 C++14 用；B 类结果要按编译器内建能力理解；"
              "C/D 类按上面的等价写法/替代方案处理。\n");
}

} // namespace

void
example_type_traits()
{
  demo_category_traits();
  demo_property_traits();
  demo_transformations();
  demo_bclass_traits();
  demo_boundaries();
  std::printf("⑤ 类型萃取示例结束（B 类观测值随编译器内建能力而不同，"
              "解释见第 4 节注释）。\n");
}
