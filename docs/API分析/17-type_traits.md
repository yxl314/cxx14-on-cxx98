# type_traits —— API 差分与模拟

| 项 | 内容 |
|---|---|
| 模块 | `include/cxx14/type_traits/`（聚合头 `type_traits.hpp`；平台层 `detail/platform/compiler/type_traits_language.hpp`） |
| 标准头 | `<type_traits>` |
| 差分口径 | C++11 计入 C++14；C++17 及以后排除 |
| 判定档位 | A 可模拟 / B 有边界 / C 不可诚实模拟（不提供）/ D 废弃（不模拟） |
| 契约 | [type_traits.md](../test-contract/type_traits.md) |
| 来源 | 原五域文档中的本模块部分（已按模块拆分、校正） |

## 1 差分（C++14 相对 C++98）

- C++11 新增：120 条类别/属性/变换/构造析构/常量设施（`is_*`、`remove/add/make/decay/conditional/enable_if/common_type`、`integral_constant`、`declval`、`rank/extent/alignment_of/aligned_storage/aligned_union`）。
- C++14 新增：23 个 `_t` 别名模板、`is_null_pointer`、`is_final`；三者均为 C 类明确不提供（`is_final` 在 C++14 模式亦不导出，`__is_final` 仅内部兼容入口）；C++14 标准模式与 std 精确对拍（类型萃取是唯一允许标准版本分支的模块，对拍仅覆盖 A 类与已登记 B 类）。
- **废弃（D）**：`is_pod`、`is_literal_type`、`result_of`、`has_trivial_*` 族不模拟。
- **不提供（C）**：23 个 `_t` 别名（C++98 无 alias template）、`is_null_pointer`（无 `nullptr_t`）、`is_final`（C++98 无 final 语义；C++14 模式亦不提供，`__is_final` 仅内部兼容入口）、constexpr 编译期求值承诺。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| 类别/属性判定、变换 trait、`integral_constant`、`rank`/`extent`/`declval` | **A（部分 B）** | 纯模板；`common_type` 变参受 0~8 元限制 |
| 可构造/可赋值/可析构族（8 项） | **B** | 依赖 SFINAE；旧编译器按实参个数生成重载；N1 等历史问题已修 |
| `is_trivial`/`is_trivially_*`/`is_standard_layout`/`is_nothrow_*` | **B** | 有编译器内建（`__is_*`）时精确；无内建时近似并登记误判风险 |
| `alignment_of`/`aligned_storage`/`aligned_union`/`underlying_type` | **B** | `__alignof__`/`__attribute__((aligned))`/`__underlying_type`；跨编译器属性差异 |
| C++14 标准模式（A1–A4/B5） | **A（标准模式精确）** | A1 `T&&` 形态、A2 char16/32、A3 nothrow 析构、A4 move 族、B5 `integral_constant` constexpr：在 C++11/14 模式用内建与 std 精确一致；C++98 档保留近似并登记 |
| `_t` 别名、`is_null_pointer`、`is_final`、constexpr | **C** | 语法/语言语义不可诚实模拟 |
| `is_pod` 等废弃族 | **D** | 不模拟 |

## 3 实现要点

- **优先编译器内建**：`CXX14_TT_BUILTIN_IS_*`（21 个类别内建）、`CXX14_TT_CXX11`/`_CXX11_CONSTEXPR`/`_CXX11_EXPR_PROBE` 能力宏；C++14 标准模式下与 libstdc++ 6.4 对拍。
- 标准版本分支**唯一允许**在 `detail/platform/compiler/type_traits_language.hpp`（platform_guard R5 的 `tt_language` owner zone）；其余 16 模块保持纯 C++98。
- 老编译器（GCC4.4/clang3.4/3.8、旧 libstdc++）无内建时降级为模板近似，按能力宏分档并在契约登记；`is_constructible` 旧 clang 误报按优先级登记。
- 测试：`tests/cxx14/type_traits/` 16 个 TU（1.1.8 口径；1.1.8 新增 `type_traits_cxx14_align_attr_tls_test.cpp`，8 TEST/68 断言/14 CONTRACT 标记）；A1/A2/A3/A4/A5/B5 分文件覆盖，1.1.7 新增 `type_traits_cxx14_virtual_final_test.cpp`（6 TEST/57 STRICT/12 static_assert）。
- **ARM64 深度测试补充（2026-12-14）**：`copy_arg<T>`/`lref_arg<T>` 对 `T=U&&`
  的引用折叠修正为 `U&`（否则 `is_copy_constructible<int&&>` 误判真、
  `is_copy_assignable<int&&>` 误判假）；A4 标准模式对拍新增引用类型断言。

## 4 已知边界与校验

- 契约：`type_traits.md`（1.1.8 口径 125 行：A53/B38/C28/D6；`tests/cxx14/` 16 TU/55 TEST，仅支持 C++14 的编译器注册；负向 55 条，其中 1.1.7 新增 4 条、1.1.8 新增 5 条 C++14 对齐边界负向）。
- 已知边界：旧库 `make_unsigned<char16_t>` 偏差（测试改标准映射断言）、clang3.8 无内建/表达式 SFINAE、GCC4.4 保守档、MSVC `const void` 特例；`is_constructible` 误报优先级已登记。
- C++98 档与 C++14 标准模式的行为差异属已登记 B 类，不视为缺陷。
