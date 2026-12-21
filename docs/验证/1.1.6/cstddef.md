# 1.1.6 cstddef 审计与整改报告（constexpr / auto / 返回类型）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.6（constexpr / auto / 返回类型） |
| 模块 | cstddef（`include/cxx14/cstddef.hpp` 52 行、`include/cxx14/detail/platform/compiler/stddef.hpp` 72 行；**本轮未修改**） |
| 参考 | C++14 N4140 [cstddef.syn]（`size_t`/`ptrdiff_t`/`max_align_t`/`offsetof`/`NULL`；`max_align_t` 为 C++11 起）；C11 7.19（尺寸类型 / `offsetof` / `NULL`）；GCC 6.4 `third_party/gcc-6.4/include/c++/6/cstddef` 与 `<stddef.h>`；libstdc++ 15；`docs/验证/1.1.5/cstddef.md`（1.1.5 基线） |
| 结论 | **P0 = 0（结构性 N/A：公开面无 constexpr / auto / 返回类型声明对象）**；P1-B = 4 项登记（2 项延续 + 2 项本轮）；P2 = 5；标准未规定/契约选择见 §4.2，沿用 1.1.5 §4.3 |
| 测试 | 新增 `tests/cxx14/cstddef/cstddef_constexpr_auto_cxx14_test.cpp`（704 行 / 1 TU / 6 TEST / 97 `static_assert` / 86 `EXPECT_*`）；`tests/cxx14/cstddef/` 合计 2 TU / 10 TEST；`tests/unit/cxx14/cstddef_*` 6 测试 TU + 2 include 顺序 TU + 1 支持头未改动；`tests/negative/cxx14/neg_cstddef_*` 2 项未改动 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）：新 TU 6/6 PASS（两编译器 0 告警）；独立 CMake 构建 `ctest -R cstddef` 8/8 PASS；include 顺序探针 8/8 PASS + 属性探针 `probe14.cpp` 两编译器编译通过；负向 2/2 PASS；purity / includes / license 门禁 PASS（§6） |

> 说明：本机为 Ubuntu 26.04.1 LTS x86_64（`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2`）；GCC 6.4 仅作仓库内源码对照（`third_party/gcc-6.4/`），未在本机运行；1.1.5 报告中的五机数据不在本轮复测范围。本轮结论只基于本机真实执行的命令（§6）。

## 1. 审计口径与范围

- 审计对象（2 个文件，共 124 行；公开入口 1 个 + detail 编译器轴后端 1 个）：
  - `include/cxx14/cstddef.hpp`（52 行）：`#include <cstddef>`（`:36`，宿主宏 `offsetof`/`NULL` 来源）、`#include <cxx14/detail/platform/compiler/stddef.hpp>`（`:38`）；`namespace cxx14` 下 2 条别名 `using ::std::ptrdiff_t;`（`:44`）、`using ::std::size_t;`（`:45`）与 1 条类型转发 `using detail::max_align_t;`（`:48`）。
  - `include/cxx14/detail/platform/compiler/stddef.hpp`（72 行）：`#include` compiler 轴 `types.hpp`/`version.hpp`（`:38-39`）；在 `cxx14::detail` 定义唯一用户声明类型 `max_align_t`（`:57-67`）：GNU/Clang 用 `struct __attribute__((aligned)) max_align_t`（`:60`），MSVC 用 `struct max_align_t`（`:58`），选择由 `#if CXX14_COMPILER_MSVC`（`:57`，compiler 轴后端允许的编译器归一化）完成；4 个公开标量成员 `long double`（`:63`）、`::cxx14::detail::platform::compiler::long_long`（`:64`）、`void *`（`:65`）、`void (*)()`（`:66`）。
- 公开面清单（与 1.1.5 一致，本轮逐项复核）：**2 个类型别名 + 1 个聚合 POD 类型 + 2 个宿主宏 = 5 项**。
  - `cxx14::size_t`、`cxx14::ptrdiff_t`：`using ::std::...` 同型转发（非新类型，保证与宿主 `std::size_t`/`std::ptrdiff_t`、容器 `size_type` 可互换）。
  - `cxx14::max_align_t`：4 公开标量成员的聚合 POD（`alignof` >= 任何受支持标量；GNU/Clang 无参 `__attribute__((aligned))`，MSVC 成员自然 ABI 最大对齐）。
  - `offsetof` / `NULL`：宿主 `<cstddef>` 的 C 标准宏透传，本头不造替代实现。
  - 不提供 `cxx14::nullptr_t`、`cxx14::byte`（C 类政策，1.1.5 已固化负向用例）。
- 判定口径（1.1.6 brief）：
  - **P0**：C++14 标准可/应 `constexpr` 且当前实现可常量求值却被静默去掉；返回类型可观察错误（const/volatile/引用/值/void/代理）；C++14 模式无法编译/常量求值失败或 `auto`/`decltype(auto)`/尾置返回推导错误；C++98 模式被破坏。
  - **P1-B**：C++98 无法表达的 C++14 语法/能力（`auto` 返回类型推导、`decltype(auto)`、尾置返回、多语句 `constexpr` 函数、`constexpr` 聚合对象），须写清标准要求、本库边界、替代写法、测试证据。
  - **P2**：测试/契约/文档补充与计数同步。
- 结构扫描（两头逐项正则计数）：`constexpr`=0、`auto`=0、`decltype`=0、尾置返回 `->`=0、`template`=0、`noexcept`=0、`throw`=0、`CXX14_DETAIL_CONSTEXPR`=0、`CXX14_DETAIL_NOEXCEPT`=0、用户声明函数=0；用户声明类型=1（`max_align_t` 聚合）、编译器归一化分支=1（`stddef.hpp:57`）。**公开面无任何类成员函数/构造函数/运算符/函数声明，不存在可携带 `constexpr` 限定符或返回类型的声明对象**；`CXX14_DETAIL_CONSTEXPR`（1.1.6 新增平台宏）在本模块无适用 API，未引入依赖。
- 属性族基线（C++14 [cstddef.syn]）：`<cstddef>` 只提供类型别名/聚合 POD/宏，标准不给任何函数/类/成员 `constexpr` 要求；本模块属性族的可观察面因此是：
  1. `size_t`/`ptrdiff_t` 都是整型（字面类型、trivially copyable），可在常量表达式中构造/比较、作 `constexpr` 变量/函数参数/返回类型/模板非类型实参，且与 `std::size_t`/`std::ptrdiff_t` 同型；
  2. `max_align_t` 是 POD/字面类型（C++14 聚合 + 平凡特殊成员），可 `constexpr` 聚合初始化（空/满参/拷贝）与由常量函数返回；`alignof`/`sizeof` 为整数常量表达式；
  3. `offsetof` 是 C 标准宏，结果类型为 `size_t`；在 GNU/Clang 下展开为 `__builtin_offsetof`（整数常量表达式），MSVC 下为取地址式宏（非常量表达式，B3）；
  4. 调用侧 `auto` / `const auto&` / `decltype(auto)` / `auto` 返回类型推导 / 尾置返回类型从公开别名、常量与 `offsetof` 推导出的结果，与 C++14 规则及 `std::` 对拍一致。
  本轮按 (1)(2)(3)(4) 四条在 C++14 标准模式下逐项锁定（§5）。

## 2. 规范清单与 API 矩阵

### 2.1 公开面

| 公开实体 | 实现位置 / 形态 | C++14 标准要求 | constexpr 适用性 | 返回类型 / auto 核对 | 结论 |
|---|---|---|---|---|---|
| `cxx14::size_t` | `cstddef.hpp:45` `using ::std::size_t;`（同型转发） | [cstddef.syn] 实现定义无符号整型，与 `sizeof` 同宽 | 无声明可标；字面整型 → 可进常量表达式/模板非类型实参 | 非声明，无返回类型/auto；调用侧 `auto`/`decltype(auto)` 推导对拍锁定（§5 用例 1/5/6） | 一致 |
| `cxx14::ptrdiff_t` | `cstddef.hpp:44` `using ::std::ptrdiff_t;`（同型转发） | [cstddef.syn] 实现定义有符号整型，同型指针相减结果类型 | 同上 | 同上 | 一致 |
| `cxx14::max_align_t` | `cstddef.hpp:48` 转发 → `stddef.hpp:57-67` 聚合 POD（4 公开标量成员 `:63-66`） | [cstddef.syn] POD 类型，对齐不弱于任何受支持标量（C++11 起） | 唯一用户声明类型：聚合 + 平凡特殊成员 + 字面类型 → 可 `constexpr` 聚合初始化/拷贝/常量函数返回；无成员函数可标 | 无函数/运算符返回类型可偏离；`auto`/`decltype(auto)`/尾置返回从 `max_align_t` 值/引用推导对拍锁定（§5 用例 2/5/6） | 一致（布局/对齐取值实现定义，B2） |
| `offsetof` | `cstddef.hpp:36` 宿主 `<cstddef>` 透传 C 标准宏 | C11 7.19.3 / C++14 [cstddef.syn]：C 标准宏，对标准布局类型可用；结果类型 `size_t` | 宿主宏；GNU/Clang 为整数常量表达式，MSVC 取地址式宏非常量表达式（B3） | 非声明，无返回类型/auto；`auto`/`decltype(auto)` 从 `offsetof` 推导为 `cxx14::size_t` 对拍锁定（§5 用例 3/6） | 一致（常量上下文可用性依赖宿主，B3） |
| `NULL` | `cstddef.hpp:36` 宿主 `<cstddef>` 透传 | [cstddef.syn] 实现定义空指针常量 | 宿主宏；本轮不单独新增断言（1.1.5 已锁定转发） | 非声明，无返回类型/auto | 一致（沿用 1.1.5） |
| `nullptr_t` / `byte` | 不提供 | `std::nullptr_t`（C++11）；`std::byte`（C++17） | 不适用 | 负向用例锁定不可见 | C 类政策（沿用 1.1.5 C-1/C-2） |

### 2.2 `max_align_t` 聚合与成员（`stddef.hpp:57-67`）

| 成员（声明行） | 类型 | 对齐来源 |
|---|---|---|
| `__cxx14_max_align_long_double`（`:63`） | `long double` | x86 扩展精度（GNU/Clang i386 布局对齐 4 / 首选 8） |
| `__cxx14_max_align_long_long`（`:64`） | `::cxx14::detail::platform::compiler::long_long` | 64 位整型（统一走 compiler 轴 `long_long`，避免 `-pedantic` 旧告警） |
| `__cxx14_max_align_void_pointer`（`:65`） | `void *` | 数据指针 |
| `__cxx14_max_align_function_pointer`（`:66`） | `void (*)()` | 函数指针（代码 ABI 对齐） |

- 对齐实现：GNU/Clang 无参 `__attribute__((aligned))`（i386 = 16、x86_64 = 16，过对齐对 POD 载体安全）；MSVC 成员自然 ABI 最大对齐（x86 = 8 / x64 = 8，与 MSVC `std::max_align_t` 一致）；归一化宏 `CXX14_COMPILER_MSVC` 位于 compiler 轴后端（`stddef.hpp:57`），业务头/公开头不吃平台分支。
- 类型性质：1 个聚合 POD（无用户声明构造/赋值/析构/成员函数/虚函数/基类）→ C++14 标准下为字面类型，可作 `constexpr` 聚合对象；`is_pod`/`is_standard_layout`/`is_trivially_copyable`/`is_literal_type` 全部成立（新 TU `static_assert`，§5）。
- 成员数/成员序/`sizeof`/对齐取值为实现定义（B2）；测试不锁 `sizeof`/成员数与 `std::max_align_t` 相同，只锁对齐 `>=` 各标量与 `std::max_align_t`、`sizeof % alignof == 0`、POD/字面类型性质。

### 2.3 C++14 标准模式对拍（新 TU `tests/cxx14/cstddef/cstddef_constexpr_auto_cxx14_test.cpp`，704 行；6 TEST / 97 `static_assert` / 86 `EXPECT_*`）

- 只经公开聚合头 `<cxx14/cstddef.hpp>` + 标准 oracle 头（`<cstddef>`/`<limits>`/`<type_traits>`）+ gtest 的 `<gtest/gtest.h>`；`-std=c++14`；无 `#if/#ifdef`、无平台/编译器/标准探测宏、无能力分档宏、无 `tests/support`/`CXX14_TEST_*`/`GTEST_SKIP`/`using namespace`。
- 结构（`TEST(CstddefConstexprAuto, ...)` 位于 `:363`、`:406`、`:452`、`:491`、`:548`、`:605`）：
  1. `AliasesAreHostTypesAndConstexprUsable`（`:363-404`）：`size_t`/`ptrdiff_t` 与 `::std::` 同型、cv 形态、字面/整型/有符号性、`constexpr` 变量与常量表达式算术、与宿主 `std::` 同型互换、`is_same<..., decltype(sizeof(int))>`/指针相减类型对拍。
  2. `MaxAlignTypeIsLiteralAndConstexprConstructible`（`:406-450`）：`is_literal_type`/`is_pod`；空/满参/拷贝/常量函数返回的 `constexpr max_align_t` 对象；`alignof >= long double/long long/void*/函数指针/std::max_align_t/size_t/ptrdiff_t`；`sizeof % alignof == 0`；运行期聚合/值初始化同尺寸对齐。
  3. `MaxAlignAlignmentAndOffsetofForwarding`（`:452-489`）：`offsetof` 透传 + 标准布局聚合 `offset_probe` 的 `lead/aligned/tail` 偏移语义；偏移与实际对象布局一致（运行期）；`auto` 从 `offsetof` 推导为 `cxx14::size_t`；`aligned` 地址满足对象对齐。
  4. `ConstexprFunctionsWithLoopsAndBranches`（`:491-546`）：C++14 多语句/循环/分支 `constexpr` 函数（`count_set_bits` `:55`、`clamp_diff`、`diff_to_size`、`make_align`）；位计数（0/0xAA/全 1）、夹取（低/高/区间内）、负值归一、聚合常量返回，编译期与运行期结果一致。
  5. `AutoAndTrailingReturnDeductionOnSizeTypes`（`:548-603`）：`auto` 返回类型推导、尾置返回类型、`decltype(auto)` 的调用侧静态类型对拍（`size_sum` `:90`、`size_mul_trailing`、`diff_abs`、`diff_to_size_trailing`、`anchor_copy` `:112`、`anchor_cref`、`make_align_value` `:123`、`make_align_full`）；`auto` 从常量返回值去顶层 const、`auto&`/`const auto&` 绑定、引用返回去引用。
  6. `DecltypeAutoDeductionOnSizeAndAlignTypes`（`:605-704`）：`auto`/`const auto&`/`auto&` 从 `constexpr` 常量与 `offsetof` 推导；`decltype(auto)` 对括号左值 → `const&`/`&`、非括号 id → 值、按值 `max_align_t` 形参 → 值；通用 helper（`decay_copy`/`as_lvalue`/`as_cref` `:173-188`）三方对照。
- 编译期断言分组（命名空间作用域 64 条，`TEST` 内 33 条）：6.1 别名同型/cv（`:202-214`）；6.2 字面/整型/有符号性（`:216-228`）；6.3 `max_align_t` 字面/POD/标准布局/平凡（`:230-244`）；6.4 对齐常量（`:246-266`）；6.5 常量聚合初始化与常量函数返回（`:268-276`）；6.6 常量函数循环/分支/极限（`:278-301`）；6.7 `auto` 返回/尾置返回静态类型（`:303-319`）；6.8 `decltype(auto)` 推导（`:321-331`）；6.9 helper 推导（`:333-343`）；6.10 `offsetof` 透传结果类型/标准布局/对齐（`:345-356`）。
- 测试侧修正登记：首次编译时 clang++ 严格档（`-pedantic-errors`）报 `alignof(runtime_full)` 为 GNU 扩展（`ISO C++ does not allow 'alignof' with a non-type [-Wpedantic]`）；已改为 `alignof(decltype(runtime_full))`（C++11 合法形式），非弱化断言。

### 2.4 既有 C++98 单测与既有 C++14 TU（未改动）

- `tests/cxx14/cstddef/cstddef_cxx14_a5_nothrow_test.cpp`（431 行；4 TEST / 31 EXPECT / 84 条可执行 `static_assert`，源文件 85 处含 `:45` 注释）：1.1.5 新增，已含 `constexpr M empty = {}; constexpr M full = {1.0L, 2LL, nullptr, nullptr};`、`noexcept(...)` 表达式对拍、`is_nothrow_*` 族对拍与 `alignof` 常量断言（1.1.5 §2.2）；本轮未改动、重新构建运行通过。
- `tests/unit/cxx14/cstddef_*`（6 测试 TU + 2 include 顺序辅助 TU + `support_cstddef.hpp`；34 TEST / 237 EXPECT / 0 `static_assert`）：覆盖宿主同型/cv 身份、const/volatile 可用、POD、对齐、堆/静态对象 ABI 对齐、`offsetof` 透传、include 顺序共存（1.1.5 §2.3）；本轮未改动、重新构建运行通过。
- `tests/negative/cxx14/neg_cstddef_nullptr_t_not_exported.cpp`、`neg_cstddef_byte_not_exported.cpp`：C 类负向（`cxx14::nullptr_t`/`cxx14::byte` 必须编译失败）；本轮未改动、重新运行 2/2 PASS（两编译器）。

## 3. P0 判定与修复

- **P0 = 0，两个头文件 0 改动**。逐项理由：
  1. **constexpr**：C++14 [cstddef.syn] 与 GCC 6.4 / libstdc++ 15 均只声明 `size_t`/`ptrdiff_t` 别名、`max_align_t` 聚合与宏，无任何可标注 `constexpr` 的函数/成员/构造；当前实现两头 `constexpr` 出现 0 次，不存在"标准要求或可常量求值却被静默去掉"的接口，也不存在"标准无而实现多标"的项。`max_align_t` 的 `constexpr` 可用性由"字面类型 + 聚合"语言性质保证（本轮新 TU 以 `static_assert` 与 `constexpr` 对象/函数证明）。
  2. **返回类型**：公开面 0 个函数/成员/运算符，无返回类型可偏离；`cstddef.hpp` 只做 `using` 转发（`:44-48`），`stddef.hpp` 只定义 1 个聚合 POD（`:57-67`），别名与宿主 `std` 同型（1.1.5 已逐项 `is_same`，本轮新 TU 复核 cv 身份、`sizeof` 结果类型与指针相减结果类型）。
  3. **auto / decltype(auto) / 尾置返回**：两头 0 处 `auto`/`decltype`/尾置返回/成员函数；不存在公开 API 上推导错误。调用侧的推导（`auto` 变量/`auto&`/`const auto&`、`decltype(auto)` 引用与值、`auto` 返回/尾置返回/引用返回函数、`offsetof` 表达式）按 C++14 规则由新 TU 逐项锁定（§5 用例 5/6）。
  4. **C++14 模式可编译/可常量求值**：新 TU 以 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors` 在 g++ 15.2.0 与 clang++ 22.1.2 下均 0 告警、6/6 PASS（§6）；97 条 `static_assert` 编译期求值通过（含 `offsetof` 仅以 `decltype` 参与类型断言，运行期求值偏移值，保 MSVC 可移植）。
  5. **C++98 未被破坏**：本轮无库改动；既有 `tests/unit/cxx14/cstddef_*` 6 测试 TU 未改、`ctest -R cstddef` 通过；另以 4 个 include 顺序探针（`cxx14/cstddef.hpp` 先/`<cstddef>` 先，C++14 与 C++98 两档，g++/clang++）验证 8/8 PASS（§6）。
- 排除项：1.1.5 的 P0=0 结论与 B-1…B-4 / C-1、C-2 登记已在基线中，非本轮改动；`max_align_t` 4 成员布局与无参 `__attribute__((aligned))` 为 1.1.4 既有实现（B13），与属性族正交，本轮不改。

## 4. P1-B 登记与标准未规定/契约选择

### 4.1 P1 / B（登记，不改）

| 编号 | 形态 | 标准要求 | 本库处置 / 边界 | 替代写法 | 证据 |
|---|---|---|---|---|---|
| B1（延续 1.1.5 B-3/B-4 的语言级边界） | C++98 无 `constexpr` / `auto` 返回类型推导 / `decltype(auto)` / 尾置返回 / 多语句 `constexpr` 函数 / `constexpr` 聚合对象 | C++14 起支持上述语法与 `constexpr` 函数体放宽；C++98 语言中不存在这些关键字/语法 | 公开头保持纯 C++98 可解析（两头 `constexpr`/`auto`/`decltype`/`->` 均 0 处）；C++14 专属语法仅出现在 `tests/cxx14/cstddef/` TU（`-std=c++14` 单 TU 承载）；本模块 0 个用户声明函数/类，**无 `CXX14_DETAIL_CONSTEXPR` 适用 API** | C++98 侧：显式类型名/`const` 变量/运行期聚合初始化与值初始化；C++14 侧：直接 `constexpr`/`auto`/`decltype(auto)` | 新 TU（6 TEST / 97 `static_assert`）；既有 `cstddef_cxx14_a5_nothrow_test.cpp` 与 C++98 单测 6 TU（§6） |
| B2（延续 1.1.5 B-2 的 C++14 属性面） | `max_align_t` 成员数、成员序、`sizeof`、对齐取值为实现定义（含 GNU/Clang `__attribute__((aligned))` 与 MSVC 自然 ABI 差异） | [cstddef.syn] 只要求 POD，且对齐不弱于任何受支持标量 | 4 公开标量成员固定；GNU/Clang 无参 `__attribute__((aligned))`（i386/x86_64 = 16），MSVC 自然 ABI（x86/x64 = 8，与 MSVC `std::max_align_t` 一致）；测试不锁布局与 std 相同，只锁 POD/字面类型、对齐 `>=` 标量与 `std::max_align_t`、`sizeof % alignof == 0` | 需要"最严标量首选对齐"的调用方改用 `cxx14::alignment_of` | 新 TU 静态断言 6.3/6.4（`:230-266`）与用例 2（`:406-450`）；ABI 限制见 1.1.5 §4.3 |
| B3（本轮新增） | `offsetof` 的整数常量表达式可用性依赖宿主 C 宏 | C11 7.19.3 / C++14 [cstddef.syn] 要求 `offsetof` 对标准布局类型可用，但未要求其结果可在 C++ 常量表达式中求值 | 原样透传宿主宏（不造替代实现）：GNU/Clang 为 `__builtin_offsetof`（整数常量表达式，可进 `static_assert`/`constexpr`）；MSVC 为取地址式宏 `((size_t)&(...))`（C++ 非常量表达式）。共享测试只在**运行期**求值 `offsetof`，编译期仅以 `decltype(offsetof(...))` 断言结果类型为 `size_t` | 需要编译期偏移常量的 GNU/Clang 代码可直接 `static_assert(offsetof(...))`；MSVC 侧改运行期计算或 `alignof`/布局断言 | 新 TU 用例 3（`:452-489`，运行期偏移与 `decltype` 断言 `:353-356`）；`probes_cstddef/probe14.cpp`（含 `static_assert(offsetof(...) ...)`，g++/clang++ 严格档编译通过） |
| B4（延续 1.1.5 C-1/C-2 的 C 类政策，本轮属性族视角登记） | `cxx14::nullptr_t` 不提供；`cxx14::byte` 不提供 | `std::nullptr_t` 为 C++11 字面类型（`nullptr` 语义载体）；`std::byte` 为 C++17 `enum class` | C++98 单标准不做语言版本分支/伪模拟；标准模式下由宿主 `std::` 提供；负向用例锁定 `cxx14::` 不可见 | 需要 `nullptr_t`/`byte` 时在 C++11+ 模式直接用 `std::nullptr_t`/`std::byte` | 1.1.5 §2.4；本轮负向 2/2 PASS（§6） |

- 说明：`CXX14_DETAIL_CONSTEXPR` 在 C++98/C++11 档为空、C++14+ 为 `constexpr`（`constexpr_spec.hpp`，lead 1.1.6 平台改动）；本模块无适用 API，不构成依赖。

### 4.2 标准未规定 / 契约选择登记

| 项 | 标准状态（C++14） | 本库选择 / 依据 |
|---|---|---|
| `max_align_t` 成员数、成员序、`sizeof` | 实现定义（[cstddef.syn] 只要求 POD 且对齐不弱于任何标量） | 4 公开标量成员固定为 `long double`/`long long`/`void*`/函数指针；新 TU 不比较 `sizeof`/成员数与 `std::max_align_t`，只锁 `alignof` 下界与 POD/字面类型性质（沿用 1.1.5 §4.3） |
| `max_align_t` 对齐取值 | 实现定义（i386 下 `long long`/`double` 布局对齐 4 而首选 8；std 取最大对齐） | GNU/Clang 无参 `__attribute__((aligned))`；MSVC 自然 ABI；`CXX14_COMPILER_MSVC` 在 compiler 轴归一化；测试以 `alignof(M) >= alignof(std::max_align_t)` 与标量下界对拍 |
| `cxx14::size_t`/`ptrdiff_t` 与 `std::` 同一类型 | 标准只规定 `std::size_t` 为 `<cstddef>` 中实现定义的无符号类型（与 `sizeof` 同宽） | 直接 `using ::std::size_t`/`::std::ptrdiff_t`（非新类型，保证与宿主/容器 `size_type` 可互换）；新 TU 以 `is_same`/cv 身份/`decltype(sizeof(int))`/指针相减类型对拍 |
| `offsetof` / `NULL` 来源 | `offsetof` 为 C 标准宏（C++14 要求对标准布局类型可用）；`NULL` 由 `<cstddef>` 宿主定义（实现定义空指针常量） | 原样透传宿主宏（`cstddef.hpp:36`）；无自造替代实现；`offsetof` 编译期常量上下文可用性按宿主分档（B3） |
| `max_align_t` 聚合初始化形式 | C++14 聚合只允许花括号列表/值初始化（无括号聚合初始化） | `constexpr M empty = {}; constexpr M full = {1.0L, 2LL, nullptr, nullptr};` 与 `M()` 值初始化；`constexpr M copy = full;`；常量函数返回聚合 |
| `constexpr` 聚合对象仅 C++14 可写 | C++98 无 `constexpr`（语言级） | C++98 单测对应项为运行期聚合初始化/值初始化/拷贝/赋值；C++14 专属语法只在 `tests/cxx14/` TU |
| `max_align_t` 局部数组/栈对象对齐 | 编译器/ABI 保证，标准不额外规定 | 不假设局部数组对齐覆盖对象对齐；ABI 对齐证据以堆/静态存储验证（1.1.5 §4.3；本轮未改） |

## 5. P2 与测试整改

- **P2-1 新增 C++14 属性族对拍 TU**：`tests/cxx14/cstddef/cstddef_constexpr_auto_cxx14_test.cpp`（704 行；GLOB 自动注册，未改 `tests/CMakeLists.txt`；标签沿用 `cxx14_public;cxx14_std14;cxx14_module_cstddef`）。仅 include 公开聚合头 `<cxx14/cstddef.hpp>` + 标准 oracle 头（`<cstddef>`/`<limits>`/`<type_traits>`）+ `<gtest/gtest.h>`；无 `#if/#ifdef`、无 `tests/support`/`CXX14_TEST_*`/`GTEST_SKIP`/`using namespace`/`cxx14::detail::`。
  - 6 个 `TEST(CstddefConstexprAuto, ...)`（`:363`、`:406`、`:452`、`:491`、`:548`、`:605`），97 条 `static_assert` + 86 条 `EXPECT_*`（71 `EXPECT_EQ`、11 `EXPECT_GE`、1 `EXPECT_GT`、1 `EXPECT_LT`、2 `EXPECT_TRUE`）；用例/断言明细见 §2.3。
  - 覆盖 1.1.5 未锁定的属性面：`max_align_t` 常量聚合（空/满参/拷贝/常量函数返回）、C++14 循环/分支 `constexpr` 函数、别名/常量/`max_align_t`/`offsetof` 上的 `auto` 返回/尾置返回/`decltype(auto)` 推导、`auto`/`auto&`/`const auto&` 形态、`offsetof` 结果类型与运行期偏移、return-type 推导三方对照。
- **P2-2 契约计数同步（写范围外，已由 worker-7 task-124 同步）**：`docs/test-contract/cxx14.md:10` 原将 `include/cxx14/cstddef.hpp` 记为 46 行、`tests/cxx14/cstddef/` 记 1 TU；现契约已同步为 52 行、`tests/cxx14/cstddef/` 2 TU（`:13` 记 `cstdint 3 TU、cstddef 2 TU`），且契约表第 19 项（`docs/test-contract/cxx14.md:56`）"测试证据"列已补列 `cxx14/cstddef/cstddef_constexpr_auto_cxx14_test.cpp` 用例；`cstddef` 无独立契约文件（`check_contract_refs.py --module cstddef` 报"未知模块"，契约并入 `docs/test-contract/cxx14.md`）。
- **P2-3 负向用例**：`tests/negative/cxx14/` 已有 `neg_cstddef_nullptr_t_not_exported.cpp`、`neg_cstddef_byte_not_exported.cpp`（1.1.5 新增）；本轮未改、重新运行 2/2 PASS（g++/clang++，§6）；按 brief 1.1.6 不改负向用例（1.1.11 专门修订），不新增。
- **P2-4 测试注册与门禁**：新 TU 经 `tests/CMakeLists.txt` 的 GLOB 自动注册（独立构建中目标 `cxx14_test_cxx14_cstddef_cstddef_constexpr_auto_cxx14_test` 出现并运行），无需修改共享 `tests/CMakeLists.txt` 或 `tests/cxx14/README.md`。
- **P2-5 本报告**：`docs/验证/1.1.6/cstddef.md`；同时更正本轮前序交付 `docs/验证/1.1.6/cstdint.md` 中本机系统版本笔误（Ubuntu 24.04 → 26.04.1 LTS，以 `lsb_release -ds` 实测为准，见该报告环境行）。

## 6. 验证与证据

- 环境：`Ubuntu 26.04.1 LTS` x86_64（`uname -m` = `x86_64`）；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`；`Ubuntu clang version 22.1.2 (1ubuntu1)`（clang 默认使用 libstdc++ 15）；分支 `ver116/integration`。独立构建/编译路径 `/tmp/cxx14-116-build-worker6/`（自编 gtest 对象 `obj/gtest-all.o`、`obj/gtest_main.o`；CMake 构建同目录），未触碰共享 `build-1.1.6`，未与其它 worker 并发跑全量构建。
- 新 TU（g++，严格档）：
  `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Ithird_party/googletest/include -Ithird_party/googletest -c tests/cxx14/cstddef/cstddef_constexpr_auto_cxx14_test.cpp -o /tmp/cxx14-116-build-worker6/obj/cstddef_test_g++.o`（rc=0，0 告警）→ 链接 `gtest-all.o`+`gtest_main.o` → `/tmp/cxx14-116-build-worker6/cstddef_test_g++` → **6 tests from 1 test case, 6 PASSED**（exit 0）。
- 新 TU（clang++，同一命令换 `clang++`）：编译 rc=0（0 告警）→ `/tmp/cxx14-116-build-worker6/cstddef_test_clang++` → **6 tests, 6 PASSED**（exit 0）。首次编译曾报 `-Werror,-Wgnu-alignof-expression`（`alignof(runtime_full)`），修正为 `alignof(decltype(runtime_full))` 后通过。
- 独立 CMake 构建（worker 自建，不共享）：
  `cmake -S . -B /tmp/cxx14-116-build-worker6`（默认生成器/编译器 g++ 15.2.0；`CXX14_ENABLE_CXX14_TESTS=AUTO` → `CXX14_STD14_TESTS_ENABLED=TRUE`）→ 构建 8 个 cstddef 目标（2 个 C++14 TU 目标 + 6 个 unit 目标，其中 `cxx14_test_unit_cxx14_cstddef_test` 含 host_first/lib_first 两个 TU）→ `ctest --test-dir /tmp/cxx14-116-build-worker6 -R cstddef -j4 --output-on-failure` → **8/8 PASS**（0 fail，0.03 s）：
  - unit：`cxx14_test_unit_cxx14_cstddef_const_test`、`_implicit_test`、`_nothrow_test`、`_ref_test`、`_special_members_test`、`_test`（6/6）；
  - cxx14：`cxx14_test_cxx14_cstddef_cstddef_constexpr_auto_cxx14_test`（新）、`cxx14_test_cxx14_cstddef_cstddef_cxx14_a5_nothrow_test`（2/2）。
  - 注：首次 `ctest -R cstddef` 时除已单独构建的新 TU 目标外其余 7 个目标尚未构建（显示 `Not Run`）；随后构建全部 8 个 cstddef 目标并重跑得到 8/8 PASS。
- include 顺序与属性探针（`/tmp/cxx14-116-build-worker6/probes_cstddef/`，不入库）：
  - `lib_first14.cpp`（C++14：`<cxx14/cstddef.hpp>` 先 + `<cstddef>` 后）、`std_first14.cpp`（C++14：std 先）；
  - `lib_first98.cpp`（C++98：`<cxx14/cstddef.hpp>` 先 + `<stddef.h>` 后）、`std_first98.cpp`（C++98：std 先）；
  - `probe14.cpp`（C++14 属性探针：`is_literal_type`/`is_pod`/`is_standard_layout`、`alignof >= ` 标量与 `std::max_align_t`、`offsetof(...)` 进 `static_assert`、`constexpr max_align_t` 聚合、`auto` 返回/尾置/`decltype(auto)`）。
  - 每文件 × `g++`/`clang++`，C++14 探针用 `-std=c++14`、C++98 探针用 `-std=c++98`，统一 `-O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude` 编译并运行 → **include 顺序 8/8 PASS**（rc=0，0 告警）；`probe14.cpp` 两编译器编译 0 告警通过（其 `main` 以算术值 31 返回，属探针自检返回值非断言失败；常量断言全部编译期通过）。`lib_first98.cpp` 早期 `-Werror=type-limits` 的 `off >= 0` 比较已改为 `off >= 1` 后通过（非弱化：恒真无符号比较无信息量）。
- 负向（cstddef 相关 2 项，未改动）：`python3 tools/run_negative_tests.py --repo . --module cxx14 --filter cstddef --cxx g++` 与 `--cxx clang++` → 各 **2/2 PASS**（`neg_cstddef_nullptr_t_not_exported.cpp`、`neg_cstddef_byte_not_exported.cpp`）。
- 门禁（仓库工具真实执行）：
  - `python3 tools/test_purity.py --repo . --gate` → **rc=0**，16 项 FAIL 0（A/C/B 均 0）；
  - `python3 tools/check_test_includes.py --repo .` → **PASS**（1205 条 cxx14 include、0 条细粒度/detail include、0 个 detail 测试目录）；
  - `python3 tools/check_license_headers.py --repo .` → `total=925 derived=68 self=857 bad=0`；
  - `python3 tools/check_contract_refs.py --repo . --module cstddef` → 未知模块（无独立契约文件，契约第 19 项在 `docs/test-contract/cxx14.md:56`，故未单独运行模块级契约标记检查）。
- 变更范围核对：`git diff --stat -- include/cxx14/cstddef.hpp include/cxx14/detail/platform/compiler/stddef.hpp` 为空（两头 0 改动）；`git status --short` 仅见新增 `tests/cxx14/cstddef/cstddef_constexpr_auto_cxx14_test.cpp` 与本报告 `docs/验证/1.1.6/cstddef.md`。
- **未执行**：全量 ctest / 全量构建（留给 lead 统一集成，避免与其它 worker 争用 `build-1.1.6`）；MSVC / 32 位 / ARM / 五机验证不在本轮 worker 范围；GCC 6.4 实机编译未做（仅源码对照）；`max_align_t` 的 MSVC 分支（`stddef.hpp:57-58`）本机未触发，沿用 1.1.5 结论。
- 变更文件：新增 `tests/cxx14/cstddef/cstddef_constexpr_auto_cxx14_test.cpp`、`docs/验证/1.1.6/cstddef.md`；库文件 0 改动。

## 7. 跨模块、风险与交接

- 无共享平台头/根文档改动；未触碰 `detail/platform/**`（除本模块已审计的 `stddef.hpp`，未改）、`cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、README/CHANGELOG、`docs/test-contract/**`。
- 合并注意：
  1. 新 TU 依赖 `tests/CMakeLists.txt` 的 GLOB 自动注册，集成前重新 configure 即可出现 `cxx14_test_cxx14_cstddef_cstddef_constexpr_auto_cxx14_test` 目标；本 worker 已在独立构建验证该目标可注册、可构建、可运行；若 lead 固定目标清单，需在集成时确认。
  2. 本模块无 `constexpr`/`auto`/返回类型适配点，不随 `constexpr_spec.hpp` 或平台宏改动；勿因 1.1.6 流水线而给 cstddef 误加 `constexpr`（无声明可标）。
  3. 新 TU 的跨平台断言口径：别名对拍 `std` 同型；`max_align_t` 只锁 POD/字面类型 + 对齐下界（不锁布局/`sizeof` 与 std 相同）；`offsetof` 仅运行期求值偏移、编译期只锁 `decltype` 类型，避免 MSVC 取地址式宏导致 `static_assert` 不可移植；`alignof` 只作用于类型（`alignof(decltype(obj))`）避免 `-Wpedantic` 报 GNU 扩展。32 位/ARM/MSVC 未在本机验证，断言按标准规则书写，跨平台验证时如遇实现差异应按"标准允许/实现定义"处理，不要弱化。
  4. 新 TU include 宿主 `<cstddef>` 作为 oracle（仅测试侧；库头 `cstddef.hpp:36` 本就包含宿主 `<cstddef>`）；未在 C++98 档编译（C++14 专属 TU，由 `-std=c++14` 单 TU 承载）。
- 契约/文档债（P2-2）：`docs/test-contract/cxx14.md:10` 的 cstddef 行数（46→52，cstdint 94→100）与 `tests/cxx14/cstddef/` TU 计数（1→2）已由 worker-7 task-124 同步（`:56` #19 证据列亦补列 cxx14 用例）；不影响本轮代码与测试结论。
- 1.1.7 线索：cstddef 的 constexpr/auto/返回类型面已闭合（P0=0，结构性 N/A）；遗留仅为 B1（C++98 语言级边界）、B2（`max_align_t` 布局/对齐实现定义）、B3（`offsetof` 常量表达式可用性依赖宿主）、B4（`nullptr_t`/`byte` C 类政策）与文档计数同步。若 1.1.7 后 cstddef 新增公开函数/类（如分配器、`byte` 类设施），需按 `CXX14_DETAIL_CONSTEXPR` 与返回类型规范重新审计。

## 8. 整改历史

- 本轮（1.1.6）首次交付：只读审计两头（124 行 / 5 项公开面）完成，确认 P0=0、两头未改；新增 C++14 属性族对拍 TU（1 TU / 6 TEST / 97 `static_assert` / 86 `EXPECT_*`）、include 顺序与属性探针（8/8 PASS + `probe14` 两编译器编译通过）、独立构建 `ctest -R cstddef` 8/8 PASS、负向 2/2 PASS、purity/includes/license 门禁 PASS；P2 契约计数同步（已由 worker-7 task-124 落实）；上述命令全部在本机真实执行。
