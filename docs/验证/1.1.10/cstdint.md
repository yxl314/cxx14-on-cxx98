# 1.1.10 / cstdint 验证报告（类型 / 成员 / 模板属性）

| 项 | 内容 |
| --- | --- |
| 版本 / 属性族 | 1.1.10 / 类型 · 成员 · 模板属性（类型属性、成员属性、模板属性审查） |
| 模块 | cstdint（协作模块；公开头 `cstdint.hpp` 与平台后端 `detail/platform/compiler/stdint.hpp`、`stdint_limits.hpp`，本轮只读审计、零改动） |
| 任务 | task-250（owner `w118b-1`，分支 `ver1110/integration`） |
| 审查日期 | 2026-12-24 |
| 结论 | **P0 = 0 / P1 = 0 / P2 = 3 / B 新增 1 项（B-17）/ C、D 不变**；未改任何源码/平台头；`cxx14.md` 增量以 §6 精确文本交付 lead/umbrella 合并 |
| 测试 | 新增 `tests/cxx14/cstdint/cstdint_cxx14_type_attrs_test.cpp`（1 TU / 10 TEST / 467 `static_assert` / 62 `EXPECT_*`·`ASSERT_*` / 11 标记）+ 5 条 C++14 负向 `tests/negative/cxx14/neg_cstdint_*`；cstdint 全量 ctest 13/13 |
| 验证 | 独立 CMake/Ninja build + ctest 13/13；g++ 15.2.0 / clang++ 22.1.2 严格档 C++14 新增 10/10、既有 cxx14 cstdint 23/23；负向 `--module cxx14` 25/25、`--module cstdint` 7/7；契约/纯净度/包含/许可/层/平台门禁全 PASS；i386 `-m32` ABI 探针 |
| 独立构建/探针目录 | `/home/wpx/桌面/tmp/cxx14-1110-cstdint-w118b-1/`（`build/`、`p_cstdint_attr.cpp`、`p_macro.cpp`、`attr_*`、`p_macro_*`）与共享 gtest 静态库 `/home/wpx/桌面/tmp/cxx14-1110-w118b-1/gt/` |

## 0. 结论摘要

| 项 | 数值 | 说明 |
| --- | --- | --- |
| P0（模块内修） | **0** | 无声明/定义不符、无 ODR/链接缺陷、无强制可观察类型属性错误；`cstdint` 三个头本轮零改动（`git diff` 空） |
| P1（修） | **0** | 无 |
| P2（同步） | **3** | ① 新增 C++14 类型属性正测试（1 TU / 10 TEST / 467 `static_assert` / 62 `EXPECT/ASSERT` / 11 标记）② 新增 5 条 C++14 负向 `neg_cstdint_*` ③ 报告与 `cxx14.md` 精确增量（§6） |
| B（登记） | **+1**（B-17） | cstdint 1.1.10 类型属性锁 GCC 6.4 的 ABI/宿主差异边界（别名底层类型、宏表达式类型、`numeric_limits` 宿主定义、`is_pod`/`is_literal_type`/`is_final` 不属本模块） |
| C / D | 不变 | `WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX` 不提供（C 类，非定宽整型）；`is_pod`/`is_literal_type`/`is_final` 为 type_traits D/C 类，不在 cstdint；`byte`（C++17）不提供（C 类） |
| 测试 | +1 TU（10 TEST）、+5 负向 | cstdint：cxx14 `6 主+1 辅 TU / 23 TEST` → `7 主+1 辅 TU / 33 TEST`；`tests/negative/cxx14/` 在 cstddef 1.1.10 的 20 条基础上 → 25 条；`tests/negative/cstdint/` 7 条不变；unit cstdint 6 目标 / 24 TEST 不变 |

关键判断：`cstdint` 公开面在 1.1.10 未被改动（`include/cxx14/cstdint.hpp` 100 行、`detail/platform/compiler/stdint.hpp` 98 行、`stdint_limits.hpp` 439 行）。审计与探针确认：28 个定宽/最小/最快/指针/最大整型别名与宿主 `::` 类型及 `std::` 别名**同型**（`using`→`typedef` 转发宿主 `<stdint.h>`，B-14）；全部为平凡、标准布局、POD、字面、非多态、非 final 的标量整型（`is_integral` 真、`is_class` 假、无用户构造/赋值、可平凡复制/移动、`numeric_limits` 特化精确）；`INT*_MIN/MAX`、`UINT*_MAX`、`*_C`、`SIZE_MAX`、`PTRDIFF_MAX/MIN` 等 55 宏取值/类型/符号性与宿主 `<stdint.h>` 逐条一致（含 glibc 的 `UINT8_MAX/UINT16_MAX` 提升为 `int`、`INT64_C`/`UINT64_C` 随 LP64/ILP32 的字面量类型）；`INT8_C`…`INT64_C` 与 `UINT8_C`…`UINT64_C`、`SIZE_MAX`/`PTRDIFF_MAX` 与 `cxx14::size_t`/`cxx14::ptrdiff_t` 同型。类型属性矩阵与 5 条负向已把上述语义与边界锁定。

## 1. 范围、口径与基线

- **写域对照**（`接口属性审查范围.md` §7.4 与任务写域）：`include/cxx14/cstdint.hpp`、`include/cxx14/detail/platform/compiler/stdint.hpp`、`stdint_limits.hpp`（共享平台头，**只读**）、`tests/unit/cxx14/cstdint_*`、`tests/cxx14/cstdint/**`、`tests/negative/cxx14/neg_cstdint_*`（共享目录，只增 cstdint 文件）、`tests/negative/cstdint/**`（既有 7 条，未改）、`docs/test-contract/cxx14.md`（共享契约，本轮**不直接改**，增量见 §6）、`docs/验证/1.1.10/cstdint.md`（本报告）。未触碰其它模块与共享平台头、未 commit/切分支/push。
- **唯一基准**：`third_party/gcc-6.4/`（`include/c++/6/cstdint`、`include/aarch64-linux-gnu/c++/6/bits/c++config.h` 与宿主 `<stdint.h>` 宏链）。C99 7.18.1/7.18.2 与 C++14 [cstdint.syn]/[cstdint]/[support.runtime] 为规范依据；宿主 `std::` 仅作标准强制可观察语义对照（x86-64 Ubuntu g++ 15.2.0 / clang++ 22.1.2 + 宿主 libstdc++/glibc 2.39）。
- **审查口径**：`接口属性审查范围.md` §7.2 A–E（类型属性 / 成员属性 / 模板属性 / 声明与成员面 / 跨模块）；P 级定义按 §7.3；B 类边界登记实现定义/宿主漂移；测试遵守 `docs/铁面测试规范.md` R1–R16。
- **环境**：Linux 7.0.0-31 x86_64，8 逻辑核；g++ 15.2.0、clang++ 22.1.2、cmake 4.2.3、ninja 1.13.2、googletest 1.8.1（`third_party/googletest`）；同机写命令以 `flock /home/wpx/桌面/tmp/cxx14-build.lock -c ...` 串行、`-j2`。

## 2. 审计：类型 / 成员 / 模板属性与 C++14 规范对照

### 2.1 源码审计（只读）

| 头 | 行数 | 结构 | 审查结论 |
| --- | --- | --- | --- |
| `include/cxx14/cstdint.hpp` | 100 | include `detail/platform/compiler/stdint.hpp` + `stdint_limits.hpp`；`using detail::` 导出 28 个别名（exact 8、least 8、fast 8、intptr/uintptr、intmax/uintmax）；注释声明 55 宏由宿主 `<stdint.h>` 提供 | 仅 include + using 转发；无函数、变量、模板、变量模板、静态数据成员、枚举、默认实参、friend、`extern "C"`、匿名命名空间、`extern template`/显式实例化；只读零改动 |
| `include/cxx14/detail/platform/compiler/stdint.hpp` | 98 | include 前临时定义 `__STDC_LIMIT_MACROS`/`__STDC_CONSTANT_MACROS`（若缺）→ `#include <stdint.h>` → 恢复/undef（sentinel `CXX14_DETAIL_STDINT_LIMIT_MACROS_DEFINED`/`_CONSTANT_MACROS_DEFINED`）；`typedef ::int8_t int8_t;` … 28 个 `typedef` 在 `cxx14::detail` 与宿主 `::` 同型；随后 `#include <cxx14/cstdint.hpp>` 提供公开 using | 宿主 typedef 转发链（B-14）；旧 glibc/C++98 门控宏临时定义+恢复（B13-AUDIT-02）；无公开名进入 `cxx14::`；只读零改动 |
| `include/cxx14/detail/platform/compiler/stdint_limits.hpp` | 439 | `#pragma GCC system_header`（GNU/Clang）；include `stdint.hpp`；正常路径：当 `__INT8_MAX__`…`__SIZE_MAX__` 等内建宏齐全时用 `#ifndef` 定义 45 个 limits/常量宏（宿主 `<stdint.h>` 宏已定义则跳过）；兜底路径："旧 GCC 4.4 / glibc 2.12 LP64"块用 `LONG_MAX`/`ULONG_MAX`、`INT64_C`/`UINT64_C`（`##L`/`##UL`）、`INTMAX_C`/`UINTMAX_C`；GNU/Clang 下 `#pragma GCC system_header` 抑制宏展开告警 | 宏族只增不改宿主定义，宿主宏优先（`#ifndef`）；55 宏仅为全局宏、不进 `cxx14::`（B-14）；与 `<stdint.h>`/`<cstdint>` 任意包含顺序均无重定义；只读零改动 |

### 2.2 别名类型 / 宽度 / 对齐矩阵（探针 `p_cstdint_attr.cpp`，g++ 15.2.0 / clang++ 22.1.2，`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors`，x64 与 `-m32`）

- 全 28 别名逐项：`sameG=1`（与 `::` 同型）、`sameS=1`（与 `std::` 同型）、`is_integral=1`、`is_class=0`、`is_final=0`、`is_pod=1`、`is_literal=1`、`is_trivial=1`、`is_trivially_copyable=1`、`is_standard_layout=1`、默认构造/拷贝/`nothrow` 均为 1、`numeric_limits` 为特化（`nl_spec=1`、`nl_int=1`、`nl_exact=1`）——两编译器、两 ABI 完全一致。
- 宽度（x64，`sizeof(size_t)=8`）：exact 8 型 1/2/4/8，alignment=size；`int_least8/16/32/64_t` 1/2/4/8；`int_fast8_t`=1，`int_fast16/32/64_t`=8；`intptr_t`/`uintptr_t`/`intmax_t`/`uintmax_t`=8。底层类型：x64 `int64_t=intmax_t=intptr_t=long`（`int64==long:1`、`int64==long long:0`）、`int_fast16/32_t=long`、`int_least64_t=long`。
- 宽度（`-m32`，`sizeof(size_t)=4`）：exact 1/2/4/8，alignment 8 字节型的对齐为 4（i386 ABI）；`int_fast16_t=int_fast32_t=int`（4）；`int64_t=intmax_t=long long`（`int64==long:0`、`int64==long long:1`）；`intptr_t=int`；`int_least64_t=long long`。
- 字符类型身份：两 ABI 均 `int8_t==signed char:1`、`int8_t==char:0`、`uint8_t==unsigned char:1`、`uint8_t==char:0`（C99 7.18.1.1 精确宽度有符号/无符号整型不得为普通 `char`）。
- `numeric_limits`：有符号 `digits` 7/15/31/63，无符号 8/16/32/64，`radix=2`，`is_modulo` 无符号 1 / 有符号 0，`is_signed` 与别名一致；`least/fast/ptr/max` 的 `digits` 随其宿主底层类型（如 `int_fast16_t` x64 为 63、`-m32` 为 31），本库只承诺与宿主同型同值。

### 2.3 宏族矩阵（探针 `p_macro.cpp`，g++/clang++ x64 与 `-m32`）

- 全部 45 个 limits 宏取值与 `numeric_limits` 对应极值一致（`eq=1`）。
- 表达式类型（两 ABI、两编译器一致）：`INT8_MIN`/`INT8_MAX`…`INT32_MIN/MAX` 为 `int` 4B 有符号；`INT64_MIN/MAX`、`INT_LEAST64_*`、`INTMAX_MIN/MAX` 为 8B 有符号；`UINT8_MAX`/`UINT16_MAX`/`UINT_LEAST8/16_MAX` 为 **`int` 4B 有符号**（glibc 整型提升）、`UINT32_MAX`/`UINT_LEAST32_MAX`/`UINT_FAST8_MAX` 为 `unsigned int` 4B、`UINT64_MAX`/`UINTMAX_MAX` 为 8B 无符号；`INTPTR_MIN/MAX`/`UINTPTR_MAX` 宽度随指针（x64 8B、`-m32` 4B）；`INT_FAST16/32_MIN/MAX` x64 为 8B 有符号、`-m32` 为 4B；`SIZE_MAX` 与 `cxx14::size_t` 同型（x64 8B / `-m32` 4B 无符号），`PTRDIFF_MAX/MIN` 与 `cxx14::ptrdiff_t` 同型（x64 8B / `-m32` 4B 有符号）。
- 常量构造宏：`INT8_C`/`INT16_C`/`INT32_C` 为 `int` 4B 有符号；`INT64_C` 8B 有符号且与 `int64_t`/`int_least64_t` 同型（x64 `long`、`-m32` `long long`，C++98+i386 的 `LL` 拼写由宿主定义）；`UINT8_C`/`UINT16_C` 为 `int` 4B 有符号；`UINT32_C` 为 `unsigned int` 4B；`UINT64_C` 8B 无符号且与 `uint64_t`/`uint_least64_t` 同型；`INTMAX_C`/`UINTMAX_C` 与 `intmax_t`/`uintmax_t` 同型。

### 2.4 成员 / 模板 / 声明面审计

- **成员属性**：`cstdint` 公开面无类/枚举/静态数据成员/成员函数/成员模板/默认实参/`friend`/访问控制面（全为命名空间级 `using` 与 typedef）；探针 `is_class=0`、`is_final=0`、`nl_spec=1` 与 `numeric_limits` 特化一致。
- **模板属性**：无类模板/函数模板/变量模板/别名模板/偏特化/模板默认实参/SFINAE 面；`numeric_limits<定宽类型>` 为宿主 std 提供的显式特化（`nl_exact=1`）；不新增模板。
- **声明与链接**：28 别名 = `using detail::X;`→`typedef ::X X;`（宿主 typedef 链，无新实体；对应 1.1.9 B-14 与 nm 实测仅 `user_anchor(long*, long)` 等宿主类型）；55 宏仅全局（不进 `cxx14::`，负向 `neg_cstdint_constant_macro_not_namespaced.cpp` 锁）；无函数，因此无 inline/`static`/`extern`/默认实参/friend 重载/ODR 链接面；无 `extern "C"`、匿名命名空间、`extern template`、显式实例化（C++98 不适用面已由 B-14 登记）。
- **跨模块**：`SIZE_MAX`/`PTRDIFF_MAX/MIN` 与 cstddef 的 `size_t`/`ptrdiff_t` 同型（#18/#19 交叉锁定）；`cxx14::max_align_t` 等不属 cstdint。

### 2.5 GCC 6.4 参照与宿主差异

- GCC 6.4 `include/c++/6/cstdint` 为 `#include_next <stdint.h>`；`<stdint.h>` 宏/typedef 由平台 libc 提供；`stdint_limits.hpp` 的兜底分支参照了 GCC 4.4/旧 glibc（`__INT64_C` 等），正常路径直接使用宿主宏。
- 与 `std` 的差异：本库只有 `cxx14::` 命名空间别名（不把宏放进命名空间），且不提供 `WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX`（C 类）；`std::is_pod`/`is_literal_type`/`is_final` 在 type_traits 的 D/C 类，非 cstdint 面；其余别名同型、宏同值/同型（探针 `sameG=1`/`sameS=1`/`eq=1`）。

## 3. P0 判定与修复

- **P0 = 0**：未发现声明与定义不符、默认实参/声明面错误、ODR 链接缺陷、强制可观察类型属性错误；`cstdint` 三个头本轮**零改动**。
- 判定要点：① 28 别名与宿主/`std::` 同型且 `is_integral`/平凡/标准布局/POD/字面/非多态/`is_final=0` 全部成立；② 55 宏与 `numeric_limits` 一致、表达式类型符合 C99 7.18.2.1（整型提升）与 GCC 6.4/glibc 行为；③ `int8_t`/`uint8_t` 与 `char` 相异（负向锁定）；④ 无新增公开实体/宏、无新增模板。
- 因无 P0，无源码修复；本轮仅新增测试/负向/报告与契约增量（P2）。

## 4. 新增测试与负向用例

### 4.1 新增正测试：`tests/cxx14/cstdint/cstdint_cxx14_type_attrs_test.cpp`

- 规模：796 行、**10 TEST**、**467 `static_assert`**、**62 `EXPECT_*`/`ASSERT_*`**、**11 个 `// CONTRACT: cxx14:18` 标记**；严格档（`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -isystem third_party/googletest/include`）g++/clang++ 均 **10/10 PASS**、0 告警；`-O0` 同。
- 用例（均在 cxx14 层，允许宿主 std oracle 对拍）：
  `AliasesAreHostAndStdIdenticalAcrossAllTwentyEightNames`（28 别名 `::`/`std::` 同型）、`AliasesCarryFullTrivialScalarTypeAttributes`（平凡/标准布局/POD/字面/非 final/整型/非类/构造赋值/`nothrow`）、`ExactWidthAliasesHaveExactSizesAndAlignmentInvariants`（8 型宽度 1/2/4/8、`alignof==sizeof`、字符身份）、`LeastAndFastFamiliesMeetMinimumWidthAndSign`（最小/最快族位宽下界、符号性、`numeric_limits` 特化）、`PointerAndMaxFamiliesCoverPointerAndAllIntegerWidths`（intptr/uintptr/intmax/uintmax 覆盖指针与最大整型）、`Int8AndUint8AreCharacterTypesDistinctFromPlainChar`、`LimitMacrosAgreeWithNumericLimitsAndKeepTypeContract`（45 宏值/类型/符号性）、`ConstantMacrosHaveExpectedValuesAndHostDefinedTypes`（`*_C` 值与类型）、`SizeAndDifferenceMacrosMatchCstddefAliases`（`SIZE_MAX`/`PTRDIFF_MAX/MIN` 与 cstddef 同型、`cstddef`/`cstdint` 交叉）、`NumericLimitsSpecializationsAreExactAndConsistentWithAliases`（逐类型 `digits`/`radix`/`is_signed`/`is_modulo`）。
- 约束遵守：只用公开头 `<cxx14/cstdint.hpp>`、`<cxx14/cstddef.hpp>`；无 `#if`/平台宏/编译器宏/内部宏/define/重定义；不引用 detail 名；无 `GTEST_SKIP`/`DISABLED_`/弱断言；负向不依赖 std oracle。

### 4.2 新增负向（`tests/negative/cxx14/`，均 `NEG-STD: c++14`）

| # | 契约点 | 用例文件 | NEG-EXPECT | 期望 |
| --- | --- | --- | --- | --- |
| 21 | `int8_t` 不得等价于普通 `char`（#18；C99 精确宽度语义） | `neg_cstdint_int8_is_plain_char.cpp`（20 行；`cxx14::is_same<cxx14::int8_t, char>` 断言必假） | `static assertion failed\|static_assert failed\|static_assertion<false>` | 编译失败 |
| 22 | `intptr_t` 不得窄于 `void*`（#18） | `neg_cstdint_intptr_narrower_than_pointer.cpp`（16 行；`sizeof(intptr_t) < sizeof(void*)` 必假） | 同上 | 编译失败 |
| 23 | `intmax_t` 不得窄于 `int64_t`（#18） | `neg_cstdint_intmax_narrower_than_int64.cpp`（16 行；`sizeof(intmax_t) < sizeof(int64_t)` 必假） | 同上 | 编译失败 |
| 24 | `SIZE_MAX` 表达式与 `cxx14::size_t` 同宽（#18 交叉 #19） | `neg_cstdint_size_max_narrower_than_size_t.cpp`（17 行；`sizeof(SIZE_MAX) < sizeof(cxx14::size_t)` 必假） | 同上 | 编译失败 |
| 25 | `INT64_MAX == 2^63-1` 值边界（#18；C99 7.18.2.1） | `neg_cstdint_int64_max_exceeds_exact.cpp`（17 行；`INT64_MAX > 9223372036854775807LL` 必假） | 同上 | 编译失败 |

- 负向只 include `<cxx14/cstdint.hpp>`/`<cxx14/type_traits/type_traits.hpp>`/`<cxx14/cstddef.hpp>`；首版第 1 条曾用 `std::is_same`/`<type_traits>` 触发 `test_purity --module cxx14 --gate` R10/R11，已改为 `cxx14::is_same` 后纯度 16/16 PASS。其余 4 条只用语言级 `sizeof`/`static_assert`。
- 类型属性负向只增不改（新增 5 条）：`tests/negative/cstdint/` 既有 7 条未改；负向执行结果见 §7。
- 既有 cxx14 cstdint 测试未改（`constexpr_auto` 6、`align_attr_tls` 5、`exception_spec` 1、`odr_link` 4、`virtual_final` 4、`macro` 3 = 23 TEST）；unit cstdint 6 目标 / 24 TEST 未改。

## 5. P1 / B 类边界与 C/D 类登记

### 5.1 新增 B 类边界 B-17（登记，不计缺陷）

**B-17｜cstdint 1.1.10 类型属性锁 GCC 6.4 边界（别名底层类型、宏表达式类型、`numeric_limits` 宿主定义、D/C 类不提供）**：

- 别名底层类型随 ABI/宿主：x64 `int64_t`/`intmax_t`/`intptr_t`/`int_least64_t` = `long`、`int_fast16/32_t` = `long`；`-m32` `int64_t`/`intmax_t`/`int_least64_t` = `long long`、`intptr_t` = `int`、`int_fast16/32_t` = `int`。
- 宏表达式类型由宿主实现定义：`UINT8_MAX`/`UINT16_MAX` 及 `UINT8_C`/`UINT16_C` 在 glibc 为 `int`（整型提升）；`INT64_C`/`UINT64_C` 字面量类型 = `int64_t`/`uint64_t`（LP64 `long` / ILP32 `long long`；C++98+i386 含 `LL` 常量由宿主宏拼写决定，B-14 维持）；`SIZE_MAX`/`PTRDIFF_MAX/MIN` 与 cstddef 同型。
- `numeric_limits<least/fast/ptr/max>` 的 `digits`/极值随宿主底层类型（本库只承诺与宿主同型同值，不承诺跨 ABI 固定位数）。
- `is_pod`/`is_literal_type`/`is_final` 不属 cstdint 公开面（type_traits 的 D/C 类）；`WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX` 不提供（C 类）；28 别名 `using` 转发宿主 typedef、55 宏仅全局（1.1.9 B-14 维持）。
- 平台：本机 g++ 15.2.0/clang++ 22.1.2 x64 + `-m32` C++14 实测；MSVC/Win32/mingw/GCC 6.4/4.4–5.4/旧 glibc 2.12/macOS 未实机。
- 证据：`cxx14/cstdint/cstdint_cxx14_type_attrs_test.cpp`（10 TEST / 467 `static_assert`）+ 5 负向；`p_cstdint_attr.cpp`/`p_macro.cpp` 探针；`docs/验证/1.1.10/cstdint.md` §2/§5。

### 5.2 P1 / C / D 类

- **P1 = 0**（未发现 C++98/GCC 6.4 兼容性缺陷；`stdint_limits.hpp` 的旧平台兜底路径与临时宏门控为既有设计，B-14 已登记）。
- **C 类（不提供，维持）**：`WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX`（非定宽整型域）；`byte`（C++17）；`cxx14::int8_t` 等不重声明为独立实体（`using` 转发）。
- **D 类（维持）**：`is_pod`/`is_literal_type`/`is_final` 等 type_traits 判定不属 cstdint；`numeric_limits` 特化由宿主 std 提供。

## 6. P2 与契约增量（`docs/test-contract/cxx14.md` 精确增量；本轮不直接改共享契约，由 lead/umbrella 合并）

> 说明：`cxx14.md` 属共享写域（umbrella 收口），本任务只读并在此给出**精确增量**。cstddef 1.1.10 的增量（`docs/验证/1.1.10/cstddef.md` §6）与本增量可一并由 lead/umbrella 合入；下列计数/标题按「cstddef（4 条）已合入 + cstdint（5 条）」的合并口径给出；若 cstddef 未合入，请按两者合计应用（`tests/negative/cxx14/` 16→25、§4 标题 `（25 条，全部 PASS）`、本目录 25 条）。

1. **§0 模块概览 · 测试目录行**（1.1.10 增量，按本轮落盘统计）：
   - `tests/cxx14/` 模块自有目录 cstdint 口径：`6 主 TU + 1 辅助 TU / 23 TEST` → **`7 主 TU + 1 辅助 TU / 33 TEST`**（新增 `cstdint_cxx14_type_attrs_test.cpp` 10 TEST）；
   - `tests/negative/cxx14/`：`16 条` → **`25 条`**（1.1.10 新增 9 条：cstddef 4 + cstdint 5；即 cstddef 增量 16→20 之后 cstdint +5 → 25）；
   - `tests/negative/cstdint/`：仍 7 条（未改）；`tests/unit/cxx14/` 与 `tests/cxx14/` 总 TU 计数不变（本轮未增 unit/基础 TU，仅新增 cxx14 正测试 1 TU）。
2. **§0 维护记录**：追加一行 1.1.10 条目：`1.1.10 类型/成员/模板属性：cstdint 新增 cxx14 类型属性正测试 1 TU/10 TEST（467 static_assert）、C++14 负向 +5（tests/negative/cxx14/ 16→25，含 cstddef +4）、B-17；公开头/宏/别名零变化；增量由 task-250 交付（docs/验证/1.1.10/cstdint.md §6）`。
3. **§1 #18 行**：
   - `测试用例/测试证据` 栏追加：`、`cxx14/cstdint/cstdint_cxx14_type_attrs_test.cpp` 10 TEST（467 `static_assert`；28 别名 `::`/`std::` 同型、平凡/POD/字面/非 final、8 型宽度/对齐/字符身份、least/fast/ptr/max、45 limits 宏 + 10 `*_C` 宏类型与值、`numeric_limits` 特化、`SIZE_MAX`/`PTRDIFF_MAX` 与 cstddef 交叉）``；
   - `边界` 栏追加：`1.1.10 类型属性锁定：x64 `int64_t`/`intmax_t`/`intptr_t`/`int_least64_t`=`long`、`int_fast16/32_t`=`long`（i386：`int64_t`/`intmax_t`/`int_least64_t`=`long long`、`intptr_t`=`int`、`int_fast16/32_t`=`int`）；`int8_t`/`uint8_t` 与 `char` 相异；`UINT8_MAX`/`UINT16_MAX`/`UINT8_C`/`UINT16_C` 为 `int`（glibc 提升）；`INT64_C`/`UINT64_C` 同 `int64_t`/`uint64_t`（C++98+i386 含 `LL`）；`SIZE_MAX`/`PTRDIFF_MAX/MIN` 与 cstddef 同型；`numeric_limits<least/fast/ptr/max>` 按宿主定义（digits 随底层类型）；`is_pod`/`is_literal_type`/`is_final` 属 type_traits D/C 类不提供（见 B-17）`。
4. **§4 负向清单**：标题 `（20 条，全部 PASS）` → **`（25 条，全部 PASS）`**（在 cstddef 增量 16→20 之后）；表尾追加第 21–25 行（即 §4.2 表内容）；说明段改为：`本目录 25 条（1.1.6 基线 8 + 1.1.7 新增 5 + 1.1.8 新增 1 + 1.1.9 新增 2 + 1.1.10 新增 9：cstddef 4 + cstdint 5）`；`tests/negative/cstdint/` 7 条不变、`tests/negative/cstddef/` 3 条不变。
5. **§7 已知边界与已登记残留**：追加 **B-17** 行：`B-17 | cstdint 1.1.10 类型属性锁 GCC 6.4 边界：别名底层类型随 ABI（x64 long / i386 long long·int）、宏表达式类型宿主定义（UINT8/16_MAX 及 *_C 提升为 int；INT64_C/UINT64_C 随 LP64/ILP32；C++98+i386 LL）、`numeric_limits<least/fast/ptr/max>` 宿主定义、`is_pod`/`is_literal_type`/`is_final` 属 type_traits 不提供 | 实现定义/宿主漂移；标准只强制精确定宽 8/16/32/64、同型、宏值/符号语义 | `cxx14/cstdint/cstdint_cxx14_type_attrs_test.cpp`（10 TEST/467 `static_assert`）+ 5 负向（`neg_cstdint_*`）；`docs/验证/1.1.10/cstdint.md` §2/§5 |`。
6. **§14 之后追加 `## 16. 1.1.10 类型 / 成员 / 模板属性（cstdint 增量）`**：内容可含：公开头/宏/别名零变化（`cstdint.hpp` 100 行、`stdint.hpp` 98 行、`stdint_limits.hpp` 439 行）；新增 cxx14 测试 1 TU/10 TEST（467 `static_assert`、62 `EXPECT/ASSERT`、11 标记）；负向 16→25（cstddef 4 + cstdint 5）；B-17；验证口径（见 §7）；未执行声明（见 §9）。

## 7. 验证命令与结果（真实执行，2026-12-24）

| # | 命令 | 结果 |
| --- | --- | --- |
| 1 | `cmake -S /home/wpx/桌面/tmp/cxx14-111-base -B /home/wpx/桌面/tmp/cxx14-1110-cstdint-w118b-1/build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCXX14_BUILD_TESTS=ON` | rc=0（`find_package(cxx14 1.1.9)`、17 模块布局） |
| 2 | `ninja -C .../build -j2 <cstdint 相关目标>` | rc=0，0 warning；6 个 unit cstdint 目标（21 步）+ 7 个 cxx14 cstdint 目标（15 步），含新增 `cxx14_test_cxx14_cstdint_cstdint_cxx14_type_attrs_test` |
| 3 | `ctest --test-dir .../build -R cstdint -j2 --output-on-failure` | **13/13 PASS**（unit 6、cxx14 7；0.05s） |
| 4 | 严格档新测试：`g++/clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -isystem third_party/googletest/include tests/cxx14/cstdint/cstdint_cxx14_type_attrs_test.cpp gt/libgtest_main-*.a gt/libgtest-*.a` | g++ `[  PASSED  ] 10 tests.`；clang++ `[  PASSED  ] 10 tests.` |
| 5 | 严格档既有 cxx14 cstdint：`constexpr_auto` 6、`align_attr_tls` 5、`exception_spec` 1、`odr_link`(+tu2) 4、`virtual_final` 4、`macro` 3 | **23/23 PASS** ×2 编译器（共 cxx14 cstdint 33/33） |
| 6 | `python3 tools/run_negative_tests.py --repo . --module cxx14 --cxx g++` / `--cxx clang++` | **25/25 PASS** 两次（新增 5 条在内；含 cstddef 1.1.10 4 条） |
| 7 | `python3 tools/run_negative_tests.py --repo . --module cstdint --cxx g++` / `--cxx clang++` | **7/7 PASS** ×2（既有 7 条未改） |
| 8 | `python3 tools/check_contract_refs.py --repo . --module cxx14` | 5 项 PASS（A/B 行 17、B 边界行 0、标记 166 个 / 39 文件） |
| 9 | `python3 tools/test_purity.py --repo . --module cxx14 --gate` 与 `python3 tools/test_purity.py --repo . --gate` | 均 16/16 PASS（首轮 R10/R11 违规见 §4.2，修正后通过） |
| 10 | `python3 tools/test_purity.py --repo . --module cstdint --gate` | 不支持该模块名（可选列表不含 cstdint）；cstdint 测试归 cxx14 口径，按 #9 计 |
| 11 | `python3 tools/check_test_includes.py --repo .` | PASS（1613 条 cxx14 include / 21 头；0 detail include） |
| 12 | `python3 tools/check_license_headers.py --repo .` | `total=1290 derived=68 self=1222 bad=0` |
| 13 | `python3 tools/layer_guard.py --repo .` | PASS（162 头，违规 0，悬空 0） |
| 14 | `python3 tools/platform_guard.py --repo .` | 10 项，FAIL 0 |
| 15 | `git diff --check`；`git diff --stat -- include/cxx14/cstdint.hpp include/cxx14/detail/platform/compiler/stdint*.hpp` | rc=0；源码 diff 为空（零改动） |
| 16 | i386/ABI 探针 `p_cstdint_attr.cpp`（g++/clang++ x64+`-m32`）×4、`p_macro.cpp`（既有 4 二进制） | 数字见 §2.2/§2.3；四组合一致 |
| 17 | 工作树落盘清单 | 仅新增：`tests/cxx14/cstdint/cstdint_cxx14_type_attrs_test.cpp`；`tests/negative/cxx14/neg_cstdint_*.cpp` ×5；本报告（其余为其它 worker 改动，未触碰） |

- 说明：`tests/unit/cxx14/cstdint_test.cpp` 等 6 个 unit 目标本轮未改、未在严格档单独重编（C++98 模式与 cstdint 1.1.10 类型属性审阅无关；ctest 13/13 覆盖其运行）；`tests/negative/cstdint/` 7 条为既有负向，本轮只复跑。`tests/cxx14/cstdint/cstdint_cxx14_type_attrs_test.cpp` 的 `CONTRACT: cxx14:18` 标记随 `--module cxx14` 对账，共 11 个标记。

## 8. 跨模块风险与遗留

- **共享写域协调**：`tests/cxx14/cstdint/`、`tests/negative/cxx14/`、`tests/unit/cxx14/` 为多模块共享目录；本轮只新增 `cstdint_*`/`neg_cstdint_*` 文件，未改 cstddef/cxx14 其它模块文件（既有 `neg_cstddef_*` 4 条属 cstddef 1.1.10 的交付，本轮未改）。`docs/test-contract/cxx14.md` 未改（§6 增量交 lead/umbrella 收口）；`docs/验证/1.1.10/README.md` 索引未改（由 lead/w118b-3 收口）。
- **type_traits 边界**：`is_pod`/`is_literal_type`/`is_final` 在 `cxx14::type_traits` 不提供（D/C 类）；本任务测试以宿主 `std::` oracle 对拍强制类型属性、负向仅用 `cxx14::is_same` 与语言级 `sizeof`/`static_assert`。若 type_traits 1.1.10 决定补 `is_pod` 等，可再迁移，非必须。
- **平台头**：`detail/platform/compiler/stdint.hpp`/`stdint_limits.hpp` 属共享平台后端（lead/T0 维护），本轮只读；旧平台兜底分支与 `__STDC_*_MACROS` 门控未改，B-14 维持；本轮未发现需修改点。
- **i386 证据口径**：i386 ABI 探针在本机以 `-m32` 运行，未在 centos6 或其它三元组重复；只作 ABI 值参考，不替代三机验证。
- **cstddef 合并依赖**：§6 的 §4 标题/计数按 cstddef 1.1.10 先合入（20 条）再叠加 cstdint（25 条）的口径；若合并顺序不同，以两份报告 §6 合计为准。
- **遗留**：无 P0/P1；B-17 已登记；契约增量待合并；1.1.10 三机/发布验证未执行（见 §9）。

## 9. 未执行声明与结论

- **未执行**：win11 4 配置（MSYS2 GCC/Clang、MSVC x64/x86）真实运行；macOS AppleClang/Homebrew GCC；centos6 GCC/Clang；三机 8 配置全量 ctest（1.1.10 尚未打 tag，按范围 §7.4 打 tag 前才做三机）；MSVC 行为未实测（含 C4324/C2718/C2719/C4244 类宿主告警，本模块未触达）；`docs/API分析/` 与 API 清单未检查/未更新；`cxx14.md` 未直接修改（增量见 §6）；`docs/验证/1.1.10/README.md` 未更新；`tests/negative/cstdint/` 既有 7 条只复跑未改；unit cstdint 严格档未单独重编。
- **结论**：cstdint 1.1.10 **P0=0 / P1=0 / P2=3 / 新增 B-17**；公开头零改动，类型属性矩阵与 5 条 C++14 负向将 28 别名的同型/标量属性/精确宽度/字符身份、least/fast/ptr/max 的宿主定义、55 宏的值/类型/符号性与跨 cstddef 同型（`SIZE_MAX`/`PTRDIFF_MAX`）等语义锁定；GCC 6.4 基准与宿主漂移已登记；全部本机真实命令结果如上（§7）。
