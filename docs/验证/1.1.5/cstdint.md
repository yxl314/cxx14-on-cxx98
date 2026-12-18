# cstdint 模块 · 1.1.5 属性审计报告（noexcept / throw() / 异常规范）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.5 / **noexcept / throw() / 异常规范** |
| 模块 | `cstdint`（`include/cxx14/cstdint.hpp`、`include/cxx14/detail/platform/compiler/stdint.hpp`、`stdint_limits.hpp`；`tests/unit/cxx14/cstdint*`、`tests/cxx14/cstdint/*`） |
| worktree / 分支 | `/home/honor/桌面/tmp/cxx14-115-worktrees/cstdint` / `ver115/cstdint`（基于 `84acc17ae`；commit 见 `git log -1`） |
| 参考 | C++14 **[cstdint.syn] / [cstdint]**（N4140）；**vendored GCC 6.4 `include/c++/6/cstdint` + 宿主 `<stdint.h>` 链**；宿主 glibc `<stdint.h>`（本机 2.39 / LP64；旧机 2.12 / CentOS 6 仅日志核对）；GCC 13.3 std 对拍 |
| 编译器 | 本机 **GCC 13.3.0 + Clang 18.1.3**（`-std=c++98` / `-std=c++14`，`-pedantic-errors -Wall -Wextra -Werror`）；旧机 **GCC 4.4.7 / Clang 3.4**（CentOS 6）仅基于 lead 预验收日志评估，未在本机复跑 |
| 结论 | **P0 = 0（N/A 面）**：cstdint 公开面只有 **28 个定宽类型别名 + 55 个 limits/常量构造宏**，**0 个类/函数/成员/模板/运算符**；3 个头与全部测试/support 中 `throw` / `noexcept` / `try` / `catch` **命中 0**。异常规范只能附着于函数声明，本模块**没有任何可写 `noexcept`/`throw()` 的声明对象**，因此“应无条件 noexcept 却缺 / 本可抛却标 `throw()`（terminate 风险）/ `throw()` 体内可抛调用”三类问题均无对象；不存在漏标 `noexcept` 的函数，亦无 `atomic_init`/`atomic_flag`/fence/compare_exchange 面（属 `atomic` 模块）。新 C++14 标准模式测试以 **397 条 static_assert + 1 TEST** 把别名同型、标量表达式 `noexcept` 恒真、`is_nothrow_*` 与 std 对拍锁定为可执行证据。<br>**P1 / B（登记，延续 1.1.4，未改）**：B1 = C 类宏面（`WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX`、`WINT_*`）不承诺；B2 = C++98 无移动语义（标量 move 即拷贝）；**N/A 面登记**（异常规范族无对象）。<br>**P2 = 4（测试 2 + 跨编译器观察 1 + docs 债 1）**：① 新增 C++14 标准模式对拍测试；② **旧机（GCC 4.4.7 / Clang 3.4）cstdint 测试失败簇**（非异常规范：旧 glibc 2.12 宏门控 + include 顺序、GCC 4.4 名字查找歧义、既有 `long long`/告警）——按 lead 指示“不必为此改测试或头文件”，仅登记证据与机制；③ 桌面 C++98 探针（不入库，GCC/Clang 双编译器 419 项）；④ `tests/cxx14/README.md` 计数陈旧（写范围外） |
| 测试 | 新增 `tests/cxx14/cstdint/cstdint_cxx14_exception_spec_test.cpp`（1 TEST，210 行；GLOB 自动注册为第 14 个 cxx14 TU）；既有 unit 5 TU 未改 |
| 源码改动 | **无**（P0 = 0；非异常规范面；按纪律不写伪修复） |
| 结果 | 本模块 5 unit + 1 cxx14 目标构建通过，`ctest` **6/6 PASS**；新测试严格档 GCC/Clang 0 告警；C++98 探针 g++/clang++ 通过；负向 cxx14 **6/6 PASS**；`check_license_headers` bad=0、`check_test_includes` PASS、`test_purity` 8 项 FAIL 0 |

## 1. 审计口径与关键事实

- **事实源**：
  - `include/cxx14/cstdint.hpp`（100 行）：只 `#include` 两个 detail 平台头 + 28 条 `using detail::<别名>;`；头注释明确“公开头只做 include + using 转发（0 可执行行）”“28 别名与 55 宏统一取宿主 `<stdint.h>`”“旧 glibc 2.12 在 C++98 下用 `__STDC_LIMIT_MACROS`/`__STDC_CONSTANT_MACROS` 门控，detail 头 include 前临时定义、include 后恢复”。
  - `include/cxx14/detail/platform/compiler/stdint.hpp`（98 行）：L37–53 在 `#include <stdint.h>` 前临时定义 `__STDC_LIMIT_MACROS`/`__STDC_CONSTANT_MACROS`、包含后恢复原状态；28 个宿主 typedef（`typedef ::int8_t int8_t; …`）+ fast 族/精确宽度取自宿主 `<stdint.h>`。
  - `include/cxx14/detail/platform/compiler/stdint_limits.hpp`（246 行）：55 个 `#ifndef` 守卫宏（45 个 MIN/MAX/limits + 10 个 `*_C` 常量构造宏），与 `stdint.hpp` 同源宿主 `<stdint.h>`。
  - 无 `include/cxx14/cstdint/**` 子目录、无 cstdint 专属负向用例、无 `tests/cxx14/cstdint/`（本轮新增 1 文件）。
- **结构扫描（1.1.4 已做，本轮复核）**：3 个头中 `class`/`struct`/`union`/`enum`/`template`/`explicit`/`operator`/`virtual`/访问说明符 = **0**；公开面 = 28 别名 + 55 宏。
- **异常规范面实际扫描（本轮）**：
  - `include/cxx14/cstdint.hpp` + `detail/platform/compiler/stdint.{hpp}` + `stdint_limits.hpp`：`throw` / `noexcept` / `try` / `catch` **0 命中**。
  - `tests/unit/cxx14/cstdint*`（含 `support_cstdint.hpp`）与 `cxx14_std14_checks.hpp`：无 `throw` 关键字/`throw()` 异常规范、无 `noexcept` 运算符、无 `try`/`catch`；既有测试仅在 `cstdint_special_members_test.cpp:76-81` 使用 `cxx14::is_nothrow_*` 六个 trait 名（`CXX14_STATIC_ASSERT`，1.1.4 补）。
- **逐 API 对照 C++14 与 GCC 6.4**：

| 候选对象 | GCC 6.4 `c++/6/cstdint` 形态 | C++14 标准 | 本库 | 异常规范判定 |
|---|---|---|---|---|
| 头文件整体 | `#if __cplusplus < 201103L` → `#error`（`bits/c++0x_warning.h`）；否则 `#include <stdint.h>`（`_GLIBCXX_HAVE_STDINT_H`）+ `namespace std { using ::int8_t; … }`；**无类/函数/模板/异常规范** | [cstdint.syn] 仅 28 个类型别名 + limits/常量构造宏（无函数/类模板） | C++98 兼容实现：28 `using detail::T` + 宿主源宏；无函数 | **无声明可附异常规范；GCC 6.4 同样零 `noexcept` 记号 → 一致（N/A）** |
| 28 个类型别名 | `using ::intN_t;`（宿主 typedef） | 实现定义宽度、与 std 同名同型 | 28 `using detail::T`（宿主 typedef 转发） | 类型别名不携带异常规范；标量类型构造/拷贝/赋值/析构/转换均为标准内建操作，**恒不抛**（C++14 `is_nothrow_*` 全 true）→ A |
| 55 个宏（45 limits + 10 `*_C`） | 经 `<stdint.h>` 的 `#define`（C 宏，无异常规范概念） | C 宏；`*_C` 展开为 `int_leastN_t`/`intmax_t` 常量（宿主实现定义） | `#ifndef` 守卫、宿主优先；值/宽度/类型与 std 同源 | 宏展开均为标量整型常量表达式，**`noexcept(M)` 恒 true**；无函数调用/分配 → A |
| 异常规范相关的函数/成员/运算符 | 0 | 0 | 0 | **N/A** |
| `atomic_init`/`atomic_flag`/fence/`compare_exchange` | —（`<atomic>`，非本模块） | — | — | 属 `atomic` 模块，见 `docs/验证/1.1.5/atomic.md` |

- **为什么没有 P0**：P0 在本轮定义为“std/库应有 `noexcept` 却缺（或标 `throw()`）造成 C++14 合法形态不可编译/terminate 风险；或 `noexcept(expr)`/`is_nothrow_*` 与 std 对拍不一致；或 `throw()` 体内有可抛调用”。cstdint 无任何函数声明 → 前两类无对象；标量操作由语言保证不抛，且 `noexcept`/trait 对拍全一致（§2）；`throw()` 体内可抛调用无对象。故 **P0 = 0**（不是“漏修”，而是该属性族在本模块结构性 N/A）。
- **旧编译器/多平台异常规范面**：三头无 `throw()`/`noexcept` 记号、无条件编译分支；`#if defined(_WIN32)`/`__GLIBC__` 等平台门控只影响宏来源与别名 typedef，不改变异常规范。新 C++14 测试由 `CXX14_ENABLE_CXX14_TESTS=AUTO` 门控（旧 GCC 4.4 / Clang 3.4 无 `-std=c++14` 支持 → **不注册**，不会新增旧机失败）。旧机上既有单元测试的失败属宏门控/告警/名字查找（§4.3），与异常规范无关。

## 2. noexcept / is_nothrow 对拍结果

1. **入库 C++14 标准模式测试** `tests/cxx14/cstdint/cstdint_cxx14_exception_spec_test.cpp`（210 行；1 TEST）：
   - 只经公开聚合头 `<cxx14/cstdint.hpp>` + `support/cxx14_std14_checks.hpp` + `<cstdint>`/`<cstddef>`/`<type_traits>`/`<utility>`；编译标准 `-std=c++14`（tests/CMakeLists.txt 源文件级）；无平台/标准分支。
   - **编译期对拍（397 条 static_assert）**：
     - 28 别名 × 12 项 = 336：`std::is_same<cxx14::T, std::T>`；`noexcept(cxx14::T()) == noexcept(std::T())`；拷贝构造 `noexcept` 对拍；`static_cast<T>` 转换 `noexcept` 对拍；赋值 `noexcept` 对拍；`cxx14::is_nothrow_{default_constructible,copy_constructible,copy_assignable,move_constructible,move_assignable,destructible}<cxx14::T>` 与 `std::` 对拍且全 true（6 项）；`cxx14::is_nothrow_constructible<cxx14::T, int>`/`is_nothrow_assignable<cxx14::T&, int>` 与 `std::` 对拍且全 true（2 项）。
     - 55 宏 × `static_assert(noexcept(M))` = 55（45 MIN/MAX + 10 `*_C`）：宏展开必须是 noexcept 标量常量表达式。
     - 6 条算术/转换/比较表达式 `noexcept`：`int64_t(uint32_t(1))`、`intmax_t(UINTMAX_C(1))`、`int32_t(1)+uint32_t(2)`、`uint64_t(8)/uint32_t(2)`、`INT64_C(1)+UINT64_C(1)`、`PTRDIFF_MAX>0 && SIZE_MAX>0`。
   - **运行期**：`TEST(CstdintCxx14ExceptionSpec, TypesTraitsMacrosAndExpressionsAreNoexcept)` 含 13 条 `EXPECT_TRUE`/`EXPECT_EQ`（`noexcept(cxx14::int8_t())`、`noexcept(cxx14::int64_t(INT64_C(1)))`、`noexcept(INT64_MIN)`、`noexcept(UINTMAX_C(1))`、`noexcept(SIZE_MAX)`、`noexcept(PTRDIFF_MAX > 0)`、`noexcept(static_cast<cxx14::uint64_t>(cxx14::int32_t(-1)))`、`noexcept(cxx14::int32_t(1)+cxx14::int32_t(2))`、`is_same<intptr_t>`、`is_same<intmax_t>`、`sizeof(int64_t)==sizeof(INT64_C(1))`、`INTMAX_C(1)`/`UINTMAX_C(2)` 类型与值）。
2. **桌面 C++98 探针**（`/home/honor/桌面/tmp/cxx14-115-probes/cstdint/probe_cxx98_nothrow.cpp`，不入库）：
   - 28 别名 × 10 个 `cxx14::is_nothrow_*`（`is_nothrow_default_constructible`/`copy_constructible`/`copy_assignable`/`move_constructible`/`move_assignable`/`destructible`/`constructible<T,int>`/`assignable<T&,int>`/`constructible<T,T>`/`assignable<T&,T>`）= 280；28 别名 × GCC/Clang 内建 `__has_nothrow_constructor`/`__has_nothrow_copy`/`__has_nothrow_assign` = 84；55 宏 `sizeof(M) >= 1` = 55；**共 419 项断言**（C++98 下以 `typedef char check[(cond)?1:-1]` 编译期校验）。
   - `g++ -std=c++98 -pedantic-errors -Wall -Wextra -Werror -I <worktree>/include -c` → **rc=0**（0 告警）；`clang++` 同旗标 + `-Wno-deprecated-builtins` → **rc=0**（Clang 18 对 `__has_nothrow_*` 报 `-Werror,-Wdeprecated-builtins`，属工具链弃用而非本库问题；`#if defined(__has_nothrow_constructor)` 不成立——内建不是预处理宏，故用 `__GNUC__ || __clang__` 守护）。
   - 结论：C++98 严格档下 28 别名/55 宏的 nothrow trait 全部为 true，与 C++14 std 一致。
3. **using-directive 名字查找探针**（`probe_using_dir.cpp`、`probe_using_same.cpp`、`probe_using_choice.cpp`，桌面不入库）：
   - `using namespace cxx14;` 在块作用域 + 全局 `::int32_t`/`::uint64_t`（同型别名）：**GCC 13.3 / Clang 18.1 `-std=c++98 -pedantic-errors -Wall -Wextra -Werror` 均通过**；同型最小探针 `probe_using_same.cpp` 两编译器通过；异型探针 `probe_using_choice.cpp`（`int` vs `long`）现代 GCC 仍报 `reference to 'my_t' is ambiguous`。→ 现代编译器对“using-directive 带来同型候选”不判歧义；GCC 4.4.7 判歧义（§4.3）。
4. **既有测试**：`tests/unit/cxx14/cstdint_{const,conv,ref,special_members,test}_test.cpp` 未改；`ctest` 5/5 通过（1.1.1–1.1.4 行为无回归）。

## 3. P0：无

- 0 个异常规范声明对象；0 个应 `noexcept` 而缺失的函数；0 个 `throw()` 可抛调用；0 个 `noexcept(expr)`/`is_nothrow_*` 与 std 的不一致（397 条 C++14 static_assert + 419 项 C++98 探针 + 运行期 13 项断言）；28 别名与 std 同型（`is_same` 28/28），55 宏值与展开类型同源宿主、与 std 逐项一致（1.1.4 已对拍、本轮 `noexcept(M)` 锁定）。
- 说明：C++98 下无 `noexcept` 运算符，本模块亦不使用 `throw()`（无函数）；C++14 模式下以 `noexcept(expr)` 直接对拍，等价性成立；`noexcept` 关键字属 C++11 语法，未在 C++98 头中出现。

## 4. P1 / B 与 P2 登记

### 4.1 P1 / B（登记，延续 1.1.4，不改）

| 编号 | 项 | 本轮处置 |
|---|---|---|
| B1（1.1.4） | C 类宏面：`WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX`（及 `WINT_*`）非定宽整型域，cstdint 不承诺（1.1.1 登记；glibc 下经宿主 `<stdint.h>` 传递仍可用） | 延续；与异常规范无关，不改 |
| B2（1.1.4） | C++98 无移动语义：标量别名的 C++14 移动即拷贝（trivially copyable，行为无差异） | 延续；`is_nothrow_move_*` 在 C++98 与 C++14 均 true；不改 |
| N/A（本轮新增登记） | **异常规范族在 cstdint 无对象**：公开面只有标量类型别名与 C 宏，无类/函数/成员/运算符/模板；`throw()`/`noexcept` 无法附着；`atomic_init`/`atomic_flag`/fence/compare_exchange 不在本模块 | 登记结论；不做伪改动 |

### 4.2 P2-1（测试）：新增 C++14 标准模式异常规范对拍

- `tests/cxx14/cstdint/cstdint_cxx14_exception_spec_test.cpp`（210 行；1 TEST；397 static_assert + 13 运行期断言）。
- 自动注册：`tests/CMakeLists.txt` 的 `GLOB_RECURSE tests/cxx14/*/*_test.cpp`（AUTO 模式，本机 GCC 13.3 支持 `-std=c++14` → 注册）；本 worktree 基线 `cxx14` 标准模式 TU **13 → 14**（合并 `ver115/atomic` 的 1 个 cxx14 TU 后为 15）。
- 标签：`cxx14_public;cxx14_std14;cxx14_module_cstdint`。
- 严格档：`g++`/`clang++ -std=c++14 -pedantic-errors -Wall -Wextra -Werror -I include -I tests -isystem third_party/googletest/include -isystem third_party/googletest -c` 均 **rc=0**（0 告警）。

### 4.3 P2-2（旧机跨编译器观察；非异常规范，未改测试/头文件；由 lead 汇总处理）

> 依据：`/home/honor/桌面/tmp/cxx14-115-verify/centos6-logs-84acc17ae/` 的 `gcc-O2-build-keepgoing.log` / `clang-O2-build-keepgoing.log`。按要求“GCC 4.4 / clang 3.4 可用性由 lead 汇总后统一处理，不必为此改测试或头文件”，本轮仅登记证据与机制，未改任何既有测试/头文件。

**(a) 旧 glibc 2.12 宏门控 + 测试 include 顺序（GCC 4.4.7 主因）**

- 机制：`cxx14/cstdint.hpp` → `detail/platform/compiler/stdint.hpp:37-53` 在 `#include <stdint.h>` 前临时定义 `__STDC_LIMIT_MACROS`/`__STDC_CONSTANT_MACROS` 并在包含后恢复（`cstdint.hpp`/`stdint.hpp` 头注释；消费方无需自行定义），`stdint_limits.hpp` 再补 `#ifndef` 守卫宏。但若**测试先 `#include <stdint.h>`**（`cstdint_const_test.cpp:29`、`cstdint_conv_test.cpp:30`、`cstdint_ref_test.cpp:33`、`cstdint_special_members_test.cpp:31` 均在 `#include <cxx14/cstdint.hpp>` 之前），旧 glibc 2.12 在首次包含时未见到门控宏 → limits/`*_C` 宏不定义；此后 detail 头临时定义也因 `<stdint.h>` include guard 无法补回 → `INT64_MAX`/`UINT32_MAX`/`INT64_C` 等“在此作用域中尚未声明”。
- 证据（GCC 4.4.7）：
  - `cstdint_const_test.cpp`：42 处 `错误：'INT64_MAX'/'UINT32_MAX'/'INT8_MIN'/'UINT64_MAX'/'INTMAX_MAX'/'SIZE_MAX'/'PTRDIFF_MIN'/… 在此作用域中尚未声明`（L172/175/178/180/184-185/205-216/219-229/232-234 等）。
  - `cstdint_conv_test.cpp`：94 处 cstdint 相关错误；含 `INT64_MAX`/`UINT64_MAX` 未声明（L319-323）与既有 `long long`/`1LL`/`0x…LL` 诊断（L60-61、107-108、283/287-289、321-323 等，`ISO C++ 1998 不支持 'long long'`/`使用 C99 long long 整数常量`）。
  - `cstdint_ref_test.cpp`：84 处；含 `INT64_MAX`/`UINT64_MAX` 未声明（L190-191、237-238）及 `testing::AssertionResult` 相关匿名类型/转换错误（L181-187）。
  - `cstdint_special_members_test.cpp`：8 处；仅名字查找歧义（见 (b)），无宏缺失。
  - **`cstdint_test.cpp` 主 TU + `cstdint_test_host_first.cpp` + `cstdint_test_lib_first.cpp` 在 GCC 4.4.7 上构建链接通过**（`Built target cxx14_test_unit_cxx14_cstdint_test`）：`host_first` 在 `<stdint.h>` 前定义门控宏（support 头机制，1.1.4 已设计），`lib_first` 先 include cxx14 头，主 TU 中 cxx14 先于任何拉入 `<stdint.h>` 的头 → 均能拿到宏。→ 与 `cstdint.hpp` 注释机制自洽；这是**测试 include 顺序/旧 glibc 兼容**问题，不是异常规范或 cstdint 别名/宏值问题（宏值/类型 1.1.4 已与 std 逐项一致）。
- 证据（Clang 3.4 / CentOS 6）：`cstdint_const_test`、`cstdint_special_members_test`、`cstdint_test`（含辅助 TU）**构建通过**；仅：
  - `cstdint_conv_test.cpp:173:40` / `:174:28` `-Werror,-Wliteral-conversion`（`1.9` 隐式转 `int32_t`/`::int32_t` 改变值为 1；测试有意探测的浮点→整型隐式转换，1.1.4 已记录）；
  - `cstdint_ref_test.cpp:64:2` 匿名枚举作模板实参 → `-Werror,-Wunnamed-type-template-args`（L128-135 共 8 处，`-Werror` 升级；测试用匿名 enum 做宿主/别名同型引用探针，1.1.4 已记录）。
  - → Clang 3.4 不涉及旧 glibc 宏门控失败（其 `<stdint.h>`/gtest 链路下宏可用），失败为既有测试写法在现代/旧 Clang `-Werror` 下的告警簇，非本轮新增。

**(b) GCC 4.4.7 块作用域 `using namespace` 名字查找歧义（非异常规范，1.1.4 遗留）**

- `tests/unit/cxx14/cstdint_special_members_test.cpp:126-133`：函数块内 `using namespace cxx14; int32_t ux = 7; uint64_t uy = 8;`。
- GCC 4.4.7 日志（`gcc-O2-build-keepgoing.log:900-916`）：`错误：对‘int32_t’的引用有歧义`（候选 `/usr/include/sys/types.h:197 typedef int int32_t` 与 `include/cxx14/detail/platform/compiler/stdint.hpp:64 typedef int32_t cxx14::detail::int32_t`）；`对‘uint64_t’的引用有歧义`（候选 `/usr/include/stdint.h:56 typedef long unsigned int uint64_t` 与 `stdint.hpp:69 cxx14::detail::uint64_t`）；随后 `expected ';' before 'ux'/'uy'`、`'ux'/'uy' 尚未声明`。
- 现代 GCC 13.3 / Clang 18.1：同型候选不报歧义（探针 `probe_using_dir.cpp`/`probe_using_same.cpp` 通过；异型对照 `probe_using_choice.cpp` 仍报歧义）→ 现代可编译，GCC 4.4.7 判歧义是旧编译器名字查找行为差异；**非异常规范、非 cstdint 实现错误**，是否在旧机门禁中豁免/调整该测试由 lead 统一决定（本轮未改）。
- 注：`long long`/`1LL` 在 `cstdint_conv_test.cpp` 属既有测试的 C++98 严格档问题（1.1.4 已记录；本地 `-pedantic-errors` 严格档编译该 TU 也会失败 69/51 行，CMake 构建通过）；与本轮无新增关系。

### 4.4 P2-3（测试补充）：C++98 探针（桌面，不入库）

- `/home/honor/桌面/tmp/cxx14-115-probes/cstdint/probe_cxx98_nothrow.cpp` 等（419 项断言；GCC/Clang rc=0，见 §2）；证明 C++98 严格档下 `cxx14::is_nothrow_*` 对 28 别名全 true、内建 `__has_nothrow_*` 全 true、55 宏均可展开参与常量表达式。

### 4.5 P2-4（docs 债，写范围外）

- `tests/cxx14/README.md` 仍写“仅 type_traits”（实际 1.1.4 后 13 type_traits + atomic 1 + 本轮 cstdint 1 = 15 TU，跨 worktree）；`docs/test-contract/` 无 cstdint 专属契约文件（1.1.4 亦未建）；由 lead 汇总轮统一同步。本轮未改 README/契约。

## 5. 变更文件

| 文件 | 动作 | 说明 |
|---|---|---|
| `tests/cxx14/cstdint/cstdint_cxx14_exception_spec_test.cpp` | 新增 | C++14 标准模式异常规范对拍：28 别名 × 12 项 + 55 宏 + 6 表达式 = 397 static_assert + 1 TEST/13 运行期断言 |
| `docs/验证/1.1.5/cstdint.md` | 新增 | 本报告 |

未改：`include/cxx14/cstdint.hpp`、`include/cxx14/detail/platform/compiler/stdint{.hpp,limits}`、`tests/unit/cxx14/cstdint*`、`tests/CMakeLists.txt`、`tests/cxx14/README.md`、`docs/test-contract/**`、其它模块文件。

## 6. 构建与验证（串行，`-j2`）

```bash
# 1) 配置（build 目录在 worktree 外 /home/honor/桌面/tmp/cxx14-115-builds/cstdint）
cmake -S /home/honor/桌面/tmp/cxx14-115-worktrees/cstdint \
      -B /home/honor/桌面/tmp/cxx14-115-builds/cstdint -DCMAKE_BUILD_TYPE=Debug
# 输出：cxx14 标准模式测试：注册 14 个 TU；单元 256 TU，集成 17 TU，回归 41 TU

# 2) 仅构建本模块 5 unit + 1 cxx14 目标（含新增），-j2 → rc=0，0 告警
cmake --build /home/honor/桌面/tmp/cxx14-115-builds/cstdint -j2 --target \
  cxx14_test_unit_cxx14_cstdint_const_test \
  cxx14_test_unit_cxx14_cstdint_conv_test \
  cxx14_test_unit_cxx14_cstdint_ref_test \
  cxx14_test_unit_cxx14_cstdint_special_members_test \
  cxx14_test_unit_cxx14_cstdint_test \
  cxx14_test_cxx14_cstdint_cstdint_cxx14_exception_spec_test

# 3) 模块测试
ctest --test-dir /home/honor/桌面/tmp/cxx14-115-builds/cstdint \
      -R 'cxx14_(test_unit_cxx14_cstdint|cstdint_cstdint_cxx14_exception_spec)' --output-on-failure
# 100% tests passed, 0 tests failed out of 6
#   #114 cxx14_test_unit_cxx14_cstdint_const_test
#   #115 cxx14_test_unit_cxx14_cstdint_conv_test
#   #116 cxx14_test_unit_cxx14_cstdint_ref_test
#   #117 cxx14_test_unit_cxx14_cstdint_special_members_test
#   #118 cxx14_test_unit_cxx14_cstdint_test
#   #316 cxx14_test_cxx14_cstdint_cstdint_cxx14_exception_spec_test（新增；cxx14_std14 1 项）

# 4) 负向 cxx14（未新增负向用例；既有回归）
python3 tools/run_negative_tests.py --repo . --module cxx14 --jobs 2 --filter cxx14
# 6 项，FAIL 0 项

# 5) 仓库守卫
python3 tools/check_license_headers.py   # total=853 derived=68 self=785 bad=0
python3 tools/check_test_includes.py     # PASS（0 条细粒度/detail include，0 个 detail 测试目录）
python3 tools/test_purity.py             # 8 项，FAIL 0（A 0 / C 0 / B 0）
```

严格档 / 跨编译器（均为 `-pedantic-errors -Wall -Wextra -Werror`）：

| 检查 | 命令要点 | 结果 |
|---|---|---|
| 新增 C++14 测试 | `g++ -std=c++14 -I include -I tests -isystem third_party/googletest/{include,.} -c tests/cxx14/cstdint/cstdint_cxx14_exception_spec_test.cpp` | **通过**（0 告警） |
| 新增 C++14 测试 | 同上 `clang++` | **通过**（0 告警） |
| C++98 探针 | `g++ -std=c++98 ... probe_cxx98_nothrow.cpp`（419 项） | **通过** |
| C++98 探针 | `clang++ -std=c++98 ... -Wno-deprecated-builtins probe_cxx98_nothrow.cpp` | **通过** |
| 既有 unit 严格档 | `cstdint_{const,ref,special_members,test}_test.cpp`：GCC 13.3 / Clang 18.1 均 **rc=0** | 通过（未改） |
| 既有 unit 严格档 | `cstdint_conv_test.cpp`：`-pedantic-errors` 下失败（GCC 69 / Clang 51 行） | **既有**：`long long`/`1LL` 探针（1.1.4 已知；CMake 构建通过），非本轮新增 |
| using-directive 探针 | `probe_using_dir.cpp` / `probe_using_same.cpp` GCC 13.3 + Clang 18.1 C++98 严格档；异型对照 `probe_using_choice.cpp` | 同型通过；异型现代 GCC 报歧义 |
| 旧机日志 | `gcc-O2-build-keepgoing.log` / `clang-O2-build-keepgoing.log`（CentOS 6） | 见 §4.3；非异常规范，未改测试/头文件 |

说明：本机工具链为 GCC 13.3 / Clang 18.1；三机 O2 严格验证与旧机（GCC 4.4.7 / Clang 3.4）统一处理留给总验证轮 / lead。

## 7. 跨模块发现 / 风险 / 1.1.6 交接

- **跨模块（旧 glibc 宏门控的普遍性）**：任何在 C++98 下先 `#include <stdint.h>`/`<cstdint>` 再包含 `cxx14::` 头（尤其经 `atomic`/`chrono`/`cstddef`/`future` 等间接拉入定宽类型）的消费方/测试，在 CentOS 6（glibc 2.12）上都会遇到 limits/`*_C` 宏未定义；`cxx14/cstdint.hpp` 的 detail 方案只在“首次包含 `<stdint.h>` 由 cxx14 控制”时生效。本模块 4 个既有测试即因此失败（§4.3(a)）；建议 lead 评估其他模块测试是否同样先 include 宿主 `<stdint.h>`，并在汇总轮统一决策（测试 include 顺序或门控宏预处理）。
- **旧 GCC 名字查找**：`using namespace cxx14;` 块作用域与全局同型别名在 GCC 4.4.7 判歧义（§4.3(b)）；其他模块测试若使用类似块作用域 `using namespace cxx14;` 且同名全局 typedef 存在，旧机可能同样失败。现代 GCC/Clang 无此问题。
- **新增 cxx14 测试的旧机行为**：依赖 `CXX14_ENABLE_CXX14_TESTS` AUTO 探测；GCC 4.4 / Clang 3.4 无 C++14 支持 → 不注册该 TU，**不会新增旧机构建失败**；现代工具链上按 cxx14 严格档编译通过。
- **计数同步**：本 worktree `cxx14` 标准模式 TU 13 → 14；合并 `ver115/atomic`（+1）后主仓应为 15；`tests/cxx14/README.md` 仍写“仅 type_traits”，`docs/test-contract/` 无 cstdint 契约文件——写范围外，登记待汇总轮。
- **风险**：无源码/头文件改动 → 行为零回归风险；测试仅新增 1 个 GLOB 自动注册文件。`probe_cxx98_nothrow.cpp` 的 `__has_nothrow_*` 在 Clang 18 被弃用（需 `-Wno-deprecated-builtins`），探针不入库，不影响 CI。
- **1.1.6 交接**：cstdint 的异常规范面为 **N/A 闭环**（无声明对象）；后续如给 cstdint 增加函数/类（如 C++11 宏类型修正、C++20 `std::midpoint` 等扩展），需重新评估 `noexcept` 面并更新本报告与 `tests/cxx14/cstdint/cstdint_cxx14_exception_spec_test.cpp`；1.1.4 的宿主宏类型 P2（8/16 `_C` 宏展开为 `int`、`INT_FAST16/32` 为 `long`）仍为“std 同源”状态，不动。
