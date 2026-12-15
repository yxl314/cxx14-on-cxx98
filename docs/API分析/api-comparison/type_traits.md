# `type_traits` —— 1.0.6 API 对照表（A/B/C/D）

> 1.0.6「每模块 API 对照表」· 模块 `type_traits` · 基线 1.0.5（分支 `feat/106-docs-meta`）。
> **数字口径**：1.0.5 冻结口径 **A 1482 / B 1570 / C 297 / D 652 = 4001 行**（1.0.3 分类 CSV 逐行 + 1.0.5 `b-actions` 10 行 B→A 升级；本模块无升级）。
> **输入**：分类 [`classification/meta-extensions.csv`](../api-surface/classification/meta-extensions.csv)、1.0.5 处置 [`b-actions/meta-extensions.csv`](../api-surface/b-actions/meta-extensions.csv) / [`.md`](../api-surface/b-actions/meta-extensions.md)、差量 [`diff/differences.csv`](../api-surface/diff/differences.csv) / [summary](../api-surface/diff/summary.md)、参考/目标面 [`reference/type_traits.md`](../api-surface/reference/type_traits.md) / [`target/type_traits.md`](../api-surface/target/type_traits.md)、契约 [`../../test-contract/type_traits.md`](../../test-contract/type_traits.md)、1.0.5 口径报告 [`classification-1.0.5.md`](../api-surface/classification-1.0.5.md)。
> **两套账说明**：契约 §1 行数（本模块 123 行 = A53/B36/C28/D6，含 C++17 不提供项）与**差异行数**（GCC6.4 C++14 参考面 vs 目标面逐声明差量，本篇 A/B/C/D = 123/77/25/26）是两套账，映射见 §6。

## 1. 范围与公开头

| 项 | 内容 |
|---|---|
| 模块 / 公开头 | `type_traits`；唯一公开头 [`include/cxx14/type_traits/type_traits.hpp`](../../../include/cxx14/type_traits/type_traits.hpp)（4865 行）；聚合头 `<cxx14/type_traits/type_traits.hpp>` |
| 标准头 / 条款 | `<type_traits>`：C++14 [meta] 族 —— [meta.help]、[meta.unary.cat]、[meta.unary.comp]、[meta.unary.prop]、[meta.rel]、[meta.trans.cv/ref/sign/arr/ptr/other]、[meta.enable]；[declval] |
| 参考面 | GCC 6.4 `<type_traits>`（`third_party/gcc-6.4/include/c++/6/type_traits` 等） |
| 模块性质 | **纯编译期模板头**：不生成运行时行为；唯一允许出现「标准版本分支」的模块（`detail/platform/compiler/type_traits_language.hpp`，platform_guard R5 `tt_language` owner zone） |
| 测试 / 负向 | `tests/unit/type_traits/`（11 TU / 74 TEST）、`tests/regression/type_traits/`（2 TU / 8 TEST）、`tests/cxx14/`（8 TU 标准模式对拍）、`tests/negative/type_traits/`（46 条） |
| 1.0.5 计数 | **A 123 / B 77 / C 25 / D 26 = 251**；C++98 inherited 0 / C++14 delta 251 |

## 2. A/B/C/D 对照表（1.0.5 口径，共 251 行）

### 2.1 A —— 语义等价（123 行，全部「无源码动作」）

| 标准条款（族） | 行数 | 目标状态 | 边界 | 证据 / 契约锚点 |
|---|---:|---|---|---|
| [meta.unary.cat] 类别判定族（is_void/integral/floating_point/array/pointer/enum/union/class/function/member_pointer…） | 22 | 已提供等价 | 无（纯模板；`is_rvalue_reference` 在 C++98 档恒 false 属标准模式分支，见 §4） | 契约 §1 `A01`–`A15`；`unit/type_traits/category_test.cpp` |
| [meta.trans.cv] cv 变换族 | 15 | 已提供等价 | 无（偏特化/`::type` 表示差异） | 契约 `A32`–`A37`；`unit/type_traits/transform_cv_ref_test.cpp` |
| [meta.trans.ref] 引用变换族 | 15 | 已提供等价 | 无（`add_lvalue_reference` 载体展开；`add_rvalue_reference` 另属 B34） | 契约 `A38`–`A39`；`unit/type_traits/transform_cv_ref_test.cpp` |
| [meta.unary.prop] 属性判定族（is_const/volatile/empty/signed/unsigned/has_virtual_destructor…） | 14 | 已提供等价 | 无 | 契约 `A21`–`A26`；`unit/type_traits/composite_property_test.cpp` |
| [meta.trans.sign] `make_signed`/`make_unsigned` 偏特化载体 | 12 | 已提供等价 | 偏特化/配对噪声属表示差异 | 契约 `A42`–`A43`；`unit/type_traits/transform_ptr_sign_arr_test.cpp` |
| [meta.trans.ptr] 指针变换族（remove/add_pointer） | 11 | 已提供等价 | 表示差异 | 契约 `A40`–`A41`；`unit/type_traits/transform_ptr_sign_arr_test.cpp` |
| [meta.trans.other] conditional/enable_if/decay/common_type::type | 10 | 已提供等价 | 无 | 契约 `A46`–`A49`；`unit/type_traits/transform_other_test.cpp` |
| [meta.trans.arr] 数组变换族（extent/rank/remove_extent/remove_all_extents/is_array） | 6 | 已提供等价 | 无 | 契约 `A44`–`A45`、`A50`–`A51`；`unit/type_traits/transform_ptr_sign_arr_test.cpp` |
| [meta.unary.comp] 复合类别判定族 | 5 | 已提供等价 | 无 | 契约 `A16`–`A20`；`unit/type_traits/composite_property_test.cpp` |
| [meta.help] `integral_constant`/`true_type`/`false_type`/类外 `value` 定义 | 5 | 已提供等价 | C++98 档无 constexpr 成员（`integral_constant` constexpr 形态另属 B 组，3 行） | 契约 `A29`–`A31`；`unit/type_traits/constant_test.cpp` |
| [meta.rel] `is_same`/`is_base_of` | 3 | 已提供等价 | 无 | 契约 `A27`–`A28`；`unit/type_traits/composite_property_test.cpp` |
| [utility.swap] 数组版 `swap`（由 move 模块提供） | 2 | 已提供等价 | 跨模块实体（reference 记在 type_traits、target 在 move） | 契约 `A53`；`unit/move/swap_test.cpp` |
| [cstdint.syn] `uint_least16_t/32_t`（由 cstdint 模块提供） | 2 | 已提供等价 | 跨模块归属 | 契约 §2.1 #15；`cxx14.md §1#18` |
| [declval] | 1 | 已提供等价 | C++98 以 tag/左值引用近似（C++14 标准模式精确分支） | 契约 `A52` |

- A 行按 diff_type：reference_only 32、target_only 28、signature_mismatch 60、kind_mismatch 2、module_mismatch 1（逐行见 CSV）；**1.0.4 A 实现项 0 行**（本组 A 全为「已等价/表示差异」，action 均为「无动作」）。
- 表示差异主因：`::type` 载体/偏特化展开、模板形参命名、跨模块同实体配对、宏展开差异（工具口径 artifact，见 `meta-extensions.md` §4.3 G4/G5/G6/G7）。

### 2.2 B —— 可复现边界（77 行 / 37 组，全部保留 B、无升级）

| # | 边界组（标准条款） | 行数 | 目标状态 | 可复现边界（C++98/平台） | 契约锚点 / 证据 |
|---:|---|---:|---|---|---|
| 1 | `is_constructible` 0~8 元（[meta.unary.prop]） | 9 | 保留 B | C++98 无变参模板：0~8 元定长偏特化 + `detail::none` 哨兵；9 元硬错；无内建老编译器「假阳性优先」 | `type_traits.md B01`；`unit/type_traits/construct_test.cpp` |
| 2 | `is_trivially_constructible` 0~8 元 | 9 | 保留 B | 同 B01 + trivial 判定依赖 `__is_trivially_constructible`/表达式探针 | `B02`；`construct_test.cpp` |
| 3 | `is_nothrow_constructible` 0~8 元 | 9 | 保留 B | 同 B01；C++98 无 `noexcept` 运算符，无内建时按「可构造 + 平凡」近似 | `B03`；`construct_test.cpp` |
| 4 | `common_type` 1~8 元定长（[meta.trans.other]） | 9 | 保留 B | 1~8 元定长特化 + 哨兵；9 元硬错；2 元档 `A49` 精确 | `B36`；`transform_other_test.cpp` |
| 5 | `alignment_of`/`alignment_of<void>` 拒绝（[meta.unary.prop]） | 5 | 保留 B | `CXX14_ALIGNOF(__alignof__)`；cv void 空特化显式拒绝（负数 #41） | `B33`；`aligned_test.cpp` |
| 6 | `aligned_union` 0~8 元（[meta.trans.other]） | 2 | 保留 B | 0~8 元定长 + 哨兵；9 元硬错（负向 #37） | `B32`；`aligned_test.cpp` |
| 7 | `aligned_storage<Len,Align>::type` | 2 | 保留 B | 无 `alignas`：`__alignof__` + `aligned` 属性对齐桶（1..256）；默认对齐取 `CXX14_ALIGNOF(long double)`；超桶/非法对齐拒绝（#42/#43） | `B31`；`aligned_test.cpp` |
| 8 | `integral_constant` constexpr 成员（B5 标准版本分支） | 3 | 保留 B | C++98 档转换运算符/`operator()` 仅运行期可用；C++11/14 标准模式精确 | `§2.1 #15` / `A29`；`tests/cxx14/type_traits/` |
| 9 | `is_assignable` | 1 | 保留 B | 表达式 SFINAE/内建混合；`const` 成员/引用成员隐式删除为已知差异 | `B13`；`assign_destruct_test.cpp` |
| 10 | `is_copy_assignable` | 1 | 保留 B | 同 B13 | `B16`；`assign_destruct_test.cpp` |
| 11 | `is_copy_constructible` | 1 | 保留 B | 无内建档私有/删除拷贝构造假阳性；有 `__is_constructible` 时与 std 同值 | `B07`；`construct_test.cpp` |
| 12 | `is_default_constructible` | 1 | 保留 B | 0 元档随 B01 | `B04`；`construct_test.cpp` |
| 13 | `is_destructible` | 1 | 保留 B | C++98 档：非类恒真、类按内建/平凡析构保守近似 | `B22`；`assign_destruct_test.cpp` |
| 14 | `is_move_assignable` | 1 | 保留 B | C++98 档与 copy 同值；标准模式按 `T&&` 精确 | `B19`；`assign_destruct_test.cpp` |
| 15 | `is_move_constructible` | 1 | 保留 B | C++98 档「移动即拷贝」；标准模式按 `is_constructible<T,T&&>` 精确 | `B10`；`construct_test.cpp` |
| 16 | `is_nothrow_assignable` | 1 | 保留 B | 同 B13；无 `noexcept` 运算符 | `B15`；`assign_destruct_test.cpp` |
| 17 | `is_nothrow_copy_assignable` | 1 | 保留 B | 同 B13 | `B18`；`assign_destruct_test.cpp` |
| 18 | `is_nothrow_copy_constructible` | 1 | 保留 B | 内建/表达式探针混合 | `B09`；`construct_test.cpp` |
| 19 | `is_nothrow_default_constructible` | 1 | 保留 B | 0 元档随 B03 | `B06`；`construct_test.cpp` |
| 20 | `is_nothrow_destructible` | 1 | 保留 B | C++98 档非平凡但 `throw()` 析构判 false（探针实测）；标准模式精确 | `B24`；`assign_destruct_test.cpp` |
| 21 | `is_nothrow_move_assignable` | 1 | 保留 B | C++98 档与 nothrow copy 同值 | `B21`；`assign_destruct_test.cpp` |
| 22 | `is_nothrow_move_constructible` | 1 | 保留 B | C++98 档与 nothrow copy 同值 | `B12`；`construct_test.cpp` |
| 23 | `is_polymorphic` | 1 | 保留 B | 依赖 `__is_polymorphic`，无内建时近似 | `B28`；`relation_test.cpp` |
| 24 | `is_abstract` | 1 | 保留 B | `__is_abstract` 内建或 `is_polymorphic` 派生近似 | `B29`；`relation_test.cpp` |
| 25 | `is_convertible` | 1 | 保留 B | 有内建时逐值一致；无内建时「假阳性优先」但绝不硬错误 | `B30`；`relation_test.cpp` |
| 26 | `is_standard_layout` | 1 | 保留 B | 依赖 `__is_standard_layout`；无内建时模板近似 | `B27`；`assign_destruct_test.cpp` |
| 27 | `is_trivial` | 1 | 保留 B | 依赖 `__is_trivial`；无内建时近似 | `B25`；`assign_destruct_test.cpp` |
| 28 | `is_trivially_assignable` | 1 | 保留 B | 同 B13 + trivial 内建近似 | `B14`；`assign_destruct_test.cpp` |
| 29 | `is_trivially_copy_assignable` | 1 | 保留 B | 同上 | `B17`；`assign_destruct_test.cpp` |
| 30 | `is_trivially_copy_constructible` | 1 | 保留 B | 内建/表达式探针混合 | `B08`；`construct_test.cpp` |
| 31 | `is_trivially_copyable` | 1 | 保留 B | 依赖 `__is_trivially_copyable`；无内建近似 | `B26`；`assign_destruct_test.cpp` |
| 32 | `is_trivially_default_constructible` | 1 | 保留 B | 0 元档随 B02 | `B05`；`construct_test.cpp` |
| 33 | `is_trivially_destructible` | 1 | 保留 B | 私有/删除析构按内建能力近似 | `B23`；`assign_destruct_test.cpp` |
| 34 | `is_trivially_move_assignable` | 1 | 保留 B | C++98 档与 trivially copy 同值 | `B20`；`assign_destruct_test.cpp` |
| 35 | `is_trivially_move_constructible` | 1 | 保留 B | C++98 档与 trivially copy 同值 | `B11`；`construct_test.cpp` |
| 36 | `add_rvalue_reference` | 1 | 保留 B | 无 `T&&`：C++98 档与 `add_lvalue_reference` 同值（实测 `int&`）；标准模式精确 | `B34`；`transform_cv_ref_test.cpp` |
| 37 | `underlying_type` | 1 | 保留 B | 依赖 `__underlying_type`；无内建不提供 `::type`；非枚举硬错 | `B35`；`transform_other_test.cpp` |

- 1.0.5 复核结论：**77 行全部保留 B，无升级**（`b-actions/meta-extensions.md` §2、§10）；负向 46 条锁定 9 元上限/void 对齐/非枚举底层类型等边界，探针 `b-actions/probes/p_tt_boundaries.cpp` 可独立复现。

### 2.3 C —— C++98 不可诚实模拟、显式不提供（25 行）

| 族 | 行数 | 标准条款 | 目标状态 | 边界 / 负向证据 |
|---|---:|---|---|---|
| C++14 `_t` 别名模板（`enable_if_t`/`decay_t`/`common_type_t`…23 个） | 23 | C++14 [meta.trans]/[meta.type.synop] | 不提供 | C++98 无 alias template；契约 `C01`–`C23`，23 个负向用例 |
| `is_final` | 1 | [meta.unary.prop] | 不提供 | C++98 无 `final` 语义；契约 `C25`，`neg_is_final_not_provided.cpp` |
| `is_null_pointer` | 1 | [meta.unary.cat] | 不提供 | C++98 无 `nullptr_t`（恒 false 属误导）；契约 `C24`，`neg_is_null_pointer_not_provided.cpp` |

> 契约另有 `C26`–`C28`（`bool_constant`/`_v`/`void_t`）为 **C++17 设施，不在 C++14 4001 行口径内**，故不计入本模块 25 行。

### 2.4 D —— 废弃 / 内部名 / 宏白名单（26 行）

| 子类 | 行数 | 标准条款 | 目标状态 | 边界/内容 | 契约锚点 |
|---|---:|---|---|---|---|
| D-内部名（探针/内部跨界） | 10 | 无（内部实现探针；非 std 名） | 不提供（内部实现，不承诺） | `constructible1_*`/`copy_construct_probe`/`is_base_of_access_agnostic`/`constructible_ref_probe` 等 | 契约 §2.4；建议后续移 `detail/` |
| D-宏白名单（feature-test） | 5 | SD-6 C++14 特性测试宏 | 不提供 | `__cpp_lib_*`：C++98 档不定义（C++17 移除/不适用） | `cxx14.md §7 B-8` |
| D-废弃 | 2 | [depr.meta.types]（C++17 废弃/C++20 移除） | 不提供 | `result_of` 公开 using | `D03`；`neg_result_of_not_provided.cpp` |
| D-宏白名单（本库公开能力宏） | 2 | 无（C++98 替代 `static_assert` 的公开能力宏） | 保留并白名单登记（非 std 名） | `CXX14_STATIC_ASSERT`/`CXX14_STATIC_ASSERT_DEPENDENT` | `type_traits.hpp:4833/4840` |
| D-废弃 | 3 | [depr.meta.types]（C++11 废弃形式/C++17 废弃） | 不提供 | `has_trivial_default_constructor`/`has_trivial_copy_constructor`/`has_trivial_copy_assign` | `D04`–`D06` |
| D-废弃 | 1 | [depr.meta.types]（C++20 移除） | 不提供 | `is_pod` | `D01` |
| D-废弃 | 1 | [depr.meta.types]（C++17 废弃/C++20 移除） | 不提供 | `is_literal_type` | `D02` |
| D-内部名 | 1 | 无（本库内部跨界占位类型） | 内部保留 | `detail::none` | `type_traits.hpp:2494` |
| D-内部名 | 1 | 无（非标准 static 成员；标准 `aligned_union` 只有 `alignment_value`/`type`） | 降可见性候选 | `aligned_union::size_value` | `type_traits.hpp:4771` |

### 2.5 计数闭合（1.0.5 口径）

| 类 | 行数 | diff_type 构成 | 1.0.3→1.0.5 |
|---|---:|---|---|
| A | 123 | reference_only 32 / target_only 28 / signature_mismatch 60 / kind_mismatch 2 / module_mismatch 1 | 不变 |
| B | 77 | reference_only 1 / target_only 34 / signature_mismatch 42 | 不变（77 行保留 B） |
| C | 25 | reference_only 25 | 不变 |
| D | 26 | reference_only 12 / target_only 14 | 不变（F3 修正后口径） |
| **合计** | **251** | ref_only 70 / target_only 76 / sig_mismatch 102 / kind 2 / module 1 | — |

## 3. C++98 inherited vs C++14 delta

依据 [`classification/cxx98-inherited.csv`](../api-surface/classification/cxx98-inherited.csv)（4001 行逐行 `inherited_or_delta` 标注）：

| 类 | C++98 inherited | C++14 delta | 行数 |
|---|---:|---:|---:|
| A | 0 | 123 | 123 |
| B | 0 | 77 | 77 |
| C | 0 | 25 | 25 |
| D | 0 | 26 | 26 |
| **合计** | **0** | **251** | **251** |

- type_traits 全部 251 行均为 **C++14 delta**：`<type_traits>` 本身是 C++11 新增标准头，C++98 参考面无对应公开面，不存在「C++98 可直接转发」条目。
- 「C++98 档 vs C++11/14 标准模式」的行为差异（A1–A4/B5 标准版本分支）是**同一 delta 面内的模式分档**，不是 inherited；按契约 §2.1 登记，不改变 A/B/C/D 计数。

## 4. 扩展模块政策说明（与 type_traits 的边界）

| 扩展模块 | 与 type_traits 的关系 | 政策 |
|---|---|---|
| `variadic` | `common_type`/`aligned_union`/`is_constructible` 族的 0~8 元定长展开与 `variadic` 的元数上限政策同源；`detail::none` 哨兵是内部约定 | 扩展名不计入 std 兼容面（`variadic` 159 行全 D-扩展政策）；type_traits 侧只登记「定长上限」B 边界 |
| `move` | `add_rvalue_reference`（B34）在 C++98 档退化为左值引用，与 `tag<T>`/`rvalue<T>` 载体政策同源；数组版 `swap` 实体在 move 模块 | move 的 tag/rvalue 载体属 D-扩展；type_traits 的 2 行数组 `swap` A 行按跨模块同实体处理 |
| `detail` | `type_traits` 公开面暴露 10 行内部探针 + `none`/`aligned_union::size_value`（D-内部名） | `detail` 68 行宏按内部/宏白名单处理，不承诺兼容；type_traits 探针建议后续移入 `detail/` |
| `version` | 无直接依赖；标准模式分支不依赖版本宏 | version 7 行 D-扩展政策，不影响本模块 |
| C++14 标准模式 | 唯一允许标准版本分支的模块（`detail/platform/compiler/type_traits_language.hpp`） | 由 platform_guard R5 的 `tt_language` owner zone 守护；其余模块保持纯 C++98 |

## 5. GCC 6.4 差异摘要

| 指标 | 值 |
|---|---:|
| GCC 6.4 reference 行数 | 197 |
| target 行数 | 202 |
| matched 声明对 | 22 |
| 差异行（本模块） | **251**（reference_only 70 / target_only 76 / signature_mismatch 102 / kind_mismatch 2 / module_mismatch 1） |

- **差异性质**：以「表示差异 + C++98 定长/内建近似」为主，不是缺面——102 行 signature_mismatch 全部是 0~8 元定长/载体/拼写差异；A 中 32 行 reference_only 主要是抽取配对 artifact（`using`/偏特化/跨模块同实体，见 `meta-extensions.md` §4.3 G4/G5/G6/G7）。
- **跨模块错配**：1 行 `module_mismatch` 为 `std::common_type::type` ↔ `cxx14::common_type::type`（target 归类 chrono），按同实体处理，不影响缺面判断。
- **标准模式对拍**：A1–A4/B5 在 `-std=c++11/14` 模式下用内建/表达式探针与 GCC 6.4 libstdc++ 对拍（`tests/cxx14/type_traits/` 8 TU，仅支持 C++14 的编译器注册）；GCC6.4 参考头路径见 `reference/type_traits.md` 的 `source` 列。

## 6. 契约/测试锚点与两套账换算

- **契约计数**（`../../test-contract/type_traits.md`）：§1 共 123 行 = A 53 / B 36 / C 28 / D 6；A 53 行覆盖全部 C++14 标准 trait 族，B 36 对应 B01–B36，C 28 含 C++17 三条（`bool_constant`/`_v`/`void_t`），D 6 对应 D01–D06。
- **差异行计数**（本篇）：251 = A 123 / B 77 / C 25 / D 26。换算关系：差异行按「逐声明」展开（同一 trait 的 `X` 与 `X::type`、多档偏特化、`std::`/`cxx14::` 双面各占行）；契约按「接口/语义承诺」归并（一个 trait 一行）。例如契约 `B01` 一行 ↔ 差异 9 行（`is_constructible` 0~8 元逐档）。
- **测试/负向锚点**：`tests/unit/type_traits/`（11 TU/74 TEST）、`tests/regression/type_traits/`（2 TU/8 TEST）、`tests/negative/type_traits/`（46 条）、`tests/cxx14/type_traits/`（8 TU）；边界探针 `b-actions/probes/p_tt_boundaries.cpp`；契约对账 `python3 tools/check_contract_refs.py --repo . --module type_traits`。
- **1.0.5 证据**：`b-actions/meta-extensions.md` §2（77 行 / 37 组逐组边界）+ §6（探针与 8 个负例）。

## 7. 复现

```bash
cd docs/API分析/api-surface
python3 - <<'PY'
import csv
rows=[r for r in csv.DictReader(open('classification/meta-extensions.csv')) if r['module']=='type_traits']
print('A/B/C/D =', {c: sum(r['class']==c for r in rows) for c in 'ABCD'}, '总', len(rows))
PY
# 期望输出：A/B/C/D = {'A': 123, 'B': 77, 'C': 25, 'D': 26} 总 251
```

> 本篇为 1.0.5 口径的模块切片；全库校验：A1482 + B1570 + C297 + D652 = 4001（见 [`classification-1.0.5.md`](../api-surface/classification-1.0.5.md) §0）。1.0.6 文档任务不改源码、不改分类 CSV。
