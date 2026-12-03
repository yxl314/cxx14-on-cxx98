#ifndef CXX14_TESTS_UNIT_TYPE_TRAITS_ORACLE_CONTRACT_CASES_HPP
#define CXX14_TESTS_UNIT_TYPE_TRAITS_ORACLE_CONTRACT_CASES_HPP 1

/* ===========================================================================
 * type_traits 模块 · oracle 双标准差分共享用例表（task-46）
 *
 * 用途：同一张用例表在两侧独立求值，运行期比对——
 *   * 被测侧 <name>_test.cpp：-std=c++98 + <cxx14/type_traits/type_traits.hpp>
 *   * 参考侧 oracle/<name>_stdref.cpp：-std=c++14 + <type_traits>
 * 由 TT_ORACLE_USE_STD 切换命名空间（TT_ORACLE_NS）。本文件必须保持
 * **C++98 可编译语法**（被测 TU 是 C++98；禁止 C++11 及以上语法/库设施）。
 *
 * 用例分为两类：
 *   1. TT_ORACLE_EQUAL_CASES —— A 类契约：两侧 `::value` 必须逐项一致。
 *   2. TT_ORACLE_KNOWN_DIFF_CASES —— B 类已知方言差异：双向写死
 *      （std 侧期望 / C++98 侧期望 + 理由）；差异消失/扩散都会让测试 FAIL。
 *
 * 标准依据：C++14 [meta.type.synop]/[meta.unary]/[meta.rel]/[meta.transform]。
 * =========================================================================== */

#ifdef TT_ORACLE_USE_STD
# include <type_traits>
# define TT_ORACLE_NS std
#else
# include <cxx14/type_traits/type_traits.hpp>
# define TT_ORACLE_NS cxx14
#endif

/* 共享类型表：纯 C++98 语法（两侧 TU 各自编译，不跨 TU 共享类型身份）。 */
namespace tt_oracle_types
{
struct empty { };
struct one_char { char c; };
struct pod2 { int a; double b; };
struct noncopy
{
	noncopy() { }
 private:
	noncopy(const noncopy &);
	noncopy &operator=(const noncopy &);
};
struct polymorphic { virtual ~polymorphic() { } };
struct polymorphic2 { virtual void f() { } };
struct abstract { virtual void f() = 0; };
struct abstract_derived : abstract { };
struct has_vdtor { virtual ~has_vdtor() throw() { } };
struct derived_pub : empty { };
struct derived_poly : polymorphic { };
struct private_derived : private empty { };
struct const_member { const int c; const_member() : c(0) { } };
struct ref_member { int &r; ref_member(int &x) : r(x) { } };
struct private_dtor { private: ~private_dtor(); public: private_dtor() { } };
struct throw_dtor { ~throw_dtor() throw() { } };
struct user_ctor { user_ctor(int) { } };
struct nonpod { nonpod() { } int a; };
union tt_union { int i; char c; };
enum plain_enum { pe_zero, pe_one };
enum neg_enum { ne_a = -3, ne_b = 5 };
enum big_enum { be_a = 0x7fffffff };
class incomplete;
typedef void fn0();
typedef int fn1(int);
typedef int fn9(int, int, int, int, int, int, int, int, int);
typedef void (*fnptr0)();
typedef int (*fnptr9)(int, int, int, int, int, int, int, int, int);
typedef void (&fnref)();
typedef int (*arrptr3)[3];
typedef int (&arrref3)[3];
typedef int tt_oracle_types::empty::*mem_obj;
typedef void (tt_oracle_types::polymorphic::*mem_fn)();
typedef int tt_oracle_types::empty::*const c_mem_obj;
} /* namespace tt_oracle_types */

struct tt_oracle_case
{
	const char *name;
	int value;
};

/* B 类已知方言差异：actual 由本文件表达式在各自命名空间求值后填入。 */
struct tt_oracle_known_diff_case
{
	const char *name;
	int actual;      /* 本侧求值结果 */
	int std_value;   /* C++14 std 侧期望值 */
	int cxx98_value; /* C++98 cxx14 侧期望值 */
	const char *reason;
};

/* 用例表本体：oracle_contract_equal.inc / oracle_contract_known_diff.inc，
 * 由两侧 TU 在数组初始化列表里 #include（每条独立一行，避免传统预处理器的
 * 超长宏定义限制；MSVC /W4 实测必需）。 */

/* 各侧把宏展开成数组：条目结构 { 名字, 本侧实际值[, std 期望, cxx98 期望, 理由] }。 */
#define TT_ORACLE_EQUAL_ENTRY(name, expr) { #name, (int)(expr) },
#define TT_ORACLE_KNOWN_DIFF_ENTRY(name, expr, sv, cv, reason) \
	{ #name, (int)(expr), (int)(sv), (int)(cv), reason },

extern "C" {
const struct tt_oracle_case *tt_oracle_std_cases(void);
int tt_oracle_std_count(void);
const struct tt_oracle_known_diff_case *tt_oracle_std_known_diffs(void);
int tt_oracle_std_known_diff_count(void);
}

#endif /* CXX14_TESTS_UNIT_TYPE_TRAITS_ORACLE_CONTRACT_CASES_HPP */
