#ifndef CXX14_TESTS_UNIT_TYPEINDEX_ORACLE_CASES_HPP
#define CXX14_TESTS_UNIT_TYPEINDEX_ORACLE_CASES_HPP 1

/* typeindex 双标准 oracle 差分共享用例表：同一张用例表在被测侧（-std=c++98 +
 * cxx14/typeindex）与参考侧（-std=c++14 + <typeindex>）独立求值、运行期逐项比对。
 * 口径：只对拍标准不变量/等价关系/name 稳定性/hash 与 hash_code 的关系，不比较
 * hash_code 具体数值（跨实现不承诺：cxx14 用 name() 字节哈希）。本文件必须保持
 * C++98 可编译语法。 */

#ifdef TI_ORACLE_USE_STD
# include <typeindex>
# define TI_ORACLE_NS std
#else
# include <cxx14/typeindex/typeindex.hpp>
# define TI_ORACLE_NS cxx14
#endif

#include <cstddef>
#include <cstring>
#include <typeinfo>

#include "typeindex_shared_types.hpp"

/* 一条用例：名字 + 求值结果（int 化）。 */
struct TI_ORACLE_CASE
{
	const char *name;
	int value;
};

/* type_index 构造与 hash 函子（两侧同一个表达式的展开）。 */
#define TI_ORACLE_TI(T) (TI_ORACLE_NS::type_index(typeid(T)))
#define TI_ORACLE_HASH(T)                                                    \
	(TI_ORACLE_NS::hash<TI_ORACLE_NS::type_index>()(TI_ORACLE_TI(T)))

/* 等值/序/hash/name 的标准不变量。两侧都必须得到相同 int 值。 */
#define TI_ORACLE_EQUAL_CASES(X)                                             \
	X(ti_eq_self_alpha,                                                    \
	  (TI_ORACLE_TI(ti_shared::alpha) == TI_ORACLE_TI(ti_shared::alpha)))   \
	X(ti_ne_self_alpha,                                                    \
	  (TI_ORACLE_TI(ti_shared::alpha) != TI_ORACLE_TI(ti_shared::alpha)))   \
	X(ti_eq_alpha_beta,                                                    \
	  (TI_ORACLE_TI(ti_shared::alpha) == TI_ORACLE_TI(ti_shared::beta)))    \
	X(ti_ne_alpha_beta,                                                    \
	  (TI_ORACLE_TI(ti_shared::alpha) != TI_ORACLE_TI(ti_shared::beta)))    \
	X(ti_lt_self_alpha,                                                    \
	  (TI_ORACLE_TI(ti_shared::alpha) < TI_ORACLE_TI(ti_shared::alpha)))    \
	X(ti_le_self_alpha,                                                    \
	  (TI_ORACLE_TI(ti_shared::alpha) <= TI_ORACLE_TI(ti_shared::alpha)))   \
	X(ti_gt_self_alpha,                                                    \
	  (TI_ORACLE_TI(ti_shared::alpha) > TI_ORACLE_TI(ti_shared::alpha)))    \
	X(ti_ge_self_alpha,                                                    \
	  (TI_ORACLE_TI(ti_shared::alpha) >= TI_ORACLE_TI(ti_shared::alpha)))   \
	X(ti_gt_is_reversed_lt,                                                \
	  ((TI_ORACLE_TI(ti_shared::alpha) < TI_ORACLE_TI(ti_shared::beta)) ==  \
	   (TI_ORACLE_TI(ti_shared::beta) > TI_ORACLE_TI(ti_shared::alpha))))   \
	X(ti_le_is_not_reversed_lt,                                            \
	  ((TI_ORACLE_TI(ti_shared::alpha) <= TI_ORACLE_TI(ti_shared::beta)) == \
	   (!(TI_ORACLE_TI(ti_shared::beta) < TI_ORACLE_TI(ti_shared::alpha))))) \
	X(ti_ge_is_not_lt,                                                     \
	  ((TI_ORACLE_TI(ti_shared::alpha) >= TI_ORACLE_TI(ti_shared::beta)) == \
	   (!(TI_ORACLE_TI(ti_shared::alpha) < TI_ORACLE_TI(ti_shared::beta))))) \
	X(ti_eq_is_not_ne,                                                     \
	  ((TI_ORACLE_TI(ti_shared::alpha) == TI_ORACLE_TI(ti_shared::beta)) == \
	   (!(TI_ORACLE_TI(ti_shared::alpha) != TI_ORACLE_TI(ti_shared::beta))))) \
	X(ti_exactly_one_of_lt_eq_gt,                                          \
	  ((int)(TI_ORACLE_TI(ti_shared::alpha) < TI_ORACLE_TI(ti_shared::beta)) + \
	   (int)(TI_ORACLE_TI(ti_shared::alpha) == TI_ORACLE_TI(ti_shared::beta)) + \
	   (int)(TI_ORACLE_TI(ti_shared::alpha) > TI_ORACLE_TI(ti_shared::beta)))) \
	X(ti_transitive_alpha_beta_int,                                        \
	  ((!((TI_ORACLE_TI(ti_shared::alpha) < TI_ORACLE_TI(ti_shared::beta)) && \
	      (TI_ORACLE_TI(ti_shared::beta) < TI_ORACLE_TI(int)))) ||         \
	   (TI_ORACLE_TI(ti_shared::alpha) < TI_ORACLE_TI(int))))              \
	X(ti_eq_matches_host_typeinfo,                                         \
	  ((TI_ORACLE_TI(ti_shared::alpha) == TI_ORACLE_TI(ti_shared::beta)) == \
	   (typeid(ti_shared::alpha) == typeid(ti_shared::beta))))             \
	X(ti_lt_matches_host_before,                                           \
	  ((TI_ORACLE_TI(ti_shared::alpha) < TI_ORACLE_TI(ti_shared::beta)) ==  \
	   typeid(ti_shared::alpha).before(typeid(ti_shared::beta))))          \
	X(ti_le_matches_host_before,                                           \
	  ((TI_ORACLE_TI(ti_shared::alpha) <= TI_ORACLE_TI(ti_shared::beta)) == \
	   (!typeid(ti_shared::beta).before(typeid(ti_shared::alpha)))))       \
	X(ti_name_nonempty,                                                    \
	  (std::strlen(TI_ORACLE_TI(ti_shared::alpha).name()) > 0))            \
	X(ti_name_equals_typeid_name,                                          \
	  (std::strcmp(TI_ORACLE_TI(ti_shared::alpha).name(),                  \
	               typeid(ti_shared::alpha).name()) == 0))                 \
	X(ti_name_stable_across_objects,                                       \
	  (std::strcmp(TI_ORACLE_TI(ti_shared::alpha).name(),                  \
	               TI_ORACLE_TI(ti_shared::alpha).name()) == 0))           \
	X(ti_hash_eq_hash_code,                                                \
	  (TI_ORACLE_HASH(ti_shared::alpha) ==                                 \
	   TI_ORACLE_TI(ti_shared::alpha).hash_code()))                        \
	X(ti_hash_same_type_same_value,                                        \
	  (TI_ORACLE_HASH(ti_shared::alpha) == TI_ORACLE_HASH(ti_shared::alpha))) \
	X(ti_hash_code_same_type_same_value,                                   \
	  (TI_ORACLE_TI(ti_shared::alpha).hash_code() ==                       \
	   TI_ORACLE_TI(ti_shared::alpha).hash_code()))                        \
	X(ti_hash_eq_implies_same_hash,                                        \
	  ((TI_ORACLE_TI(ti_shared::alpha) == TI_ORACLE_TI(ti_shared::alpha))  \
	     ? (TI_ORACLE_HASH(ti_shared::alpha) == TI_ORACLE_HASH(ti_shared::alpha)) \
	     : 1))                                                             \
	X(ti_union_and_enum_usable,                                            \
	  ((TI_ORACLE_TI(ti_shared::number_union) !=                            \
	    TI_ORACLE_TI(ti_shared::color)) &&                                 \
	   (TI_ORACLE_TI(ti_shared::number_union) ==                           \
	    TI_ORACLE_TI(ti_shared::number_union))))                           \
	X(ti_abstract_type_usable,                                             \
	  (std::strlen(TI_ORACLE_TI(ti_shared::abstract_base).name()) > 0))    \
	X(ti_derived_differs_from_base,                                        \
	  (TI_ORACLE_TI(ti_shared::gamma) != TI_ORACLE_TI(ti_shared::alpha)))   \
	X(ti_derived_usable,                                                   \
	  (TI_ORACLE_TI(ti_shared::gamma) == TI_ORACLE_TI(ti_shared::gamma)))

/* 参考侧导出接口（stdref TU 定义、被测 TU 消费）。 */
extern "C" const TI_ORACLE_CASE *ti_oracle_std_cases(void);
extern "C" int ti_oracle_std_count(void);

#endif /* CXX14_TESTS_UNIT_TYPEINDEX_ORACLE_CASES_HPP */
