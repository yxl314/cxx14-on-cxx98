/* variadic_bug_index_of_contract_test.cpp —— BUG-1 回归：index_of 的
   命中即止契约与 npos 的延迟实例化。

   背景（缺陷）
     index_of 的特化原先继承 detail::index_of_npos<TL> 基座，基座的
     `static const size_t npos = tuple_size<TL>::value` 在类实例化时就会
     把 tuple_size 整表展开（至少 Clang 如此，GCC 只是碰巧延迟）。后果：
     ① 命中在表头的 index_of 也要 O(N) 实例化，与文件文档“命中即止 O(K)”
        矛盾；② 深表上会因 tuple_size 递归把 -ftemplate-depth 打爆
        （Clang 实测：120 元素表、depth=64 时 contains 能过、index_of 失败）。

   修复
     npos 改为“类内只声明、类外定义”，只有真正读 npos 时才实例化
     tuple_size；value 完全惰性。

   本用例的判据
     构造一个“尾部不是 typelist”的畸形表：若 index_of 仍惰性，表头命中
     只应该看 head，不应触碰 tuple_size（它会去展开畸形尾部而编译失败）。
     因此“能编译 + value==0”直接证明 npos 没有被提前实例化。
     另用 64 元素深表覆盖深度方向。 */

#include <gtest/gtest.h>
#include <cxx14/cxx14.hpp>

#define SA(id, expr) typedef char cxx14_bug_sa_##id[(expr) ? 1 : -1]

/* 尾部不是 typelist/null_type 的畸形表：任何 tuple_size/contains 全表遍历
   都会在它上面硬错误。 */
struct malformed_tail
{
};

typedef cxx14::typelist<int, malformed_tail> malformed_head_list;

/* 若 npos 被提前实例化（旧实现），这一行会因 tuple_size<malformed_tail>
   不完整而编译失败；修复后只读 head，直接得 0。 */
SA(index_of_lazy_head, (cxx14::index_of<malformed_head_list, int>::value == 0));
SA(contains_lazy_head, (cxx14::contains<malformed_head_list, int>::value));

/* 深表：8 个 8 元表 concat 成 64 元；覆盖 tuple_size/index_of/contains/
   reverse 在中等深度上的正确性（旧实现 index_of 会展开 64 层 tuple_size）。 */
typedef CXX14_TYPELIST_8(
  int, char, double, long, short, unsigned, float, bool) block8;
typedef CXX14_TYPELIST_8(
  int, char, double, long, short, unsigned, float, bool) block8b;
typedef cxx14::concat<block8, block8b>::type list16;
typedef cxx14::concat<list16, list16>::type list32;
typedef cxx14::concat<list32, list32>::type list64;

SA(deep_size, (cxx14::tuple_size<list64>::value == 64));
SA(deep_head, (cxx14::index_of<list64, int>::value == 0));
SA(deep_miss, (cxx14::index_of<list64, malformed_tail>::value == 64));
SA(deep_miss_npos, (cxx14::index_of<list64, malformed_tail>::npos == 64));
SA(deep_contains, (cxx14::contains<list64, unsigned>::value));
SA(deep_element,
   (cxx14::detail::same<cxx14::tuple_element<7, list64>::type, bool>::value));
SA(deep_reverse_size,
   (cxx14::tuple_size<cxx14::detail::reverse<list64>::type>::value == 64));

/* 重复元素：index_of 取第一次出现；miss 时 value == npos == 表长。 */
typedef CXX14_TYPELIST_4(char, int, int, double) dup4;
SA(dup_first, (cxx14::index_of<dup4, int>::value == 1));
SA(dup_npos_miss, (cxx14::index_of<dup4, long>::value == 4));
SA(dup_npos_member, (cxx14::index_of<dup4, long>::npos == 4));
SA(dup_equal,
   (cxx14::index_of<dup4, long>::value == cxx14::index_of<dup4, long>::npos));

/* 首/末/不存在三态。 */
SA(first_elem, (cxx14::index_of<dup4, char>::value == 0));
SA(last_elem, (cxx14::index_of<dup4, double>::value == 3));
SA(empty_miss, (cxx14::index_of<cxx14::null_type, int>::value == 0));
SA(empty_miss_npos, (cxx14::index_of<cxx14::null_type, int>::npos == 0));


TEST(VariadicBugIndexOfContract, main_cases)
{
  /* 本文件全部断言在编译期（文件作用域 SA/static_assert 宏）；运行期只用 gtest 标记通过。 */
  SUCCEED();
}

