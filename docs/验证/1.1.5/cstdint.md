# cstdint 模块 · 1.1.5 属性审计报告（noexcept / throw / 异常规范）

| 项 | 值 |
|---|---|
| 版本 / 主题 | cxx14 1.1.5 · noexcept / throw / 异常规范 |
| 基线 / 集成 | 基线 `84acc17ae`；最终态为主仓 `ver115/integration`（`CXX14_DETAIL_NOEXCEPT` 统一 `c35c77914`；铁面测试整改 `dd94bbb2b` / `ver115/iron-g1`） |
| 审计对象 | `include/cxx14/cstdint.hpp`（100 行）、`include/cxx14/detail/platform/compiler/stdint.hpp`（98 行）、`stdint_limits.hpp`（439 行；**0 处**声明/异常规范） |
| 参考面 | C++14 [cstdint.syn]（N4140）、`third_party/gcc-6.4/include/c++/6/cstdint`（含 `bits/c++0x_warning.h`）、宿主 `g++ 13.3.0`/`clang++ 18.1.3` 的 `<cstdint>`/`<stdint.h>` |
| 公开面 | 28 个定宽类型别名 + 55 个 MIN/MAX/limits 与 `*_C` 常量构造宏；**无类/函数/成员/模板/运算符/用户声明** |
| 本机 | g++ 13.3.0（Ubuntu 13.3.0-6ubuntu2~24.04.2）、clang++ 18.1.3（aarch64） |
| 探针 / 构建 | `/home/honor/桌面/tmp/cxx14-115-probes/cstdint/` · `/home/honor/桌面/tmp/cxx14-iron-builds/g1-{gcc,clang}` |
| 结论 | **P0 = 0（结构性 N/A：无异常规范声明对象）**；P1/B = 2 项登记（延续 1.1.4）；P2 = 4（测试已补、旧机测试侧兼容已完成、docs 债交接）；**标准未规定 / 契约选择登记**见 §4.3 |

## 1. 审计口径与关键事实

- 口径：P0 = 标准/GCC 6.4 为无条件 `noexcept` 而 cxx14 缺失、可抛面误标 `throw()`/`noexcept`、`noexcept(expr)`/`is_nothrow_*` 与 std 不一致、`throw()` 体内有可抛调用；P1/B = 载体近似、能力登记；P2 = 测试补齐/旧机测试兼容/文档同步。参考以 C++14 标准 + GCC 6.4 为准。
- **结构扫描**：三个头中 `class`/`struct`/`union`/`enum`/`template`/`explicit`/`operator`/`virtual` = **0**；公开面 = 28 `using detail::T`（宿主 `<stdint.h>` typedef 转发） + 55 宏（`stdint_limits.hpp` 宿主优先 + 兜底）。
- **异常规范面实际扫描**：`cstdint.hpp` + `stdint.hpp` + `stdint_limits.hpp` 中 `throw` / `noexcept` / `try` / `catch` **0 命中**；`CXX14_DETAIL_NOEXCEPT` 0 处（统一载体见原子/位集等其他模块；本模块无声明可附着）。
- **逐 API 对照**：

| 候选对象 | GCC 6.4 `<cstdint>` 形态 | C++14 标准 | 本库最终态 | 异常规范判定 |
|---|---|---|---|---|
| 头文件整体 | `__cplusplus < 201103L` → `bits/c++0x_warning.h`；否则 `#include <stdint.h>` + `namespace std { using ::int8_t; … }`；无任何类/函数/模板/异常规范 | [cstdint.syn]：28 类型别名 + limits/常量构造宏；**无函数/类模板** | C++98 兼容：`#include` 两个 detail 平台头 + 28 `using detail::T`；宏由 detail 头提供 | 无可附异常规范的声明 → **N/A（与 GCC 6.4 同为 0 记号）** |
| 28 个类型别名（`int8_t`…`uint64_t`、`int_least*`/`int_fast*`、`intptr_t`/`uintptr_t`、`intmax_t`/`uintmax_t`） | `using ::T;`（宿主 typedef，fast 族与 exact 同型） | 实现定义宽度、与宿主同名同型 | 28 `using detail::T`（宿主 typedef 转发；`stdint.hpp` 中 `typedef ::int8_t int8_t; …`） | 别名无异常规范；标量构造/拷贝/赋值/析构/转换由语言保证不抛（`is_nothrow_*` 全 true，§2）→ A |
| 55 个宏（45 `*_MIN/*_MAX/UINT*_MAX/INTPTR_*/PTRDIFF_*/SIZE_MAX` + 10 `INT*_C/UINT*_C/INTMAX_C/UINTMAX_C`） | 来自宿主 `<stdint.h>` 的 `#define`（C 宏，无异常规范概念） | C 宏；`*_C` 展开为 `int_leastN_t`/`intmax_t` 常量（宿主实现定义） | `stdint_limits.hpp` 宿主优先 + 编译器内建兜底 + 旧 GCC4.4/旧 glibc2.12 LP64 兜底；均 `#ifndef` 守卫 | 宏展开是标量整型常量表达式，`noexcept(M)` 恒 true；无函数调用/分配 → A |
| 函数 / 成员 / 运算符 / 模板 / `throw()` 体 | 0 | 0 | 0 | **N/A**（`atomic_init`/`atomic_flag`/fence/`compare_exchange` 属 `atomic` 模块，见 `atomic.md`） |

- **为什么没有 P0**：本模块无任何声明可携带异常规范；标量类型/宏常量由语言/宿主保证不抛，且 C++14 `noexcept(...)`、`std::is_nothrow_*` 与 `cxx14::is_nothrow_*` 对拍全部一致（§2）；无 `throw()` 体可含可抛调用。**P0=0 是属性族 N/A 的结论，不是漏修**。
- **旧编译器/多平台面**：三头无条件编译分支（仅 `#ifndef` guard 与宿主宏可用性/内建可用性探测）；`stdint_limits.hpp` 兜底路径按「宿主宏未定义 且 编译器内建齐备」选择，与异常规范无关；`CXX14_DETAIL_NOEXCEPT` 统一载体不涉及本模块。C++14 标准模式对拍 TU 仅由支持 `-std=c++14` 的编译器注册（`CXX14_ENABLE_CXX14_TESTS=AUTO`；规则归 CMake/gate owner）。

## 2. 对拍与测试结果

### 2.1 入库 C++14 标准模式对拍

`tests/cxx14/cstdint/cstdint_cxx14_exception_spec_test.cpp`（1954 行；1 TEST / **425 `static_assert`** / 13 运行期 `EXPECT`；TEST：`CstdintCxx14ExceptionSpec.TypesTraitsMacrosAndExpressionsAreNoexcept`）：

- 只经公开头 `<cxx14/cstdint.hpp>` + `<cxx14/type_traits/type_traits.hpp>` + std 头（`<cstdint>`/`<cstddef>`/`<type_traits>`/`<utility>`）+ gtest；`-std=c++14`；无平台/编译器/标准 `#if`、无 `tests/support` 依赖。
- 425 `static_assert` = 28 别名 × 13 项（336：`std::is_same` 同型；构造/拷贝/移动/赋值/析构/转换 `noexcept(...)` 对拍；6 个 `std::is_nothrow_*` 与 `cxx14::is_nothrow_*` 对拍全 true；`is_nothrow_constructible<T,int>`/`is_nothrow_assignable<T&,int>` 对拍）+ 55 宏 `noexcept(M)` + 6 常数/算术/转换/比较表达式。
- 运行期 13 项：`noexcept(cxx14::int8_t())`、`noexcept(cxx14::int64_t(INT64_C(1)))`、`noexcept(INT64_MIN)`、`noexcept(UINTMAX_C(1))`、`noexcept(SIZE_MAX)`、`noexcept(PTRDIFF_MAX > 0)`、`noexcept(static_cast<cxx14::uint64_t>(cxx14::int32_t(-1)))`、`noexcept(cxx14::int32_t(1) + cxx14::int32_t(2))`、`is_same<intptr_t>`、`is_same<intmax_t>`、宏宽度/类型核验等。
- 赋值对拍用 `is_nothrow_assignable` 而非 `noexcept(declval<T&>() = declval<const T&>())`：后者在 Clang 触发 `-Wunevaluated-expression`（告警/告警即错），改用 trait 对拍语义等价且断言强度不降（同时保留 13 项运行期 `noexcept` 表达式）。

### 2.2 C++98 单测（5 个测试 TU + 2 个辅助 TU + 1 支持头；共 22 TEST / 506 EXPECT / 3 `static_assert`）

| 文件 | 行数 | TEST | EXPECT | static_assert | 覆盖 |
|---|---|---|---|---|---|
| `tests/unit/cxx14/cstdint_const_test.cpp` | 250 | 5 | 123 | 1 | 28 别名与宿主同型、整型类别/符号/宽度、const/volatile 对象可用、limits 宏与常量类型、跨模块 `cstddef` 同型 |
| `tests/unit/cxx14/cstdint_conv_test.cpp` | 504 | 7 | 141 | 0 | 重载决议与宿主一致、implicit 边界、值与宿主一致、bool 转换、指针/整型/宏宽度、常量宏类型与值、标量别名不适用 move-only |
| `tests/unit/cxx14/cstdint_ref_test.cpp` | 285 | 4 | 134 | 2 | 别名非引用、宏展开为纯右值、宏展开宽度/值、指针宽度别名往返 |
| `tests/unit/cxx14/cstdint_special_members_test.cpp` | 162 | 1 | 16 | 0 | 公开名与标量值语义 |
| `tests/unit/cxx14/cstdint_test.cpp` | 208 | 5 | 92 | 0 | 精确宽度、least/fast/ptr/max 族、MIN/MAX 宏值、指针宽度与常量宏、与宿主 `<stdint.h>` 双向 include 共存 |
| `cstdint_test_host_first.cpp` / `cstdint_test_lib_first.cpp` + `support_cstdint.hpp` | 86 / 70 / 头 | — | — | — | 宿主头在前 / 本库头在前两种 include 顺序的辅助 TU probe（编译期证据） |

- 全部 cstdint 单测无 `std::` 断言（`std::` 仅出现在两个辅助 TU 的 probe：`std::strcmp` 字符串比较、`std::size_t`/`std::ptrdiff_t` 宿主尺寸参照；非 gtest 断言）。
- **旧机测试侧兼容（已全部修完，见 §2.3）**：`cstdint_conv_test.cpp` 重写为 504 行：`pick` 重载由 `int/long/.../long long/unsigned long long/float/double` 改为 `bool/char/signed char/unsigned char/short/unsigned short/int/unsigned/int64_t/uint64_t/float/double/long double`（`cxx14::int64_t`/`uint64_t`；LP64=long、LLP64=long long，无 `long long`/`ULL` 字面量且保持 MSVC 重载唯一性）；`1.9` 改 `const double one_point_nine` 变量；bool 判定 `(T(0)-T(1))<T(0)` 改 `host_minus_one < host_one`（消 `-Wtype-limits` 并修正无符号整型提升假值）；28 别名由逐项模板 helper（`check_*_alias`）内直接 `EXPECT_*`，无 `CSTDINT_FOR_EACH_FIXED_INT`/`CHECK_*` 宏。

### 2.3 旧机兼容（测试侧最终态，契约选择依据见 §4.3）

- 旧 glibc（CentOS 6 / glibc 2.12）C++98 把 55 个 limits/常量宏门控在 `__STDC_LIMIT_MACROS` / `__STDC_CONSTANT_MACROS`：`cstdint_test_host_first.cpp` 在 `<stdint.h>` 前定义两个**空宏**（与 libc++ 同名空宏逐字符相同、旧 glibc 只看 `defined`），`cstdint_test_lib_first.cpp` 走本库头在前；两 TU 均无 `long long` 字面量告警（64 位族只锁「已定义」）。
- `stdint_limits.hpp` 三层取值：宿主 `<stdint.h>` 主路径 → 编译器内建 `__INT*_MAX__` 兜底（freestanding/非 C99 库）→ 旧 GCC 4.4 + 旧 glibc 2.12 LP64 兜底（`#if !defined(INT8_MAX) && !defined(INT64_MAX)`）；`#pragma GCC system_header` 使宏定义点告警与宿主系统头同形。取值与宿主同源，不存在同名不同类型。
- `cstdint_special_members_test.cpp` 用显式 using 声明替代块作用域 `using namespace cxx14`（旧 GCC 4.4 名字查找歧义）；`cstdint_ref_test.cpp`/`cstdint_const_test.cpp` 的匿名枚举 helper 改命名枚举；`std::size_t` 同型断言迁 cxx14 TU、单测用 `cxx14::size_t`/`::size_t` 直接断言。

## 3. P0：无（0 项，N/A）

- 0 个异常规范声明对象；0 个应 `noexcept` 而缺失的函数；0 个 `throw()` 可抛调用；`noexcept(expr)`/`is_nothrow_*` 与 std 不一致 0 项（425 `static_assert` + 13 运行期 + C++98 419 项探针）。
- 公开头/平台头 **0 改动**（`git diff 84acc17ae..HEAD` 仅 `stdint_limits.hpp` +193 行旧机兜底，由集成轮加入，不涉异常规范/行为变更）。

## 4. P1 / B、P2 与「标准未规定 / 契约选择」登记

### 4.1 P1 / B（登记，延续 1.1.4，不改）

| 编号 | 项 | 处置 |
|---|---|---|
| B1 | C 类宏面：`WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX`（及 `WINT_*`）属 wchar/信号原子域，非定宽整型，cstdint 不承诺（glibc 下经宿主 `<stdint.h>` 仍可用） | 延续；与异常规范无关 |
| B2 | C++98 无移动语义：标量别名的 C++14 移动即拷贝（trivially copyable，行为无差异） | 延续；`is_nothrow_move_*` 在 C++98 与 C++14 均 true |
| N/A | 异常规范族在 cstdint 无对象（无类/函数/成员/运算符/模板；`throw()`/`noexcept` 无可附着） | 登记结论，不做伪改动 |

### 4.2 P2

| 编号 | 内容 | 状态 |
|---|---|---|
| P2-1 | 新增 C++14 标准模式异常规范对拍 TU（425 `static_assert` + 13 运行期断言） | 已做（`tests/cxx14/cstdint/cstdint_cxx14_exception_spec_test.cpp`） |
| P2-2 | 旧机跨编译器测试侧兼容（`long long`/`ULL`、无符号比较、`1.9` 字面量、匿名枚举、`using namespace` 歧义、旧 glibc 宏门控 include 顺序） | 已做（C++98 单测重写/清理 + 辅助 TU；§2.2/§2.3） |
| P2-3 | C++98 桌面探针（不入库）：`/home/honor/桌面/tmp/cxx14-115-probes/cstdint/probe_cxx98_nothrow.cpp`，419 项断言（28 别名 × 10 `cxx14::is_nothrow_*` + 28 × 3 内建 `__has_nothrow_*` + 55 宏）；g++/clang++ `-std=c++98 -pedantic-errors -Wall -Wextra -Werror` rc=0（clang 需 `-Wno-deprecated-builtins`；用 `__GNUC__ || __clang__` 守护内建） | 已做（证据保留，报告登记） |
| P2-4 | docs 债：`docs/test-contract/cxx14.md` 的计数（unit/cxx14 TU/负向数）与合并后最终态需由契约 owner 同步；`tests/cxx14/README.md` 已由 gate owner 更新为铁面规则 | 写范围外，交接 |

### 4.3 标准未规定 / 契约选择登记

| 项 | 标准状态（C++14） | 本库选择 / 依据 |
|---|---|---|
| 55 个 limits/常量宏的值、宽度与展开类型（如 `INT_FAST16/32` 为 `long`、`UINT8_MAX`/`INT64_C` 的宿主类型） | 实现定义（[cstdint.syn] 仅给最小宽度/符号契约；宿主 std 同源） | 统一取宿主 `<stdint.h>`（28 别名与 55 宏同源）；`stdint_limits.hpp` 仅在宿主缺失时按编译器内建兜底，不存在标准未规定项上的自造值；C++14 TU 以 `std::is_same`/`std::is_nothrow_*` 与 std 逐项对拍 |
| `cxx14::int64_t`/`uint64_t` 等别名类型身份 | 实现定义（LP64=`long`、LLP64=`long long`、ILP32 视宿主） | `using detail::T` → 宿主 typedef；测试不写死 `long`/`long long`，`cstdint_conv_test.cpp` 的重载表改用 `cxx14::int64_t/uint64_t` 以在 LP64/LLP64/MSVC 下保持唯一并免 `long long` 字面量 |
| `*_MIN/*_MAX`、`*_C` 宏是否常量表达式/是否可 `noexcept` | C 宏（整型常量表达式）；标准未规定异常规范 | 宏是标量常量表达式，`noexcept(M)` 恒 true；C++14 TU 逐宏 `static_assert(noexcept(M))` 锁定 |
| `__STDC_LIMIT_MACROS`/`__STDC_CONSTANT_MACROS` 前置定义（辅助 TU） | 旧 glibc 2.12 的 C++98 include 门控（宿主实现细节，现代 glibc 已移除） | 测试侧在 `<stdint.h>` 前定义**空宏**（与 libc++ 一致，允许相同重定义）供旧 glibc 首次包含；同时 `stdint.hpp` 内部在 include 前临时定义、include 后恢复 → 宿主头在前/后两种顺序均可用；非测试能力分档，纯 C 宿主宏兼容（§2.3） |
| 旧 GCC 4.4/旧 glibc LP64 宏兜底路径 | 宿主 C 库缺失 limits/`*_C` 宏时的实现选择 | `stdint_limits.hpp` 仅在 `INT8_MAX`/`INT64_MAX` 均未定义时整块提供 55 宏（与宿主宏值等价），不改变正常平台取值；C++98 严格档/MSVC 可用 |
| `cxx14::size_t`/`ptrdiff_t` 与宿主类型同一性 | C++14 标准要求 `std::size_t` 来自 `<cstddef>`/宿主；别名 forwarding 可同型 | `cstdint` 不声明尺寸别名（`tests/unit/cxx14/cstdint_const_test.cpp` `CrossModuleSizeTypesMatchCstddef` 锁 `intptr_t`/`size_t` 关系）；本模块只保证定宽类型别名 |

## 5. 变更文件

| 文件 | 动作 | 说明 |
|---|---|---|
| `include/cxx14/detail/platform/compiler/stdint_limits.hpp` | 集成轮修改（非本轮审计改动） | +193 行：编译器内建兜底 + 旧 GCC 4.4/旧 glibc 2.12 LP64 兜底 + `#pragma GCC system_header`；`cstdint.hpp`(100)/`stdint.hpp`(98) 行数不变 |
| `tests/cxx14/cstdint/cstdint_cxx14_exception_spec_test.cpp` | 新增 | C++14 异常规范对拍（1954 行；1 TEST / 425 static_assert / 13 EXPECT）；自包含公开头，无 `tests/support` |
| `tests/unit/cxx14/cstdint_const_test.cpp`、`cstdint_conv_test.cpp`、`cstdint_ref_test.cpp`、`cstdint_special_members_test.cpp`、`cstdint_test.cpp`、`cstdint_test_host_first.cpp`、`cstdint_test_lib_first.cpp`、`support_cstdint.hpp` | 修改 | 铁面整改：去 `CXX14_TEST_*` 宏/旧 support/`#if`；消 `long long`/`ULL`/无符号比较/`1.9`/匿名枚举/`using namespace` 歧义；std 对拍迁 cxx14 TU；显式 using 声明；辅助 TU 保留旧 glibc 空宏前置定义 |
| `docs/验证/1.1.5/cstdint.md` | 重写 | 本报告（最终态口径与登记） |

未改 `include/cxx14/cstdint.hpp`、`include/cxx14/detail/platform/compiler/stdint.hpp`、`tests/CMakeLists.txt`、`tests/cxx14/README.md`、`docs/test-contract/**`、其它模块。

## 6. 构建与验证（本机 g++ 13.3.0 / clang++ 18.1.3，串行 `-j2`）

```bash
# G1 严格档（45 文件 × g++/clang++ × c++98/c++14）：0 fail（见 atomic.md §7 同轮记录）
bash /home/honor/桌面/tmp/cxx14-iron-probes/g1/g1_strict_all.sh
# 构建 + ctest（build 目录 /home/honor/桌面/tmp/cxx14-iron-builds/g1-{gcc,clang}）
ctest --test-dir /home/honor/桌面/tmp/cxx14-iron-builds/g1-gcc \
      -R "^cxx14_test_(unit_cxx14_cstdint_|cxx14_cstdint_)" -j2   # 6 项：5 unit + 1 cxx14
# C++98 桌面探针（不入库）
g++ -std=c++98 -pedantic-errors -Wall -Wextra -Werror -I include -c \
    /home/honor/桌面/tmp/cxx14-115-probes/cstdint/probe_cxx98_nothrow.cpp -o /dev/null
```

| 结果 | 值 |
|---|---|
| ctest（cstdint 范围） | **6/6 PASS**（5 unit + 1 cxx14），g++ 与 clang++ 各一轮；G1 合计 **41/41 PASS** |
| 严格档 | 45 个 G1 测试文件 g++/clang++ 0 fail（cstdint 6 TU 均 0 告警）；`cstdint_conv_test.cpp` 不再因 `long long`/无符号比较/`1.9` 告警失败 |
| C++98 探针 | 419 项断言通过（GCC 13.3 / Clang 18.1 + `-Wno-deprecated-builtins`）；C++14 TU 425 static_assert |
| 闸门 | `test_purity.py` G1 范围 0 违规；`check_test_includes.py` PASS；`check_license_headers.py` bad=0 |
| 全量 327 | 按任务要求**未跑**；只做本模块相关构建/探针 |

## 7. 跨模块发现 / 风险 / 交接

1. **旧 glibc 宏门控的普遍性（已在本模块测试侧闭环）**：任何在 C++98 下先 `#include <stdint.h>` 再包含 `cxx14` 头（经 `atomic`/`chrono`/`cstddef`/`future` 等间接拉入定宽类型）的测试，在 glibc 2.12 上都会遇到 limits/`*_C` 宏缺失；本模块 5 个既有单测的该问题已通过辅助 TU + include 顺序/空宏修复（§2.3），其他模块归各自 owner。`cxx14/cstdint.hpp` 内部已在 include 前临时定义宏，宿主头首次包含由 cxx14 控制时天然可用。
2. **旧 GCC 名字查找**：`using namespace cxx14` 块作用域 + 全局同型别名在 GCC 4.4 判歧义；cstdint 单测已改显式 using 声明，其他模块如出现同类写法归各自 owner。
3. **C++14 测试注册**：`tests/cxx14/cstdint/` 由 CMake AUTO 模式在支持 C++14 的编译器注册；GCC 4.4/Clang 3.4 不注册，不新增旧机构建失败（矩阵口径归 gate/lead）。
4. **docs 债**：`docs/test-contract/cxx14.md` 的计数（unit/cxx14 TU、负向数、cstdint/cstddef 行）由契约 owner 同步；本报告与源码/测试已按最终态核对（cstdint 6/6、无 cstdint 专属负向）。
5. **1.1.6 交接**：cstdint 异常规范面为 **N/A 闭环**（无声明对象）；若后续为 cstdint 增加函数/类（如 C++20 扩展），需重审 `noexcept` 面并更新 C++14 对拍与 C++98 回归。旧 GCC 4.4 真机 `stdint_limits` 兜底路径仍属编译期验证（本机无旧 GCC 真机），由总验证轮覆盖。
