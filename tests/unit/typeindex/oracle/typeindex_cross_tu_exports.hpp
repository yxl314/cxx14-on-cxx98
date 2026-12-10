#ifndef CXX14_TESTS_UNIT_TYPEINDEX_CROSS_TU_EXPORTS_HPP
#define CXX14_TESTS_UNIT_TYPEINDEX_CROSS_TU_EXPORTS_HPP 1

/* ===========================================================================
 * typeindex 模块 · 跨 TU 测试导出接口（两侧 TU 共享声明）。
 *
 * 参考/第二 TU：oracle/typeindex_cross_tu_stdref.cpp（-std=c++14 编译，只允许
 * 标准库头与 oracle/ 资产）。它导出若干 `std::type_info*`（外部链接类型来自
 * oracle/typeindex_shared_types.hpp）以及 std 侧不变量结论。
 *
 * 被测 TU：typeindex_cross_tu_test.cpp（-std=c++98 + <cxx14/typeindex>）用这些
 * 来自**另一个 TU** 的 type_info 验证：
 *   ① 外部链接类型 -> 跨 TU 类型身份相等、name 一致；
 *   ② cxx14::type_index/hash/hash_code 跨 TU 一致（同类型必须同 hash）；
 *   ③ 内部链接类型/函数局部类 -> 宿主 ABI 决定的 B 类边界，cxx14 行为必须与
 *      宿主 std::type_info 的相等性完全一致（动态对拍，不硬编码某平台结果）。
 * 只使用 extern "C" + 指针/基本类型返回值，避免跨标准 ABI 差异。
 * =========================================================================== */

#include <cstddef>
#include <typeinfo>

extern "C" {

/* 共享类型表（外部链接）在不同 TU 中的 type_info。 */
const std::type_info *ti_ct_alpha_ti(void);
const std::type_info *ti_ct_beta_ti(void);
const std::type_info *ti_ct_gamma_ti(void);
const std::type_info *ti_ct_int_ti(void);

/* 内部链接类型（stdref TU 匿名命名空间）与函数局部类的 type_info。 */
const std::type_info *ti_ct_hidden_ti(void);
const std::type_info *ti_ct_local_class_ti(void);

/* stdref TU 内 typeid(alpha).name()。 */
const char *ti_ct_alpha_name(void);

/* std 侧不变量（参考实现自检，均为 1）： */
std::size_t ti_ct_std_hash_alpha(void);          /* std::hash<type_index> 值 */
std::size_t ti_ct_std_typeinfo_hash_alpha(void);  /* type_info::hash_code 值 */
int ti_ct_std_type_index_hash_matches(void);      /* hash<type_index> == hash_code */
int ti_ct_std_name_matches_typeinfo(void);        /* type_index::name() == typeid().name() */

} /* extern "C" */

#endif /* CXX14_TESTS_UNIT_TYPEINDEX_CROSS_TU_EXPORTS_HPP */
