/* variadic_bug_cv_queries_test.cpp —— BUG-2 回归：查询算法对 cv 限定
   类型表的转发要“四个查询一致”。

   背景（缺陷）
     typelist.hpp 文件头写着“tuple_size / tuple_element / contains /
     index_of（均含 cv 限定类型表的转发）”，但实现只给 tuple_size /
     tuple_element 写了 const/volatile/const volatile 偏特化；
     contains<const typelist<...>, T> / index_of<const typelist<...>, T>
     落到不完整的主模板，编译报“incomplete type / implicit instantiation
     of undefined template”，与文档承诺矛盾。

   修复
     为 contains / index_of 补三种 cv 偏特化（转发到无限定版本）。
     本用例把四个查询在 8 种元素（值/const/volatile/引用/数组/函数/
     成员指针/已带 cv）上的 cv 列表结果做交叉断言。 */

#include <gtest/gtest.h>
#include <cxx14/cxx14.hpp>

#define SA(id, expr) typedef char cxx14_bug_sa_##id[(expr) ? 1 : -1]

struct Mem
{
  int m;
};

typedef CXX14_TYPELIST_8(int,
                         const int,
                         volatile char,
                         int &,
                         int[2],
                         void(int, int),
                         int Mem::*,
                         const volatile double) cv_mix8;

/* 四个查询：const / volatile / const volatile 三种列表都要有转发。 */
SA(cv_size_c, (cxx14::tuple_size<const cv_mix8>::value == 8));
SA(cv_size_v, (cxx14::tuple_size<volatile cv_mix8>::value == 8));
SA(cv_size_cv, (cxx14::tuple_size<const volatile cv_mix8>::value == 8));

SA(cv_contains_c, (cxx14::contains<const cv_mix8, int &>::value));
SA(cv_contains_v, (cxx14::contains<volatile cv_mix8, int Mem::*>::value));
SA(cv_contains_cv,
   (cxx14::contains<const volatile cv_mix8, const volatile double>::value));
SA(cv_contains_miss, (!cxx14::contains<const cv_mix8, long>::value));

SA(cv_index_c, (cxx14::index_of<const cv_mix8, int &>::value == 3));
SA(cv_index_v, (cxx14::index_of<volatile cv_mix8, int Mem::*>::value == 6));
SA(cv_index_cv,
   (cxx14::index_of<const volatile cv_mix8, const volatile double>::value
    == 7));
SA(cv_index_miss, (cxx14::index_of<const cv_mix8, long>::value == 8));
SA(cv_index_npos, (cxx14::index_of<const cv_mix8, long>::npos == 8));

/* cv 列表的元素类型：顶层 cv 叠加，但引用/函数元素不叠加非法 cv。 */
SA(cv_elem0,
   (cxx14::detail::same<cxx14::tuple_element<0, const cv_mix8>::type,
                        const int>::value));
SA(cv_elem2,
   (cxx14::detail::same<cxx14::tuple_element<2, volatile cv_mix8>::type,
                        volatile char>::value));
SA(cv_elem7,
   (cxx14::detail::same<cxx14::tuple_element<7, const volatile cv_mix8>::type,
                        const volatile double>::value));
/* 引用元素：给引用类型加 cv 只作用在 typedef 层，结果仍是 int&（标准
   add_const<int&> 语义；C++98 里通过 typedef 引入的 cv 被忽略）。 */
SA(cv_elem_ref,
   (cxx14::detail::same<cxx14::tuple_element<3, const cv_mix8>::type,
                        int &>::value));
/* 函数类型元素：函数类型不能 cv 限定，转发后仍是函数类型。 */
SA(cv_elem_fn,
   (cxx14::detail::same<cxx14::tuple_element<5, const cv_mix8>::type,
                        void(int, int)>::value));
/* 成员指针元素：const 列表给“成员指针本身 const”（顶层 const）。 */
SA(cv_elem_mp,
   (cxx14::detail::same<cxx14::tuple_element<6, const cv_mix8>::type,
                        int Mem::*const>::value));
/* 数组元素：const 列表给元素 const 的数组。 */
SA(cv_elem_arr,
   (cxx14::detail::same<cxx14::tuple_element<4, const cv_mix8>::type,
                        const int[2]>::value));

/* 元素本身已带 cv：不得叠加出重复/非法 cv。 */
typedef CXX14_TYPELIST_2(const int, volatile char) already_cv;
SA(already_const,
   (cxx14::detail::same<cxx14::tuple_element<0, const already_cv>::type,
                        const int>::value));
SA(already_volatile,
   (cxx14::detail::same<cxx14::tuple_element<1, const already_cv>::type,
                        const volatile char>::value));


TEST(VariadicBugCvQueries, main_cases)
{
  /* 本文件全部断言在编译期（文件作用域 SA/static_assert 宏）；运行期只用 gtest 标记通过。 */
  SUCCEED();
}

