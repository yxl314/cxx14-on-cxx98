# cstddef 模块 1.1.9 审查报告（声明 / 链接 / ODR）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.9（声明与链接 / ODR：`static`/`inline`/`friend`/`using`/默认实参/hidden friend/`extern`/`extern "C"`/`extern template`/显式实例化/匿名命名空间/静态数据成员类外定义/占位符外部链接/跨 TU 实体唯一性与类型身份） |
| 模块 | cstddef（公开头 `include/cxx14/cstddef.hpp` 52 行 + 唯一类型定义头 `include/cxx14/detail/platform/compiler/stddef.hpp` 72 行；**库改动 0 行**：1.1.9 未发现 P0/P1 需改源码；新增 2-TU ODR 测试 2 组 4 TU、`NEG-STD: c++14` 负向 1 条；契约增量以交接文本提交（`docs/test-contract/cxx14.md` 属 task-236/lead 写域，按 lead 指示未直接改）；新增本报告；共享平台头只读未改） |
| 任务 | `task-229`（1.1.9 模块队列；owner `w118b-4`） |
| 分支 / 基线提交 | `ver119/integration` @ `a1a2f52a`（起点；共享工作区 `/home/wpx/桌面/tmp/cxx14-111-base` 含 lead/T0/T1 与其它 worker 未提交改动；只读基线，未 commit / 未切分支 / 未 push / 未 ssh） |
| 审查日期 | 2026-12-23 |
| 结论 | **P0 = 0**（公开 API 2-TU 实体身份/链接探针 8/8 配置 PASS，头文件无任何强/弱符号，无公开声明/链接/ODR 缺陷）；**P1 = 0**（无源码修复项；残留边界登记 B-13）；**P2 = 3**（①新增 2-TU ODR 正向 2 组 4 TU / 8 TEST；②新增 `NEG-STD: c++14` 负向 1 条（`offsetof` 宏不命名空间化）；③本报告 9 节 + cxx14 契约精确增量交接）；**B 类边界新增 1 项**：B-13（cstddef 1.1.9 声明/链接边界）；C/D 行不变（`nullptr_t`/`byte` 不提供） |
| 测试 | 新增 `tests/cxx14/cstddef/cstddef_cxx14_odr_link_test.cpp`（173 行 / 4 TEST / 4 个 `// CONTRACT:` 标记）+ `cstddef_cxx14_odr_link_test_tu2.cpp`（115 行，辅助 TU）；新增 `tests/unit/cxx14/cstddef_odr_link_test.cpp`（165 行 / 4 TEST / 4 个 `// CONTRACT:` 标记）+ `cstddef_odr_link_test_tu2.cpp`（93 行，辅助 TU）；新增 `tests/negative/cstddef/neg_cstddef_offsetof_not_namespaced.cpp`（24 行，`NEG-STD: c++14`）；`tests/cxx14/cstddef/` 5 主 TU + 1 辅助 TU / 22 TEST（原 4 TU / 18 TEST）；`tests/unit/cxx14/cstddef*` 7 主 TU + 3 辅助 TU / 38 TEST（原 6 主 TU + 2 辅助 TU / 34 TEST）；`tests/negative/cstddef/` 2→3 条；`tests/regression/cxx14/` 未改；契约 `docs/test-contract/cxx14.md` 未改（增量见 §6） |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64；cmake 4.2.3）：2-TU 测试严格档 8/8 PASS（g++/clang++ × c++98/c++14 × `-O2`）；外部 2-TU 探针 8/8 PASS（`-O0`/`-O2` × 两标准 × 两编译器）、`-m32` 4/4 PASS、`g++ -flto -Wodr` 2/2 PASS 0 告警、`nm -C` 仅用户符号；负向 cstddef 3/3 PASS、cxx14 14/14 PASS（两编译器）；`check_contract_refs --module cxx14` 5 项 PASS（137 标记/34 文件，+8/+2）；`test_purity --module cxx14 --gate` 与全量 `--gate` 16 项 0 FAIL；`check_test_includes` PASS（1468 条/21 头/0 detail）；`check_license_headers` `bad=0`（total=1166）；`platform_guard --gate` 10 项 FAIL 0；`layer_guard` PASS（162 头/0 违规）；`git diff --check` rc=0；独立 CMake 构建 + `ctest -R cstddef` **12/12 PASS** |
| 文件清单 | 新增 `tests/cxx14/cstddef/cstddef_cxx14_odr_link_test.cpp`、`cstddef_cxx14_odr_link_test_tu2.cpp`、`tests/unit/cxx14/cstddef_odr_link_test.cpp`、`cstddef_odr_link_test_tu2.cpp`、`tests/negative/cstddef/neg_cstddef_offsetof_not_namespaced.cpp`、本报告；**未改** `include/cxx14/cstddef.hpp`、`include/cxx14/detail/platform/compiler/stddef.hpp`（0 行改动）、`include/cxx14/detail/platform/**` 其它、`tests/CMakeLists.txt`、`tests/cxx14/README.md`、`tests/regression/cxx14/**`、其它模块写域、根文档、tools、version、`docs/test-contract/cxx14.md`（task-236 写域） |
| 独立构建/验证目录 | `/home/wpx/桌面/tmp/cxx14-119-build-w118b-4/`（`scratch/gtest_gcc|gtest_clang` 自建 gtest 1.8.1 静态库；`probes_cstddef/` 2-TU 探针与诊断日志；`build/` CMake 构建目录，cstddef 目标与 ctest 日志 `build.cstddef_build.log`；未写 `/tmp`，同机命令经 `flock /home/wpx/桌面/tmp/cxx14-build.lock`、`-j2`） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 公开面只有 `using` 转发与 1 个 POD 类型定义：头文件不产生任何函数/变量/模板/静态数据成员/占位符/`extern template`/`inline` 变量强或弱符号（`nm -C` 仅用户符号 `user_anchor(cxx14::detail::max_align_t*)`）；2-TU 链接成功且实体身份、尺寸、对齐、`offsetof` 跨 TU 一致（g++/clang++ × c++98/c++14 × `-O0`/`-O2` 8/8、`-m32` 4/4、`-flto -Wodr` 2/2）；无声明/链接/ODR 缺陷，**无库改动** |
| **P1 / P1-B** | **0** | 无 P0/P1 源码缺陷；C++98 无 `inline` 变量 / `extern template` / 显式实例化 / 别名模板等 1.1.9 审查面在本模块**无消费点**（见 §2.2 A3–A5），以 B-13 登记边界；不伪造可选设施 |
| **P2** | **3** | ①2-TU ODR 正向测试：C++14 1 组 2 TU / 4 TEST + C++98 单元 1 组 2 TU / 4 TEST（不同 include 顺序混链）；②负向 1 条 `NEG-STD: c++14`（`cxx14::offsetof` 命名空间化越界，锁 B-13）；③本报告 9 节 + `docs/test-contract/cxx14.md` 精确增量交接（§6） |
| **B 类边界** | 1 项新增（B-13） | cstddef 1.1.9 声明/链接边界：`max_align_t` 类型身份/修饰名来自 `cxx14::detail::max_align_t`；`offsetof` 仅全局宏；C++98 无 inline 变量/`extern template`/显式实例化/别名模板；MSVC/旧工具链未实机（详 §5） |
| **C 类（明确不提供）** | 不变 | `cxx14::nullptr_t`、`cxx14::byte` 不提供（1.1.8 既有；本轮无新增 C 项） |
| **D 类** | 不变 | 本轮无新增 D 项 |

## 1. 范围、口径与基线

- **依据**：`接口属性审查范围.md` §6（1.1.9 专章：§6.1 审计内容、§6.2 P 级定义、§6.3 共享基建与 2-TU 约定、§6.4 队列与验证）；`docs/1.1.9计划书.md`；`docs/铁面测试规范.md` R1–R16；`tests/cxx14/README.md`；`docs/test-contract/cxx14.md` §1 #19/#20/#25、§4、§7 B-10/B-11/B-12（cstddef 与 cstdint/umbrella 共享契约，无独立 `docs/test-contract/cstddef.md`）；`docs/验证/1.1.8/cstddef.md`（9 节格式基线、B-10/B-11/B-12 与 C 类口径）；`docs/验证/1.1.9/type_traits.md`/`tuple.md`（1.1.9 报告格式与新基线）。
- **C++14 参照基准**：`third_party/gcc-6.4/` 为唯一实现定义基准；本模块对应事实：`third_party/gcc-6.4/include/c++/6/cstddef` 仅 `#include <bits/c++config.h>` / `#include <stddef.h>`，C++11+ 下 `namespace std { using ::max_align_t; }`（`std::max_align_t` 为 `using` 转发）；GCC 6.4 的 `max_align_t` 本体来自编译器自带 `stddef.h`（不在 `third_party/gcc-6.4` 树内），与 C++11 [cstddef.syn]「POD 类型、对齐 >= 任何受支持标量类型」一致。宿主 `std`（libstdc++ 15.2 / libc++ 22）仅作 C++14 标准强制可观察语义补充：`std::size_t`/`std::ptrdiff_t` 同型（`std::is_same`）、`std::is_pod<cxx14::max_align_t>`、`alignof(cxx14::max_align_t) >= alignof(std::max_align_t)`。
- **写域**：`include/cxx14/cstddef.hpp`、`include/cxx14/detail/platform/compiler/stddef.hpp`、`tests/unit/cxx14/cstddef*`、`tests/cxx14/cstddef/**`、`tests/negative/cstddef/**`、`docs/验证/1.1.9/cstddef.md`。按 lead 协调（m02896）：`docs/test-contract/cxx14.md` 归 task-236/lead，**未直接修改**，精确增量见 §6；负向放 `tests/negative/cstddef/` 并用 `neg_cstddef_*` 前缀。共享平台头 `include/cxx14/detail/platform/**` 其余只读未改；`tests/CMakeLists.txt` 未改（GLOB 自动注册）。
- **基线状态（开工时）**：分支 `ver119/integration` @ `a1a2f52a`；`include/cxx14/cstddef.hpp` 52 行、`include/cxx14/detail/platform/compiler/stddef.hpp` 72 行均为 1.1.8 冻结形态（本轮 0 改动）；cstddef 既有测试：`tests/unit/cxx14/cstddef*` 6 主 TU + 2 辅助 TU / 34 TEST（`cstddef_const_test` 6、`cstddef_implicit_test` 5、`cstddef_nothrow_test` 5、`cstddef_ref_test` 9、`cstddef_special_members_test` 5、`cstddef_test` 4；辅助 `cstddef_test_host_first.cpp`、`cstddef_test_lib_first.cpp`），`tests/cxx14/cstddef/` 4 TU / 18 TEST（`cstddef_constexpr_auto_cxx14_test` 6、`cstddef_cxx14_a5_nothrow_test` 4、`cstddef_cxx14_align_attr_tls_test` 5、`cstddef_cxx14_virtual_final_test` 3），`tests/negative/cstddef/` 2 条（`neg_cstddef_max_align_t_not_weaker_than_{long_double,pointer}.cpp`），`tests/regression/cxx14/` 3 TU / 7 TEST；`docs/验证/1.1.9/` 无 cstddef 报告。
- **基线门禁（开工前）**：`check_contract_refs --module cxx14` → 5 项 PASS（129 标记/32 文件）；`run_negative_tests --module cstddef` → 2/2 PASS、`--module cxx14` → 14/14 PASS（g++、clang++）；`test_purity --module cxx14 --gate` → 16/16 PASS。`check_contract_refs`/`test_purity` 的 `--module cstddef` 均报「未知模块」（工具未注册 cstddef 独立契约/模块，属客观工具口径；CMake 侧存在 `cxx14_module_cstddef` 标签），故本模块契约/纯净度以 `--module cxx14` 与全量 `--gate` 复核（见 §7）。
- **定级口径（§6.2）**：**P0** = 违反标准强制可观察语义、导致 ODR/链接失败、默认实参吸参/不一致、占位符内部链接、跨 TU 地址/类型不一致、静态成员缺类外定义导致 odr-use 失败等，须修复并补正向/2-TU/负向证据。**P1/B** = C++98 无法等价实现或仅实现定义差异（inline 变量、`extern template`、显式实例化不可用），登记 B 并写清边界，不得写成 A。**P2** = 补测试、契约、报告、文档。

## 2. 审计：声明 / 链接 / ODR

### 2.1 方法与原始证据（全部本机真实执行）

1. **源码逐行审阅**（`include/cxx14/cstddef.hpp:1-52`、`include/cxx14/detail/platform/compiler/stddef.hpp:1-72`）：公开头仅 `#include <cstddef>`（`:36`）、`#include <cxx14/detail/platform/compiler/stddef.hpp>`（`:38`）、`namespace cxx14 { using ::std::ptrdiff_t; using ::std::size_t; using detail::max_align_t; }`（`:40-50`）；无函数/变量/模板/静态数据成员/属性/TLS/条件编译（仅 include guard `:7-8`）。类型定义头仅 1 个 `struct max_align_t`（`:57-67`：MSVC 无属性分支 `:57-58`、GNU/Clang `__attribute__((aligned))` 分支 `:60`；4 个直接成员 `:63-66`），无成员函数/静态成员/类外定义/匿名命名空间/条件编译（唯一 `#if CXX14_COMPILER_MSVC` 为平台选择，属 1.1.8 既有平台轴，非测试/标准宏分支）。
2. **符号表证据**（`nm -C`）：仅含 `#include <cxx14/cstddef.hpp>` + 1 个用户函数的 TU 编译后，g++ 与 clang++ 均只输出 `0000000000000000 T user_anchor(cxx14::detail::max_align_t*)`（`probes_cstddef/sym_tu.cpp`；`-O0 -std=c++98`）——头文件不产生任何强/弱符号，无重复定义/非 inline 强符号风险。修饰名显示 `max_align_t` 类型实体位于 `cxx14::detail`（`using` 转发不产生新类型/新符号），登记 B-13。
3. **外部 2-TU 探针矩阵**（`probes_cstddef/p98_{tu2,main}.cpp`、`p14_{tu2,main}.cpp`；`-Iinclude`，严格档）：
   - 8/8 配置 PASS：g++/clang++ × `-std=c++98`/`-std=c++14` × `-O0`/`-O2` → 全部 `compile=0 run=0`、`bad=0`；x86_64 实测 `offsetof(align_probe, value)=16`、`sizeof(cxx14::max_align_t)=48`、`alignof=16`。
   - `-m32` 4/4 PASS：g++/clang++ × c++98/c++14 → `bad=0`、`align=16`、`size=32`（`cxx14::max_align_t` 对齐 16，两编译器两标准一致；与 1.1.8 实测及 B-11 口径一致）。
   - `g++ -flto -Wodr` 2/2 PASS：c++98、c++14 各 `compile=0 run=0`、0 告警（`warnings=0`）。
   - 探针覆盖：`cxx14::size_t*`↔`std::size_t*`/`cxx14::ptrdiff_t`↔`std::ptrdiff_t` 双向指针传参同型编译通过且地址往返一致；`cxx14::max_align_t` 跨 TU 指针往返；`offsetof` 跨 TU 一致；`std::is_pod`/`alignof`/`is_same` C++14 oracle 一致。
4. **负向诊断实测**（新增 `tests/negative/cstddef/neg_cstddef_offsetof_not_namespaced.cpp`，`offsetof` 在 cstddef 公开面唯一宏）：
   - `g++ -std=c++14 -Iinclude -c ... -o /dev/null` → rc=1，`error: expected unqualified-id before ‘__builtin_offsetof’`（`:24:12`）。
   - `clang++ -std=c++14 -Iinclude -c ... -o /dev/null` → rc=1，`error: expected unqualified-id`（`:24:12`；note `expanded from macro 'offsetof'`，来自宿主 `__stddef_offsetof.h`）。
   - 语义：`cxx14::offsetof(...)` 经宿主宏展开为 `cxx14::__builtin_offsetof(...)`，命名空间限定后不是合法声明/表达式；若未来有人新增 `cxx14::offsetof` 函数/包装/对象式宏，本用例会编译通过而暴露「把宿主宏伪装成库公开 API」的声明面越界 → 锁 B-13。
5. **2-TU ODR 正向测试**（§4）运行：unit 4/4、cxx14 4/4（g++/clang++ 严格档）；CMake `ctest -R cstddef` 12/12 PASS（含既有 10 个 + 新增 2 个）。

### 2.2 逐项结论（按 §6.1 审计内容 A–D 判定）

| 项 | 结论 | 证据 |
|---|---|---|
| **A1 链接与 ODR / 跨 TU 实体唯一性** | 通过 | 公开面仅 using 转发 + POD 类型定义；2-TU 链接成功，类型身份（指针往返）、`sizeof`/`alignof`/`offsetof` 跨 TU 一致（探针 8/8、`-m32` 4/4、`-flto -Wodr` 0 告警）；`nm` 无头文件符号 |
| **A2 静态数据成员类外定义 / 内联函数/成员 / 占位符外部链接** | 不适用（无消费点） | `cstddef.hpp:40-50` 无静态数据成员、无函数/成员、无占位符；`stddef.hpp:57-67` 为纯成员 POD 结构体。无类外定义缺口（与 type_traits BUG-TT-017/1.1.8 BUG-TT-014 的静态 `value` 模式不同）；`functional/bind.hpp` 占位符归 T0/task-215，与本模块无交集 |
| **A3 `using` 声明/别名** | 通过（A） | `cxx14::size_t`/`ptrdiff_t` 为 C++98 合法 `using` 转发（`cstddef.hpp:44-45`），与宿主 `::std::size_t`/`::std::ptrdiff_t` 同型（2-TU 双向指针传参编译通过 + `std::is_same` true）；`cxx14::max_align_t` 为 `using detail::max_align_t;`（`:48`），定义唯一来源 compiler 轴（`stddef.hpp:57-67`），不引入新类型/新符号；无 `using` 类型别名模板（C++98 不可用，非本模块消费点） |
| **A4 默认实参 / 隐藏友元 / 重载 / `extern "C"` / `extern template` / 显式实例化** | 不适用（无消费点） | 头文件无函数声明（无默认实参/重载/`extern "C"`/hidden friend），无模板（无 `extern template`/显式实例化/`= delete`/`= default`）；C++98 无 `inline` 变量/`extern template`/显式实例化/别名模板适用面 → B-13 登记（不得写成 A 缺陷） |
| **A5 命名空间/可见性（公开 vs detail）** | 通过（B-13 边界） | 公开头仅导出 `cxx14::size_t`/`ptrdiff_t`/`max_align_t`；`offsetof` 为宿主全局宏，不进入 `cxx14`（负向用例锁）；`max_align_t` 实体修饰名 `cxx14::detail::max_align_t`（`using` 转发不新建类型，`nm` 可见），detail 名不属公开契约承诺（B-13）；无内部名泄漏/越界导出；`nullptr_t`/`byte` 不提供（C 类既有） |
| **A6 平台/工具链差异** | B-13 边界 | 类型定义在 compiler 轴：GNU/Clang 无参 `__attribute__((aligned))`（实测 x64/i386 对齐 16），MSVC 无属性（成员自然 ABI 最大对齐，文档口径 x86/x64=8）；MSVC/Win32、GCC 6.4、GCC 4.4–5.4、macOS 未实机（同 1.1.8 B-11/B-13 口径） |

### 2.3 与 GCC 6.4 / 宿主 std 对照

- GCC 6.4 `<cstddef>` 的 `std::max_align_t` 是 `using ::max_align_t;`（编译器 `stddef.h` 提供），本库 `cxx14::max_align_t` 是 `using detail::max_align_t;`（本库 compiler 轴提供），两者语义一致（POD、对齐 >= 受支持标量最大对齐）；本库在 GNU/Clang 用无参 `aligned` 属性，宿主 `std::max_align_t` 对齐实测 x64=16、i386 g++=16 / clang=8 → 本库对齐**不更小**（x64 相等、clang i386 更大，过对齐对 POD 载体安全），与契约 §1 #19 及 B-11 口径一致。
- `std::size_t`/`std::ptrdiff_t` 与 `::size_t`/`::ptrdiff_t` 同型（libstdc++/libc++ 均 `using ::size_t`）；本库 `using ::std::size_t` 即与宿主 `std::size_t` 同型，2-TU 探针与 `std::is_same` 双重锁定。
- C++14 标准模式（`tests/cxx14/`）使用 `std::is_same`/`std::is_pod`/`alignof` oracle 属允许面（C++14 档）；C++98 单元测试（`tests/unit/cxx14/`）不做 std oracle（R10），仅用 `::size_t`/`::ptrdiff_t` 数据与 `offsetof`/`sizeof` 布局事实。

## 3. P1 判定与修复

### 3.1 P0 判定 = 0

公开 API 的声明/链接/ODR 面未发现 P0 缺陷：无占位符、无函数/变量/模板/静态成员、无重复强符号（`nm -C` 仅用户符号）、无默认实参/hidden friend/`extern`/`extern "C"`/`extern template`/显式实例化/匿名命名空间、无公开名泄漏；跨 TU 实体身份/尺寸/对齐/`offsetof` 一致（2-TU 探针 8/8、`-m32` 4/4、`-flto -Wodr` 2/2）；C++14 与 C++98 两标准模式与 GCC 6.4/宿主 std 对照无冲突。**无库源码改动**。

### 3.2 P1 = 0

本模块无 C++98 不可等价实现造成的 P1 源码缺陷，也无需要按 1.1.8 BUG-TT-014/1.1.9 BUG-TT-017 模式补类外定义的静态成员（`cstddef` 无静态数据成员）。C++98 不支持的 1.1.9 设施（`inline` 变量、`extern template`、显式实例化、别名模板）在本模块**无消费点**，不构成缺陷；将其登记为 B-13 边界（§5），不伪造可选设施、不新增无消费点公开 API/宏/属性。

### 3.3 为何不新增公开 API / 不做源码改动

- 公开面与 C++11 [cstddef.syn] 对齐：`size_t`/`ptrdiff_t`/`max_align_t` 已齐备，`offsetof` 由宿主 `<cstddef>` 转发；`nullptr_t`/`byte` 按 C 类政策不提供（1.1.8 既定）。
- 若为「声明面」新增 `cxx14::offsetof` 包装函数/对象式宏，会违反「宏不命名空间化」边界并引入 C++98 兼容风险（`offsetof` 对非标准布局类型行为、宏实参求值语义），且无消费点；负向用例 `neg_cstddef_offsetof_not_namespaced.cpp` 明确锁死该方向。
- 若为 `max_align_t` 增补函数/静态成员以「测试类外定义」属于无消费点设施，违反「不新增无消费点宏/设施」铁律；现有 2-TU 测试已覆盖其实体身份与布局一致性。

## 4. 测试变更

### 4.1 新增 2-TU ODR 测试（C++14 标准模式）

**`tests/cxx14/cstddef/cstddef_cxx14_odr_link_test.cpp`（173 行 / 4 TEST / 4 个 `// CONTRACT: cxx14:19` 标记）+ `cstddef_cxx14_odr_link_test_tu2.cpp`（115 行，辅助 TU）**：

- 主 TU 先 `#include <cxx14/cstddef.hpp>` 后 `#include <cstddef>`；辅助 TU 先 `<cstddef>` 后 `<cxx14/cstddef.hpp>`（跨 TU 不同 include 顺序混链）。
- `CstddefCxx14OdrLink.SizeAndDifferenceAliasesMatchStdAcrossTUs`：`std::is_same<cxx14::size_t, std::size_t>`、`std::is_same<cxx14::ptrdiff_t, std::ptrdiff_t>` 在主/辅 TU 两侧成立；`cxx14::size_t*`↔`std::size_t*` 双向指针传参 + 地址往返一致（`EXPECT_EQ(&lib_from_host, host_view)` 等 4 组）；`sizeof` 相等、有无符号性可观察。
- `MaxAlignEntityAndLayoutAgreeAcrossTUs`：`cxx14::max_align_t` 指针跨 TU 往返同一对象；`sizeof`/`alignof` 跨 TU 相等；`std::is_pod` 两侧 true；`alignof(cxx14::max_align_t) >= alignof(std::max_align_t)`；`offsetof(align_probe, value)` 跨 TU 相等且 `% alignof == 0`。
- `OffsetofMacroAgreesAcrossTUs`：`offsetof` 对同一标准布局类型（`char/int/long/double` 成员）跨 TU 计算 `second`/`third`/`fourth` 偏移一致，且单调、落在对象尺寸内。
- `DifferentHostIncludeOrdersAgreeAcrossTUs`：不同 include 顺序下别名同型、尺寸/对齐/`offsetof` 一致，`cxx14::size_t` 值经辅助 TU 指针往返仍为 7。

### 4.2 新增 2-TU ODR 测试（C++98 单元）

**`tests/unit/cxx14/cstddef_odr_link_test.cpp`（165 行 / 4 TEST / 4 个 `// CONTRACT: cxx14:19` 标记）+ `cstddef_odr_link_test_tu2.cpp`（93 行，辅助 TU）**：

- 纯 C++98、纯公开头（`<cxx14/cstddef.hpp>` + `<cstddef>`），无 std oracle、无条件编译、无 detail 名；主 TU 库头在前、辅助 TU `<cstddef>` 在前。
- `CstddefOdrLink.SizeAndDifferenceAliasesMatchHostAcrossTUs`：`cxx14::size_t`/`ptrdiff_t` 与 `::size_t`/`::ptrdiff_t` 双向指针传参编译期同型 + 地址往返；`sizeof`/有符号性事实。
- `MaxAlignEntityAndLayoutAgreeAcrossTUs`：`max_align_t` 跨 TU 指针身份；尺寸与对齐探针（`offsetof(align_probe, value)`）跨 TU 一致；`offsetof % sizeof(char)` 等布局事实（C++98 无 `alignof`，以 `offsetof` 探针为对齐代理，沿用既有 `cstddef_test.cpp` 口径）。
- `OffsetofMacroAgreesAcrossTUs`：`offsetof` 偏移跨 TU 一致且单调。
- `DifferentHostIncludeOrdersAgreeAcrossTUs`：两种 include 顺序跨 TU 混链一致。
- 注：C++98 下 `static_cast<::size_t>` 会触发 `<:` digraph 词法（`static_cast< ::size_t>` 需留空格）；测试按 `static_cast< ::size_t>(7)` 书写并在两编译器严格档实测通过。

### 4.3 新增负向（C++14 标准模式）

**`tests/negative/cstddef/neg_cstddef_offsetof_not_namespaced.cpp`（24 行）**：

- `NEG-STD: c++14`；`NEG-EXPECT: expected unqualified-id`；`NEG-LINE` 为第 24 行（`cxx14::offsetof(cxx14::max_align_t, __cxx14_max_align_long_double);`）。
- 契约点：`docs/test-contract/cxx14.md` #19（`offsetof` 转发宿主 C 标准宏）；对应 B-13。两编译器实测 rc=1（见 §2.1 第 4 项）。

### 4.4 计数变化

| 范围 | 1.1.8 基线 | 1.1.9 后 | 增量 |
|---|---|---|---|
| `tests/cxx14/cstddef/` | 4 主 TU + 0 辅助 TU / 18 TEST | **5 主 TU + 1 辅助 TU / 22 TEST** | +1 主 TU（odr_link）、+1 辅助 TU、+4 TEST |
| `tests/unit/cxx14/cstddef*` | 6 主 TU + 2 辅助 TU / 34 TEST | **7 主 TU + 3 辅助 TU / 38 TEST** | +1 主 TU、+1 辅助 TU、+4 TEST |
| cstddef 测试合计 | 10 主 TU / 52 TEST | **12 主 TU / 60 TEST** | +2 主 TU、+2 辅 TU、+8 TEST |
| `tests/negative/cstddef/` | 2 条 | **3 条** | +1 条（`NEG-STD: c++14`） |
| `docs/test-contract/cxx14.md` 契约标记 | 129 个 / 32 文件 | **137 个 / 34 文件**（`--module cxx14` 实测） | +8 标记（4 TEST × 2 主 TU）、+2 文件 |
| `tests/negative/cxx14/`（cxx14 模块自身负向） | 14 条 | 14 条（未改） | 0 |
| `tests/regression/cxx14/` | 3 TU / 7 TEST | 3 TU / 7 TEST（未改） | 0 |

## 5. B 类边界登记（P1/B）

**新增 B-13（提案；`docs/test-contract/cxx14.md` §7 待 task-236/lead 落盘）**：

> **B-13 | cstddef 1.1.9 声明/链接边界（声明面零实体 / 宏边界 / C++98 不可用设施）**：
> - `cxx14::max_align_t` 为 `using detail::max_align_t;` 转发，其类型实体与修饰名来自 `cxx14::detail::max_align_t`（`nm -C` 实测 `user_anchor(cxx14::detail::max_align_t*)`）；`detail` 名不属于公开契约承诺（自定义类型在 C++11 标准中即 `cstddef` 实现定义类型，本库实现为 `detail` 转发，与 1.1.8 `stddef.hpp` 文档口径一致）。
> - `offsetof` 为宿主 `<cstddef>` 的 C 标准宏，仅进入全局命名空间、不进入 `cxx14`（负向 `neg_cstddef_offsetof_not_namespaced.cpp` 锁）；本库不提供 `cxx14::offsetof` 包装/对象式宏，C++98 无标准宏命名空间化设施，属 B 类边界。
> - 公开面为「using 转发 + POD 类型定义」，无函数/变量/模板/静态数据成员/占位符/默认实参/隐藏友元/`extern "C"`/匿名命名空间/`extern template`/显式实例化；C++98 无 `inline` 变量、`extern template`、显式实例化、别名模板适用面（1.1.9 审查面在本模块无消费点，不得写成 A 缺陷）；1.1.9 无新增公开设施/宏/属性/TLS。
> - 2-TU 链接/ODR 以正向链接测试 + 跨 TU 实体身份/布局断言覆盖（`run_negative_tests` 只做 `-c` 编译，无法表达链接期负向，§6.3）。
> - 平台/工具链：GNU/Clang 无参 `__attribute__((aligned))`（x64/i386 实测 16）、MSVC 无属性（文档口径 8）；MSVC/Win32、GCC 6.4、GCC 4.4–5.4、macOS 未实机（本机 g++ 15.2.0 / clang++ 22.1.2 x64 与 `-m32` 实测）。

**B-10/B-11/B-12（1.1.8 既有，维持不变）**：B-10 标准属性零消费点（本模块公开面无 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 消费点，1.1.9 仍无）、B-11 对齐与 over-aligned/编译器边界（`max_align_t` 16/48（x64）、16/32（i386），宿主 std 对齐对照，无 aligned new 承诺）、B-12 TLS 无公开 API/无内部载体。本轮 1.1.9 未新增属性/TLS 消费点，B-10/B-12 口径不变；B-11 的 `max_align_t` 跨 TU 尺寸/对齐/偏移一致性由新增 2-TU 测试补强（不改 B 条目语义）。

**B-13 替代/合并建议**：task-236/lead 可将本条并入 §7（新 B-13）并在 §1 #19 测试证据追加本报告 §4 的 8 个 TEST；若倾向不新增 B 行，则最小口径为在 §7 B-11 追加一句「跨 TU 实体身份/布局由 `cstddef_odr_link_test` 系列锁定」并在 #19 测试证据追加引用（由 task-236/lead 决定）。

## 6. P1/P2 与文档交接

- **P0=0、P1=0**：无源码修复；B-13 提案见 §5。
- **P2=3**：
  - ①新增 2-TU ODR 正向 2 组 4 TU / 8 TEST（§4.1、§4.2）。
  - ②新增负向 1 条（§4.3），`tests/negative/cstddef/` 2→3。
  - ③本报告 9 节 + 下述 `docs/test-contract/cxx14.md` 精确增量交接。
- **`docs/test-contract/cxx14.md` 精确增量（未直接修改；交 task-236/lead 落盘）**：
  1. **§0 模块概览「测试目录」行 / 完成状态行 / A/B/C/D 计数**：
     - `tests/unit/cxx14/`：`21 个主 TU + 25 个辅助 TU / 106 个 TEST` → `21 个主 TU + 26 个辅助 TU / 110 个 TEST`（仅 cstddef 口径 +1 主 TU/4 TEST +1 辅助 TU；若其它 worker 已并行新增 cstdint/umbrella 测试，请以集成后实测总数为准，增量部分为 cstddef +1 主/+1 辅/+4 TEST）。
     - 标准模式对拍段：`cstddef 4 TU / 18 TEST` → `cstddef 5 TU / 22 TEST`；`12 TU / 50 TEST` → `13 TU / 54 TEST`（仅 cstddef 增量；全量 `tests/cxx14/` 快照计数由 lead 集成实测刷新，本模块 +1 TU）。
     - 负向：`tests/negative/cxx14/` 14 条**不变**；`tests/negative/cstddef/` 2→**3 条**（1.1.8 的 2 条 `max_align_t` 负向 + 1.1.9 新增 `neg_cstddef_offsetof_not_namespaced.cpp`）。建议在 §0「测试目录」行/§4 标题或备注登记「cstddef 负向目录 3 条（1.1.8 2 + 1.1.9 1）」；是否把 `tests/negative/cstddef/` 计入负向总数由 task-236/lead 定口径（`run_negative_tests --module cxx14` 仅跑 `tests/negative/cxx14/` 的 14 条，`--module cstddef` 跑 3 条）。
  2. **§1 #19「测试证据」列**：追加
     - `` `cxx14/cstddef/cstddef_cxx14_odr_link_test.cpp:TEST(CstddefCxx14OdrLink, SizeAndDifferenceAliasesMatchStdAcrossTUs)` ``
     - `` `cxx14/cstddef/cstddef_cxx14_odr_link_test.cpp:TEST(CstddefCxx14OdrLink, MaxAlignEntityAndLayoutAgreeAcrossTUs)` ``
     - `` `cxx14/cstddef/cstddef_cxx14_odr_link_test.cpp:TEST(CstddefCxx14OdrLink, OffsetofMacroAgreesAcrossTUs)` ``
     - `` `cxx14/cstddef/cstddef_cxx14_odr_link_test.cpp:TEST(CstddefCxx14OdrLink, DifferentHostIncludeOrdersAgreeAcrossTUs)` ``
     - `` `unit/cxx14/cstddef_odr_link_test.cpp:TEST(CstddefOdrLink, SizeAndDifferenceAliasesMatchHostAcrossTUs)` ``
     - `` `unit/cxx14/cstddef_odr_link_test.cpp:TEST(CstddefOdrLink, MaxAlignEntityAndLayoutAgreeAcrossTUs)` ``
     - `` `unit/cxx14/cstddef_odr_link_test.cpp:TEST(CstddefOdrLink, OffsetofMacroAgreesAcrossTUs)` ``
     - `` `unit/cxx14/cstddef_odr_link_test.cpp:TEST(CstddefOdrLink, DifferentHostIncludeOrdersAgreeAcrossTUs)` ``
     - 并在 #19「口径/边界」列或 §7 追加 B-13 引用（`offsetof` 仅全局宏、`max_align_t` 实体修饰名 `detail`、2-TU 跨 TU 身份/布局锁定）。
  3. **§4 负向测试清单**：14 条表不变；建议表后加一行说明「cstddef 负向（`tests/negative/cstddef/`，3 条：1.1.8 2 条 `max_align_t` 不弱于 long double/pointer + 1.1.9 `neg_cstddef_offsetof_not_namespaced.cpp`，`NEG-EXPECT: expected unqualified-id`，契约 #19/B-13）」——或按 task-236/lead 的 §4 口径处理。
  4. **§7 B 表**：新增 B-13 行（文本见 §5；若 task-236 已有 B-13 编号占用，请顺延并回填本报告 §5 引用）；§7 完成核对清单追加 `- [x] 负向 cstddef 3/3 PASS（两编译器）`。
  5. **§8 checklist**：追加 2-TU ODR 测试 / cstddef 负向 / `cxx14_module_cstddef` ctest 12/12 的核对项。
  6. **新增 §14（1.1.9 声明与链接）**：建议在 §10.x 或 §14 记录 1.1.9 变更——`cstddef`：库 0 改动；新增 2-TU ODR 2 组 4 TU/8 TEST、负向 1 条（`tests/negative/cstddef/` 2→3）、契约标记 129→137（+8 标记/+2 文件，`--module cxx14` 实测）、B-13；测试计数 unit cxx14 106→110（+4 TEST/+1 主 TU/+1 辅 TU）、`tests/cxx14/cstddef` 4 TU/18 TEST→5 主 TU+1 辅 TU/22 TEST、合计 10 主 TU/52 TEST→12 主 TU+4 辅 TU/60 TEST；报告 `docs/验证/1.1.9/cstddef.md`。
- **未改**：`docs/验证/1.1.9/README.md` 索引（T1/lead 维护）、`docs/API分析/` 文档、根文档、`tests/CMakeLists.txt`。

## 7. 验证命令与结果（真实执行）

所有命令在 `/home/wpx/桌面/tmp/cxx14-111-base` 执行；g++ 15.2.0、clang++ 22.1.2、cmake 4.2.3；gtest 1.8.1 静态库自建（`/home/wpx/桌面/tmp/cxx14-119-build-w118b-4/scratch/gtest_gcc|gtest_clang`）。共享工作区同机命令经 `flock /home/wpx/桌面/tmp/cxx14-build.lock`、`-j2`。

1. **2-TU 测试严格档编译/运行**（`-O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include -isystem third_party/googletest`）：
   - `g++ -std=c++98 ... tests/unit/cxx14/cstddef_odr_link_test.cpp tests/unit/cxx14/cstddef_odr_link_test_tu2.cpp` → compile=0，**4/4 PASS**（`[  PASSED  ] 4 tests.`）；`clang++ -std=c++98` → compile=0，**4/4 PASS**。
   - `g++ -std=c++14 ... tests/cxx14/cstddef/cstddef_cxx14_odr_link_test.cpp tests/cxx14/cstddef/cstddef_cxx14_odr_link_test_tu2.cpp` → compile=0，**4/4 PASS**；`clang++ -std=c++14` → compile=0，**4/4 PASS**。
2. **外部 2-TU 探针矩阵**（`probes_cstddef/`）：`g++/clang++ × c++98/c++14 × -O0/-O2` 8/8 compile=0 run=0 `bad=0`（x64 `align=16 size=48`）；`-m32` 4/4 `bad=0 align=16 size=32`；`g++ -flto -Wodr` 2/2 compile=0 run=0 0 告警；`nm -C` 仅 `T user_anchor(cxx14::detail::max_align_t*)`。
3. **负向**：
   - `python3 tools/run_negative_tests.py --repo . --module cstddef --cxx g++` → `cstddef` 3 项全部 PASS，`小结：3 项，FAIL 0 项`；`--cxx clang++` → 3/3 PASS。
   - `python3 tools/run_negative_tests.py --repo . --module cxx14 --cxx g++` → `小结：14 项，FAIL 0 项`；`--cxx clang++` → 14/14 PASS（未受影响）。
   - 单条诊断：`g++ -std=c++14 -Iinclude -c tests/negative/cstddef/neg_cstddef_offsetof_not_namespaced.cpp -o /dev/null` → rc=1，`error: expected unqualified-id before ‘__builtin_offsetof’`（`:24:12`）；`clang++` 同命令 → rc=1，`error: expected unqualified-id`（`:24:12`，宏展开 note 来自宿主 `__stddef_offsetof.h`）。
4. **契约对账**：
   - `python3 tools/check_contract_refs.py --repo . --module cstddef` → `ERROR: 未知模块 'cstddef'`（无独立 cstddef 契约文件；工具口径证据）。
   - `python3 tools/check_contract_refs.py --repo . --module cxx14` → `契约文件：1 个；A/B 接口契约行：16 条；B 边界行：0 条；契约标记：137 个（34 个文件）`；5 项 PASS，FAIL 0，rc=0（开工前基线 129 标记/32 文件）。
5. **纯净度**：
   - `python3 tools/test_purity.py --repo . --module cstddef --gate` → `ERROR: 未知模块 cstddef`（工具未注册该模块名；证据）。
   - `python3 tools/test_purity.py --repo . --module cxx14 --gate` → R1–R16 规则计数全 0，16 项 0 FAIL，rc=0。
   - `python3 tools/test_purity.py --repo . --gate`（全量）→ R1–R16 全 0，16 项 0 FAIL，rc=0。
6. **独立 CMake 构建与 ctest**（`/home/wpx/桌面/tmp/cxx14-119-build-w118b-4/build`）：
   - `cmake -S . -B .../build`（经 flock）→ rc=0（新 GLOB 目标注册：`cxx14_test_unit_cxx14_cstddef_odr_link_test` Test #120、`cxx14_test_cxx14_cstddef_cstddef_cxx14_odr_link_test` Test #378）。
   - 构建 12 个 cstddef 目标（unit：const/implicit/nothrow/odr_link/ref/special_members/test；cxx14 目录：constexpr_auto/a5_nothrow/align_attr_tls/odr_link/virtual_final）→ `build_rc=0`（0 告警，`-Werror` 严格档）。
   - `ctest --test-dir .../build -R cstddef --output-on-failure` → `100% tests passed, 0 tests failed out of 12`；标签 `cxx14_module_cstddef` 5/5、`cxx14_module_cxx14` 7/7。
   - 各二进制 TEST 数实测：unit `cstddef_const_test` 6、`cstddef_implicit_test` 5、`cstddef_nothrow_test` 5、`cstddef_odr_link_test` 4、`cstddef_ref_test` 9、`cstddef_special_members_test` 5、`cstddef_test` 4（合计 38）；cxx14 `cstddef_constexpr_auto_cxx14_test` 6、`cstddef_cxx14_a5_nothrow_test` 4、`cstddef_cxx14_align_attr_tls_test` 5、`cstddef_cxx14_odr_link_test` 4、`cstddef_cxx14_virtual_final_test` 3（合计 22）。
7. **其它门禁**（同一工作区快照）：
   - `python3 tools/check_test_includes.py --repo .` → PASS（1468 条 cxx14 include，允许 21 头，0 detail）。
   - `python3 tools/check_license_headers.py --repo .` → `license headers: total=1166 derived=68 self=1098 bad=0`。
   - `python3 tools/platform_guard.py --repo . --gate` → 10 项，FAIL 0。
   - `python3 tools/layer_guard.py --repo .` → PASS（头文件 162，违规 0，悬空 0）。
   - `git diff --check` → rc=0；`git status --short` 仅显示本任务新增的 5 个测试/负向文件 + 本报告（`include/cxx14/cstddef.hpp`、`include/cxx14/detail/platform/compiler/stddef.hpp` 无改动）。
8. **未执行声明**：MSVC/Win32、GCC 6.4、GCC 4.4–5.4、macOS/AppleClang 实机；`-m32` 仅外部探针（未做 32 位 gtest 链接）；TSan/UBSan/多机（`-m32` 下的 gtest 测试未跑）；全量库构建与其它模块 ctest；覆盖率门禁（`coverage_report.py`）未跑；`tests/unit/cstddef/`、`tests/negative/cstddef/` 之外的 1.1.9 测试目录未新增；仅验证 cstddef 与 cxx14 负向/契约/纯净度及本报告所列门禁；其它 worker 并发改动未纳入本报告验证快照。

## 8. 跨模块风险与遗留

- **`docs/test-contract/cxx14.md` 未同步**：cstddef 共享契约增量（§0 计数、#19 测试证据、§4 cstddef 负向说明、§7 B-13、§14）已在本报告 §6 与回报中给出精确文本，待 task-236/lead 落盘；在落盘前 cxx14 契约的 cstddef 计数仍为 1.1.8 口径（#19 未引用新测试、无 B-13），但 `check_contract_refs --module cxx14` 已通过（新 8 个标记指向既有 #19 A 行，无幽灵标记）。
- **`check_contract_refs`/`test_purity` 未注册 cstddef 模块**：两工具 `--module cstddef` 报「未知模块」；契约/纯净度改用 `--module cxx14` 与全量 `--gate` 复核通过。CMake 侧存在 `cxx14_module_cstddef` 标签（5 个 cxx14 目录测试）。若后续希望工具支持 cstddef/cstdint 独立契约，需 lead/tools owner 变更（非本模块写域）。
- **`tests/negative/cstddef/` vs `tests/negative/cxx14/` 归属**：cstddef 的 3 条负向放在 `tests/negative/cstddef/`（按 lead m02896 指示与 1.1.8 既有目录），`run_negative_tests --module cstddef` 3/3、`--module cxx14` 14/14 各自独立通过；若 task-236 统一把 cstddef 负向计入 cxx14 契约 §4 总数，需同步工具口径与目录归属，由 lead 决定。
- **`max_align_t` 修饰名 `cxx14::detail::max_align_t`**：`using` 转发不新建类型；`nm` 可见 detail 名；非公开契约承诺，已在 B-13 登记。若后续要求公开类型不在 detail 定义，需全局评审 `stdint`/`stddef` 的 compiler 轴模式，本轮未改。
- **GCC 6.4 的 `stddef.h` 不在树内**：`third_party/gcc-6.4/` 仅有 `<cstddef>` 转发文件（`bits/c++config.h`/`stddef.h` 由编译器提供），本模块 `max_align_t` 对齐以 GCC 6.4 文档/宿主口径 + 本机实测对照；未在 GCC 6.4 实机编译（同 1.1.8 B-11/B-13）。
- **其它模块候选（只读观察，不在本模块写域，交对应 owner/lead）**：未在 cstddef 写域之外审计或修改；`functional/bind.hpp` 占位符外部链接属 T0/task-215；cstdint（task-230）与 cstddef 共享 `docs/test-contract/cxx14.md` #18/#19/#20/#25 及负向目录口径，请 cstdint worker 落盘时与本节 §6 增量合并（避免重复/冲突）。**无本模块遗留 P0/P1。**

## 9. 结论

cstddef 模块在 1.1.9「声明 / 链接 / ODR」审查中：

- 公开 API 的声明修饰、可见性、链接属性与 ODR 面**未发现 P0 缺陷**：公开面仅 `using` 转发 + 1 个 POD 类型定义（`max_align_t`），无函数/变量/模板/静态数据成员/占位符/默认实参/hidden friend/`extern "C"`/`extern template`/显式实例化/匿名命名空间；头文件不产生强/弱符号（`nm` 仅用户符号）；2-TU 实体身份、尺寸、对齐、`offsetof` 跨 TU 一致（探针 8/8、`-m32` 4/4、`-flto -Wodr` 2/2）；C++14 与 C++98 两标准模式、GCC 6.4 口径与宿主 std 对照均无冲突；**库源码 0 改动**。
- **P1 = 0**：无源码修复项；C++98 不可用设施（`inline` 变量/`extern template`/显式实例化/别名模板）在本模块无消费点，按 B-13 登记边界，不伪造可选设施、不新增无消费点公开 API/宏/属性/TLS。
- 测试与文档同步（P2=3）：新增 C++14 2-TU ODR 测试 5 主 TU+1 辅 TU/22 TEST（原 4/18）、C++98 2-TU ODR 单元测试 7 主+3 辅/38 TEST（原 6 主+2 辅/34）、`NEG-STD: c++14` 负向 1 条（`tests/negative/cstddef/` 2→3）；cstddef 测试合计 10 主 TU + 2 辅 TU/52 TEST → 12 主 TU + 4 辅 TU/60 TEST（+2 主+2 辅+8 TEST）；契约标记 129/32 → 137/34（+8/+2，`--module cxx14` 实测）；`docs/test-contract/cxx14.md` 精确增量与 B-13 提案在本报告 §5/§6 交接（未直接改，task-236/lead 落盘）；本报告 9 节。
- 回归：`ctest -R cstddef` **12/12 PASS**（既有 10 + 新增 2）；负向 cstddef **3/3**、cxx14 **14/14** PASS（g++/clang++）；门禁 `test_purity` 16/16（cxx14 与全量）、`check_contract_refs --module cxx14` 5/5、`check_test_includes` PASS、`check_license_headers` bad=0、`platform_guard` 10 项 FAIL 0、`layer_guard` PASS、`git diff --check` rc=0；未 commit / 未切分支 / 未 push。
- 范围声明：本轮仅修改 cstddef 写域内文件（新增测试/负向/报告；库头 0 改动）；未改 `detail/platform/**` 其它、`tests/CMakeLists.txt`、其它模块、根文档、`docs/test-contract/cxx14.md`；跨模块与契约交接已在 §6/§8 登记并回报 lead。
