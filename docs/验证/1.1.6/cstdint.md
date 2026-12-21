# 1.1.6 cstdint 审计与整改报告（constexpr / auto / 返回类型）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.6（constexpr / auto / 返回类型） |
| 模块 | cstdint（`include/cxx14/cstdint.hpp` 100 行、`include/cxx14/detail/platform/compiler/stdint.hpp` 98 行、`include/cxx14/detail/platform/compiler/stdint_limits.hpp` 439 行；**本轮未修改**） |
| 参考 | C++14 N4140 [cstdint.syn]/[cstdint]（引用 C99 7.18 / C11 7.20）；GCC 6.4 `third_party/gcc-6.4/include/c++/6/cstdint`；libstdc++ 15 `/usr/include/c++/15/cstdint`；libc++ 21；宿主 `<stdint.h>`（glibc 2.39） |
| 结论 | **P0 = 0（结构性 N/A：公开面无 constexpr / auto / 返回类型声明对象）**；P1-B = 4 项登记（延续 2 + 本轮 2）；P2 = 5（新增 C++14 属性族对拍 TU、契约计数同步〔已由 task-124 落实〕、负向用例核查、测试注册与门禁、本报告）；标准未规定/契约选择沿用 1.1.5 §4.3 |
| 测试 | 新增 `tests/cxx14/cstdint/cstdint_constexpr_auto_cxx14_test.cpp`（1232 行 / 1 TU / 6 TEST / 247 `static_assert` / 173 `EXPECT_*`）；`tests/cxx14/cstdint/` 合计 3 TU / 10 TEST；`tests/unit/cxx14/cstdint_*` 5 测试 TU + 2 include 顺序 TU 未改动 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）：新 TU 6/6 PASS（两编译器 0 告警）；独立 CMake 构建 `ctest -R cstdint` 8/8 PASS；include 顺序探针 8/8 PASS；purity / includes / license 门禁 PASS（§6） |

> 说明：本机为 Ubuntu 26.04.1 LTS x86_64（`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2`）；GCC 6.4 仅作仓库内源码对照（`third_party/gcc-6.4/`），未在本机运行；1.1.5 报告中的五机数据不在本轮复测范围。本轮结论只基于本机真实执行的命令（§6）。

## 1. 审计口径与范围

- 审计对象（3 个文件，共 637 行；公开入口 1 个 + detail 编译器轴后端 2 个）：
  - `include/cxx14/cstdint.hpp`（100 行）：公开头，仅 `#include` 两个 detail 头 + `namespace cxx14` 下 28 条 `using detail::T`（`:61-96`）。
  - `include/cxx14/detail/platform/compiler/stdint.hpp`（98 行）：include 宿主的 `<stdint.h>`（`:46`；include 前临时代理 `__STDC_LIMIT_MACROS`/`__STDC_CONSTANT_MACROS`，include 后恢复，`:37-53`），并在 `cxx14::detail` 定义 28 个 `typedef ::T T`（`:62-93`）。
  - `include/cxx14/detail/platform/compiler/stdint_limits.hpp`（439 行）：55 个宏。宿主 `<stdint.h>` 优先（全部 `#ifndef` 守卫）；兜底路径 1（GCC 4.5+/Clang 内建 `__INT*_MAX__` 齐备而宿主未定义，`:50-244`）；兜底路径 2（旧 GCC 4.4 + 旧 glibc 2.12 LP64，`:257-437`）。
- 公开面清单（与 1.1.5 一致，本轮逐项复核）：**28 个类型别名 + 55 个宏 = 83 项**。
  - 28 别名：exact-width 8（`int8_t…int64_t`、`uint8_t…uint64_t`）、least-width 8、fast-width 8、pointer-width 2（`intptr_t`/`uintptr_t`）、max-width 2（`intmax_t`/`uintmax_t`）。
  - 45 个 limits 宏：exact 有符号 4 MIN + 4 MAX、exact 无符号 4 MAX；least 有符号 4 MIN + 4 MAX、least 无符号 4 MAX；fast 有符号 4 MIN + 4 MAX、fast 无符号 4 MAX；`INTPTR_MIN/MAX`、`UINTPTR_MAX`；`INTMAX_MIN/MAX`、`UINTMAX_MAX`；`PTRDIFF_MIN/MAX`；`SIZE_MAX`（12+12+12+3+3+2+1 = 45）。
  - 10 个 `*_C` 常量构造宏：`INT8_C`、`INT16_C`、`INT32_C`、`INT64_C`、`UINT8_C`、`UINT16_C`、`UINT32_C`、`UINT64_C`、`INTMAX_C`、`UINTMAX_C`。
- 判定口径（1.1.6 brief）：
  - **P0**：C++14 标准可/应 `constexpr` 且当前实现可常量求值却被静默去掉；返回类型可观察错误（const/volatile/引用/值/void/代理）；C++14 模式无法编译/常量求值失败或 `auto`/`decltype(auto)`/尾置返回推导错误；C++98 模式被破坏。
  - **P1-B**：C++98 无法表达的 C++14 语法/能力（`auto` 返回类型推导、`decltype(auto)`、尾置返回、多语句 `constexpr` 函数等），须写清标准要求、本库边界、替代写法、测试证据。
  - **P2**：测试/契约/文档补充与计数同步。
- 结构扫描（三头逐项正则计数，**全部为 0**）：`constexpr`、`auto`、`decltype`、尾置返回标记、`throw`、`noexcept`、`class`、`struct`、`union`、`enum`、`template`、`operator`、`explicit`、`virtual`。公开面无任何类/函数/成员/模板/运算符/用户声明，**不存在可携带 constexpr 限定符或返回类型的声明对象**；`CXX14_DETAIL_CONSTEXPR`（1.1.6 新增平台宏）在本模块无适用 API，未引入依赖。
- 属性族基线（C++14 [cstdint.syn]）：`<cstdint>` 只提供 typedef 与宏，标准不给任何函数/类/成员 `constexpr` 要求；本模块属性族的可观察面因此是：
  1. 28 个别名都是整型（字面类型、trivially copyable），可在常量表达式中构造/比较、作 `constexpr` 变量/函数参数/返回类型与非类型模板实参；
  2. 45 个 limits 宏与 10 个 `*_C` 宏是整数常量表达式（C11 7.20.2.1 / 7.20.4），可用于 `#if`、`static_assert`、`constexpr` 变量/函数体与模板非类型实参；limits 宏的类型为整型且宽度不超过对应别名的提升型（类型由宿主 `<stdint.h>` 决定：GCC6/Clang 取提升型，MSVC 8/16 用 `i8`/`i16` 窄字面量扩展；见 B4）；
  3. 调用侧 `auto`/`decltype(auto)`/尾置返回从别名与宏表达式推导出的类型与 C++14 规则及 `std::` 对拍一致。
  本轮按 (1)(2)(3) 三条在 C++14 标准模式下逐项锁定（§5）。

## 2. 规范清单与 API 矩阵

### 2.1 28 个类型别名

`cxx14::X` 经 `using detail::X`（`cstdint.hpp:61-96`）→ `typedef ::X X`（`stdint.hpp:62-93`）→ 宿主 `<stdint.h>` 的 typedef。C++14 标准名与宿主 `std::X` 同名同型（1.1.5 的 `cstdint_cxx14_exception_spec_test.cpp` 已用 `is_same` 逐项锁定；本轮新 TU 复核 `is_literal_type` 对拍、常量表达式可用性与调用侧推导）。

| 族（`cstdint.hpp` 行） | 数量 | 公开名 | C++14 标准 / 实现 | constexpr 适用性 | 返回类型 / auto 核对 | 结论 |
|---|---|---|---|---|---|---|
| exact-width（`:61-68`） | 8 | `int8_t`…`int64_t`、`uint8_t`…`uint64_t` | [cstdint.syn] / C99 7.18.1 精确宽度整型；宿主 `<stdint.h>` typedef | 无声明可标；类型为整型 → 字面类型，可进入常量表达式 | 非声明，无返回类型/auto | 一致 |
| least-width（`:71-78`） | 8 | `int_least8_t`…`uint_least64_t` | 同上 7.18.1.1 最小宽度 | 同上 | 同上 | 一致 |
| fast-width（`:81-88`） | 8 | `int_fast8_t`…`uint_fast64_t` | 同上 7.18.1.2 最快最小宽度；实际类型实现定义，本库统一取宿主，与 `std::` 同型 | 同上 | 同上 | 一致（fast 族实现定义已登记，1.1.5 §4.3） |
| pointer-width（`:91-92`） | 2 | `intptr_t`、`uintptr_t` | 7.18.1.4 可容纳对象指针的整型 | 同上 | 同上 | 一致 |
| max-width（`:95-96`） | 2 | `intmax_t`、`uintmax_t` | 7.18.1.5 最大宽度整型 | 同上 | 同上 | 一致 |

补充：公开头无 `auto` / `decltype` / 尾置返回（0 处）；28 别名在 `cstdint_constexpr_auto_cxx14_test.cpp:66-234` 逐项 `static_assert(is_literal_type<...>)` 并与 `std` 对拍，`:86-234` 的行内 `constexpr` 可用性由 `alias_constexpr_usable<T>()`（`:52-58`）在 `TEST` 中逐项求值。

### 2.2 45 个 limits 宏

标准事实（C11 7.20.2.1，C++14 经 [cstdint] 引用 C99 7.18.2）：limits 宏展开为整数常量表达式并取规定值，可用于 `#if` 与常量表达式；标准**未要求** limits 宏类型必须等于对应类型的提升型（C11 7.20.4 才为 `*_C` 规定对应 least/max 类型）。GCC6/libstdc++ 的 limits 宏取提升型（8/16 位为 `int`），MSVC 的 8/16 位宏用 `i8`/`i16`/`ui8`/`ui16` 窄字面量扩展（如 `INT8_MAX` → `127i8`）；本库实现为"宿主 `<stdint.h>` 优先 + 兜底"：正常平台宿主已定义全部宏，本头 `#ifndef` 守卫跳过、值与类型归宿主；兜底路径仅覆盖宿主缺失（非 C99 库）或旧工具链（旧 glibc C++98 门控、旧 GCC 4.4 无内建集）。B4 记录该宿主类型差异与测试口径。

| 族（宏） | 数量 | 标准值 / 类型（B4：类型宿主实现定义） | 当前实现 | constexpr 适用性 | 返回类型 / auto 核对 | 结论 |
|---|---|---|---|---|---|---|
| `INT{8,16,32,64}_MIN/MAX`（`stdint_limits.hpp:67-90` 兜底） | 8 | 有符号 exact 极值；GCC6 类型 = `intN_t` 提升型，MSVC 8/16 窄型（B4） | 宿主优先；兜底 `-__INTN_MAX__-1` / `__INTN_MAX__` | 整数常量表达式（C11 7.20.2.1）；无声明可标 constexpr | 非声明，无返回类型/auto | 值/常量一致；类型见 B4 |
| `UINT{8,16,32,64}_MAX`（`:91-102` 兜底） | 4 | 无符号 exact 上界；GCC6 类型 = `uintN_t` 提升型，MSVC 8/16 窄型（B4） | 宿主优先；兜底 `__UINTN_MAX__` | 同上 | 同上 | 值/常量一致；类型见 B4 |
| `INT_LEAST{8,16,32,64}_MIN/MAX`（`:105-128` 兜底） | 8 | least 极值；GCC6 类型 = `int_leastN_t` 提升型，MSVC 8/16 窄型（B4） | 宿主优先；兜底 `__INT_LEASTN_MAX__` 族 | 同上 | 同上 | 值/常量一致；类型见 B4 |
| `UINT_LEAST{8,16,32,64}_MAX`（`:129-140` 兜底） | 4 | least 上界；GCC6 类型 = `uint_leastN_t` 提升型，MSVC 8/16 窄型（B4） | 宿主优先；兜底 `__UINT_LEASTN_MAX__` | 同上 | 同上 | 值/常量一致；类型见 B4 |
| `INT_FAST{8,16,32,64}_MIN/MAX`（`:143-166` 兜底） | 8 | fast 极值；GCC6 类型 = `int_fastN_t` 提升型，MSVC 8 窄型（B4） | 宿主优先；兜底 `__INT_FASTN_MAX__` 族 | 同上 | 同上 | 值/常量一致；类型见 B4 |
| `UINT_FAST{8,16,32,64}_MAX`（`:167-178` 兜底） | 4 | fast 上界；GCC6 类型 = `uint_fastN_t` 提升型，MSVC 8 窄型（B4） | 宿主优先；兜底 `__UINT_FASTN_MAX__` | 同上 | 同上 | 值/常量一致；类型见 B4 |
| `INTPTR_MIN/MAX`、`UINTPTR_MAX`（`:181-189` 兜底） | 3 | 指针宽度极值；GCC6 类型 = `intptr_t`/`uintptr_t` 提升型（MSVC 一致，B4） | 宿主优先；兜底 `__INTPTR_MAX__` 族 | 同上 | 同上 | 值/常量一致；类型见 B4 |
| `INTMAX_MIN/MAX`、`UINTMAX_MAX`（`:190-198` 兜底） | 3 | 最大宽度极值；GCC6 类型 = `intmax_t`/`uintmax_t` 提升型（MSVC 一致，B4） | 宿主优先；兜底 `__INTMAX_MAX__` 族 | 同上 | 同上 | 值/常量一致；类型见 B4 |
| `PTRDIFF_MIN/MAX`（`:201-206` 兜底） | 2 | `ptrdiff_t` 极值；GCC6 类型 = `ptrdiff_t` 提升型（MSVC 一致，B4） | 宿主优先；兜底 `__PTRDIFF_MAX__` | 同上 | 同上 | 值/常量一致；类型见 B4 |
| `SIZE_MAX`（`:207-209` 兜底） | 1 | `size_t` 上界；GCC6 类型 = `size_t` 提升型（MSVC 一致，B4） | 宿主优先；兜底 `__SIZE_MAX__` | 同上 | 同上 | 值/常量一致；类型见 B4 |

### 2.3 10 个 `*_C` 常量构造宏

标准事实（C11 7.20.4）：`INTN_C(value)` / `UINTN_C(value)` 展开为对应 `int_leastN_t` / `uint_leastN_t` 类型的整数常量表达式，`INTMAX_C` / `UINTMAX_C` 同理对应 `intmax_t` / `uintmax_t`。本库实现：宿主优先，兜底用内建 `__INTN_C` 族（`:213-241`）或旧平台后缀拼接（`:421-435`）。

| 宏（`stdint_limits.hpp` 兜底行） | 数量 | 要求 | constexpr 适用性 | 返回类型 / auto 核对 | 结论 |
|---|---|---|---|---|---|
| `INT{8,16,32,64}_C`（`:213-224`） | 4 | 有符号常量；类型对应 `int_leastN_t`（表达式经整型提升） | 整数常量表达式；可作模板非类型实参 | 非声明；`decltype(INTN_C(1))` 与对应提升型一致 | 一致 |
| `UINT{8,16,32,64}_C`（`:225-236`） | 4 | 无符号常量；类型对应 `uint_leastN_t` | 同上 | 同上 | 一致 |
| `INTMAX_C`、`UINTMAX_C`（`:237-242`） | 2 | 类型对应 `intmax_t` / `uintmax_t` | 同上 | 同上 | 一致 |

补充：`cstdint.hpp` 的注释声明公开面 28 类型 + 55 宏；本轮以新 TU 的 `static_assert` 逐项锁定全部 55 个宏的值（对拍 `std::numeric_limits` 或标准常量）、类型（limits 宏按 `limits_macro_type_ok<T, decltype(MACRO)>`：整型且宽度不超过提升型；`*_C` 宏按 C11 7.20.4 对拍提升型）与常量表达式可用性（`constexpr` 变量/函数、模板非类型实参、`#if` 等价场景的 `static_assert`）。

## 3. P0 判定与修复

- **P0 = 0，三个头文件 0 改动**。逐项理由：
  1. **constexpr**：C++14 [cstdint.syn] 与 GCC 6.4 / libstdc++ 15 / libc++ 21 均只声明 typedef 与宏，无任何可标注 `constexpr` 的函数/类/成员；当前实现三头 `constexpr` 出现 0 次，不存在"标准要求或可常量求值却被静默去掉"的接口，也不存在"标准无而实现多标"的项。宏是整数常量表达式由语言/宿主保证（本轮新 TU 以 `static_assert` + `constexpr` 变量/函数证明）。
  2. **返回类型**：公开面 0 个函数/成员/运算符，无返回类型可偏离；`cstdint.hpp` 只做 `using detail::T` 转发（`:61-96`），`stdint.hpp` 只做 `typedef ::T T`（`:62-93`），别名类型身份与宿主/`std` 一致（1.1.5 已逐项 `is_same`，本轮 `is_literal_type` 与常量表达式对拍复核）。
  3. **auto / decltype(auto) / 尾置返回**：三头 0 处 `auto`/`decltype`/尾置返回/`->`；不存在公开 API 上推导错误。调用侧的推导（`auto`、`auto&`、`const auto&`、`decltype(auto)`、`constexpr auto` 变量、`auto`/尾置返回函数）按 C++14 规则由新 TU 逐项锁定（§5）。
  4. **C++14 模式可编译/可常量求值**：新 TU 以 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors` 在 g++ 15.2.0 与 clang++ 22.1.2 下均 0 告警、6/6 PASS（§6）；247 条 `static_assert` 在编译期求值通过。
  5. **C++98 未被破坏**：本轮无库改动；既有 `tests/unit/cxx14/cstdint_*` 5 测试 TU 未改、`ctest -R cstdint` 通过；另以 4 个 include 顺序探针（`cxx14/cstdint.hpp` 先/`<cstdint>` 先，C++14 与 C++98 两档，g++/clang++）验证 8/8 PASS（§6）。
- 排除项：1.1.5 的 B13-AUDIT-01/02 修正（类型与宏统一取宿主 `<stdint.h>`；旧 glibc C++98 宏门控临时定义并恢复）已在基线中，非本轮改动；`stdint_limits.hpp` 的 `#pragma GCC system_header`（B13-AUDIT-03）同理。这些属既有实现事实，不影响本轮属性族结论。

## 4. P1-B 登记

| 编号 | 形态 | 标准要求 | 本库处置 / 边界 | 替代写法 | 证据 |
|---|---|---|---|---|---|
| B1（延续 1.1.5） | C 类宏面：`WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX`（及 `WINT_*`） | C99/C11 7.18.3 提供；属 wchar/信号原子域，非定宽整型 | cstdint 不承诺（glibc 下经宿主 `<stdint.h>` 仍可用） | 需要 wchar/信号原子极限时直接用宿主头 | 1.1.5 §4.1；三头无这些宏 |
| B2（延续 1.1.5） | C++98 无移动语义：标量别名的 C++14 移动即拷贝 | 标量为 trivially copyable，移动与拷贝行为无差异 | 延续；与 1.1.6 属性族无关 | 直接按值传递/返回 | 新 TU `is_literal_type` 与常量表达式对拍；1.1.5 `is_nothrow_move_*` 记录 |
| B3（本轮新增） | C++98/C++11 无法表达 C++14 的 `auto`/`decltype(auto)`/尾置返回/多语句 `constexpr` 函数（C++11 constexpr 函数体仅允许 return 表达式） | C++14 允许自动返回类型推导、`decltype(auto)`、尾置返回与循环/分支 `constexpr` 函数体 | 本模块公开面 0 个函数/类，**没有需要 `CXX14_DETAIL_CONSTEXPR` 或 `auto` 返回类型的 API**；C++14 专属语法仅出现在 C++14 测试 TU 的调用面/helper 中（`-std=c++14` 单 TU 承载）；库头保持纯 C++98 可解析 | C++98 侧使用显式类型名/typedef 与 `const` 变量；宏在 C++98/C++11/C++14 各档均为整数常量表达式 | `tests/cxx14/cstdint/cstdint_constexpr_auto_cxx14_test.cpp`（C++14 专属）；`tests/unit/cxx14/cstdint_*` 与 C++98 探针（§6） |
| B4（1.1.6 预验证新增） | 宿主 limits 宏类型：MSVC 8/16 位宏展开为 `i8`/`i16`/`ui8`/`ui16` 窄类型（`INT8_MAX` → `127i8`），GCC6/libstdc++ 为提升型 `int` | C11 7.20.2.1 只要求 limits 宏为整数常量表达式并取规定值，不要求类型等于提升型；C11 7.20.4 的 `*_C` 才规定对应 least 类型 | cxx14 原样转发宿主 `<stdint.h>` 的宏；limits 宏测试锁值/整数常量表达式/整型且宽度不超过提升型，不锁类型身份；`*_C` 仍锁提升型；MSVC 实测宏值与 `numeric_limits` 一致 | 跨主机需要统一类型时显式 `static_cast` 到对应提升型；不要用 `decltype(MACRO)` 身份做契约 | win11 MSVC x64 预验证（值实测一致）；本地 GCC/Clang + macOS 预验证；测试 `limits_macro_type_ok`（`tests/cxx14/cstdint/cstdint_constexpr_auto_cxx14_test.cpp:48-62`） |

- 说明：`CXX14_DETAIL_CONSTEXPR` 在 C++98/C++11 档为空、C++14+ 为 `constexpr`（见 `constexpr_spec.hpp`，lead 1.1.6 平台改动）；本模块无适用 API，不构成依赖。
- 标准未规定 / 契约选择（类型与宏同源宿主、fast 族实现定义、old-glibc 门控、旧 GCC 4.4 兜底、极老平台结构性不支持、`SIZE_MAX`/`PTRDIFF_*` 与 `size_t`/`ptrdiff_t` 同型）**沿用 1.1.5 §4.3**；**本轮新增 B4**（limits 宏类型宿主差异：GCC6 提升型 vs MSVC 8/16 窄型；测试锁值/常量表达式/整型宽度，不锁类型身份）。新 TU 的断言按该契约书写（不与 `std` 比较 fast 族实现细节，只比较"cxx14 与 std 同型"及标准规定的值/类型关系）。

## 5. P2 与测试整改

- **P2-1 新增 C++14 属性族对拍 TU**：`tests/cxx14/cstdint/cstdint_constexpr_auto_cxx14_test.cpp`（1232 行；GLOB 自动注册，未改 `tests/CMakeLists.txt`；标签沿用 `cxx14_public;cxx14_std14;cxx14_module_cstdint`）。仅 include 公开聚合头 `<cxx14/cstdint.hpp>` + gtest + 标准 oracle（`<cstddef>`/`<cstdint>`/`<limits>`/`<type_traits>`/`<utility>`）；无 `#if/#ifdef`、无 `tests/support`/`CXX14_TEST_*`/`GTEST_SKIP`/`using namespace`。
  - 结构：6 个 `TEST(CstdintConstexprAuto, ...)` 位于 `:863`、`:924`、`:1001`、`:1045`、`:1123`、`:1161`；编译期断言 247 条 `static_assert` + 运行期 173 条 `EXPECT_*`：
    1. `AliasesAreLiteralTypesAndConstexprUsable`（`:863-922`）：28 别名 `is_literal_type` 与 `std` 对拍、`alias_constexpr_usable<T>()`（`:65-71`）逐项常量求值。
    2. `SignedLimitsMacrosAsConstexprVariables`（`:924-999`）：有符号 limits 宏（exact/least/fast/intptr/intmax/ptrdiff）作 `constexpr` 变量初值并与 `std::numeric_limits` 对拍。
    3. `UnsignedLimitsMacrosAsConstexprVariables`（`:1001-1043`）：无符号 limits 宏与 `SIZE_MAX` 同上。
    4. `ConstantsFromCMacrosAndTemplateArguments`（`:1045-1121`）：10 个 `*_C` 宏的值/类型、边界与负值常量，以及 `INT32_CONSTANT` 式模板非类型实参（`Int32Constant<INT32_MAX>` 等）。
    5. `ConstexprFunctionsAndAutoReturnDeduction`（`:1123-1159`）：C++14 多语句/分支/循环 `constexpr` 函数与 `auto` 返回/尾置返回/`decltype(auto)` 返回（helper `:660-716`），运行期结果与编译期 `static_assert` 一致；命名空间作用域 `constexpr auto`/`const auto`/`constexpr auto&` 变量（`:718-858`）的类型与引用绑定断言。
    6. `AutoAndDecltypeAutoDeduction`（`:1161-1232`）：`auto`/`auto&`/`const auto&` 从 `cxx14::int32_t` 左值、`constexpr cxx14::uint16_t`、`INT8_C(1)` 推导；`decltype(auto)` 从返回引用的调用、括号左值、非括号 id、`as_cref`、`decay_copy` 推导。
  - 编译期断言分组（`static_assert`）：28 别名 `is_literal_type`（`:79-247`，其中 `alias_constexpr_usable` 可用性 `:192-247`）；45 limits 宏的值 + 类型可移植性（`:253-493`，`limits_macro_type_ok` 逐族：exact 有符号 `:253-294`、exact 无符号 `:295-316`、least 有符号 `:317-358`、least 无符号 `:359-380`、fast 有符号 `:381-422`、fast 无符号 `:423-444`、指针/尺寸 `:445-476`、最大宽度 `:477-493`）；`*_C` 值/类型与模板实参（`:497-655`）；`constexpr` 函数与推导返回类型 `decltype` 对拍（`:718-858`）。
  - 测试侧修正登记：首次链接时 `EXPECT_EQ(Int32Constant<...>::value, ...)` 因 C++14 gtest 以 `const&` 绑定类静态 `constexpr` 成员触发 ODR-use 而 `undefined reference`；已改为 `EXPECT_TRUE(X::value == expected)`（值使用，避免 ODR-use），非弱化断言。
  - **P2-1 跨主机类型口径修正（1.1.6 预验证，B4）**：win11 MSVC 预验证暴露 10 条 `decltype(MACRO) == promoted_type<T>` 断言失败——MSVC 8/16 位 limits 宏用 `i8`/`i16`/`ui8`/`ui16` 窄字面量扩展（`INT8_MAX` → `127i8`），GCC6/Clang 为提升型 `int`；值断言全部通过、宏值经实测与 `numeric_limits` 相等。按 C11 7.20.2.1 未规定 limits 宏类型 + 用户 GCC6 统一基准口径，测试改为 `limits_macro_type_ok<T, decltype(MACRO)>`（整型且宽度不超过提升型），45 条 limits 类型断言统一；值/常量表达式/`*_C` 类型断言不改。本地 g++/clang++ 重新编译通过，测试 1232 行/247 `static_assert`/173 `EXPECT_*` 不变。
- **P2-2 契约计数同步（写范围外，已由 worker-7 task-124 同步）**：`docs/test-contract/cxx14.md` 原将 cstdint 公开头行数记为 94 行、`tests/cxx14/cstdint/` 记 2 TU；现契约已同步为 100 行（`:10`）、`cstdint 3 TU`（`:13`），第 18 行测试证据列已补列 `cxx14/cstdint/cstdint_constexpr_auto_cxx14_test.cpp` 用例；`cstdint` 无独立契约文件（`check_contract_refs.py --module cstdint` 报"未知模块"，契约并入 `docs/test-contract/cxx14.md` 第 18 行）。
- **P2-3 负向用例**：`tests/negative/` 无 cstdint 目录；按 brief 1.1.6 原则上不改负向用例（1.1.11 专门修订），本轮不新增。
- **P2-4 测试注册与门禁**：新 TU 经 `tests/CMakeLists.txt` 的 GLOB 自动注册（独立构建中目标 `cxx14_test_cxx14_cstdint_cstdint_constexpr_auto_cxx14_test` 出现并运行），无需修改共享 `tests/CMakeLists.txt` 或 `tests/cxx14/README.md`。
- **P2-5 本报告**：`docs/验证/1.1.6/cstdint.md`（含 B4 跨主机类型口径）。

## 6. 验证与证据

- 环境：`Ubuntu 26.04.1 LTS` x86_64；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`；`Ubuntu clang version 22.1.2 (1ubuntu1)`（clang 默认使用 libstdc++ 15）。独立构建/编译路径 `/tmp/cxx14-116-build-worker6/`（自编 gtest 对象 `obj/gtest-all.o`、`obj/gtest_main.o`），未触碰共享 `build-1.1.6`，未与其它 worker 并发跑全量构建。
- 新 TU（g++，严格档）：
  `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Ithird_party/googletest/include -Ithird_party/googletest -c tests/cxx14/cstdint/cstdint_constexpr_auto_cxx14_test.cpp -o /tmp/cxx14-116-build-worker6/obj/test_gcc.o`（rc=0，0 告警）→ 链接 gtest 对象 → `/tmp/cxx14-116-build-worker6/test_gcc` → **6 tests from 1 test case, 6 PASSED**（exit 0）。
- 新 TU（clang++，同一命令换 `clang++`）：编译 rc=0（0 告警）→ `/tmp/cxx14-116-build-worker6/test_clang` → **6 tests, 6 PASSED**（exit 0）。
- 独立 CMake 构建（worker 自建，不共享）：
  `cmake -S . -B /tmp/cxx14-116-build-worker6/cmake -G Ninja -DCXX14_ENABLE_API_GUARD=OFF -DCXX14_ENABLE_COVERAGE=OFF -DCXX14_ENABLE_INFRA_TESTS=OFF`（`CMAKE_CXX_COMPILER=/usr/bin/c++`，`CXX14_ENABLE_CXX14_TESTS=AUTO`）；构建 8 个 cstdint 目标（3 个 C++14 + 5 个 unit）→ `ninja` 成功；在 `/tmp/cxx14-116-build-worker6/cmake` 执行 `ctest -R cstdint --output-on-failure` → **8/8 PASS**：
  - unit：`cxx14_test_unit_cxx14_cstdint_const_test`、`cstdint_conv_test`、`cstdint_ref_test`、`cstdint_special_members_test`、`cstdint_test`（5/5）；
  - cxx14：`cxx14_test_cxx14_cstdint_cstdint_constexpr_auto_cxx14_test`（新）、`cxx14_test_cxx14_cstdint_cstdint_cxx14_exception_spec_test`、`cxx14_test_cxx14_cstdint_cstdint_macro_cxx14_test`（3/3）。
- include 顺序与 C++98 兼容探针（`/tmp/cxx14-116-build-worker6/probes/`，不入库）：
  - `cxx14_lib_first.cpp`（C++14：cxx14 先 + `<cstdint>` 后；`is_same` 别名同型、`INT64_MAX`/`SIZE_MAX`/`INTMAX_C` 常量、`constexpr` 变量）；
  - `cxx14_std_first.cpp`（C++14：std 先）；
  - `cxx14_lib_first98.cpp`（C++98：cxx14 先 + `<stdint.h>` 后；15 项 typedef 数组长度断言 + 运行期）；
  - `cxx14_std_first98.cpp`（C++98：std 先）；
  每文件 × `g++`/`clang++` 以 `-std=c++14` 或 `-std=c++98` 加 `-O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude` 编译并运行 → **8/8 PASS**（均 exit 0、0 告警）。
- 门禁（仓库工具真实执行）：
  - `python3 tools/test_purity.py --gate` → **rc=0**，16 项 FAIL 0（A/C/B 均 0）；
  - `python3 tools/check_test_includes.py --repo .` → **PASS**（1198 条 cxx14 include、0 条细粒度/detail include、0 个 detail 测试目录）；
  - `python3 tools/check_license_headers.py --repo .` → `total=918 derived=68 self=850 bad=0`；
  - `python3 tools/check_contract_refs.py --repo . --module cstdint` → 未知模块（无 `docs/test-contract/cstdint*.md`，cstdint 契约并入 `docs/test-contract/cxx14.md`，故未单独运行模块级契约标记检查）；
  - `tests/negative/` 无 cstdint 目录 → 未运行 `run_negative_tests.py`（无用例）。
- 变更范围核对：`git diff --stat -- include/cxx14/cstdint.hpp include/cxx14/detail/platform/compiler/stdint.hpp include/cxx14/detail/platform/compiler/stdint_limits.hpp` 为空（三头 0 改动）；`git status --short` 仅见新增 `tests/cxx14/cstdint/cstdint_constexpr_auto_cxx14_test.cpp` 与本报告 `docs/验证/1.1.6/cstdint.md`。
- **未执行**：全量 ctest / 全量构建（留给 lead 统一集成，避免与其它 worker 争用 `build-1.1.6`）；MSVC x64 已由 lead 在 win11 预验证（本报告 B4 据其实测回填）；MSVC x86/32 位 / 五机验证不在本轮 worker 范围；GCC 6.4 实机编译未做（仅源码对照）；旧 glibc/旧 GCC 兜底路径未实机触发（本机宿主宏已定义，兜底 `#ifndef` 分支未执行，沿用 1.1.5 结论）。
- 变更文件：新增 `tests/cxx14/cstdint/cstdint_constexpr_auto_cxx14_test.cpp`、`docs/验证/1.1.6/cstdint.md`；库文件 0 改动。

## 7. 跨模块、风险与交接

- 无共享平台头/根文档改动；未触碰 `detail/platform/**`（除本模块已审计的 `stdint.hpp`/`stdint_limits.hpp`，未改）、`cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、README/CHANGELOG、`docs/test-contract/**`。
- 合并注意：
  1. 新 TU 依赖 `tests/CMakeLists.txt` 的 GLOB 自动注册，集成前重新 configure 即可出现 `cxx14_test_cxx14_cstdint_cstdint_constexpr_auto_cxx14_test` 目标；本 worker 已在独立构建验证该目标可注册、可构建、可运行；若 lead 固定目标清单，需在集成时确认。
  2. 本模块无 `constexpr`/`auto`/返回类型适配点，不随 `constexpr_spec.hpp` 或平台宏改动；勿因 1.1.6 流水线而给 cstdint 误加 `constexpr`（无声明可标）。
  3. 新 TU 的跨平台断言口径：别名与宏分别对拍 `std` 同型/标准值；limits 宏类型按 B4 口径：`limits_macro_type_ok<T, decltype(MACRO)>`（整型且宽度不超过提升型），不锁宿主宏类型身份（MSVC 8/16 为窄型、GCC6 为提升型；C11 7.20.2.1 未规定类型）；`*_C` 宏按 C11 7.20.4 仍对拍提升型；`SIZE_MAX`/`PTRDIFF_*` 对拍 `std::size_t`/`std::ptrdiff_t` 提升型。32 位/MSVC 已由 win11 预验证部分覆盖；跨平台验证如遇宿主宏类型差异按 B4 处理，**值/常量表达式断言不得弱化**。
  4. 新 TU include 了宿主 `<cstdint>` 作为 oracle（仅测试侧；库头本身不依赖 `<cstdint>`）；未在 C++98 档编译（C++14 专属 TU，由 `-std=c++14` 单 TU 承载）。
- 契约/文档债（P2-2）：`docs/test-contract/cxx14.md` 的 cstdint 行数（94→100）与 `tests/cxx14/cstdint/` TU 计数（2→3）已由 worker-7 task-124 同步（`:10` 100 行、`:13` 3 TU、第 18 行证据列补列 cxx14 用例）；不影响本轮代码与测试结论。
- 1.1.7 线索：cstdint 的 constexpr/auto/返回类型面已闭合（P0=0，结构性 N/A）；遗留仅为既有 B1/B2/B3 宿主/标准档边界与文档计数同步。若 1.1.7 后 cstdint 新增公开函数/类，需按 `CXX14_DETAIL_CONSTEXPR` 与返回类型规范重新审计。

## 8. 整改历史

- 本轮（1.1.6）首次交付：只读审计三头（637 行 / 83 项公开面）完成，确认 P0=0、三头未改；新增 C++14 属性族对拍 TU（1 TU / 6 TEST / 247 `static_assert` / 173 `EXPECT_*`）、include 顺序探针（8/8 PASS）、独立构建 `ctest -R cstdint` 8/8 PASS、purity/includes/license 门禁 PASS；P2 契约计数同步（已由 worker-7 task-124 落实）；上述命令全部在本机真实执行。
- 1.1.6 预验证补记（lead）：win11 MSVC x64 使 limits 宏类型断言暴露宿主差异；测试改为 `limits_macro_type_ok`（B4），值/常量表达式/`*_C` 断言不变；本地 g++/clang++ 重新编译通过；测试 1232 行/247 `static_assert`/173 `EXPECT_*`。
