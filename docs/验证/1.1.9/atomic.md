# atomic 模块 1.1.9 审查报告（声明与链接）

> 轮次：1.1.9（声明/链接/ODR）；任务：**task-227**（owner: `w118b-6`）；工作区 `/home/wpx/桌面/tmp/cxx14-111-base`，分支 `ver119/integration`（当前 HEAD `966ce70c`，自 `main` `1df01f22` 分叉；1.1.9 基线提交 `966ce70c`）。
> 唯一参考基准：`third_party/gcc-6.4`（`libstdc++-v3/include/bits/` 与 `include/c++/6/`，下称 GCC 6.4）；宿主 std 仅作标准强制可观察语义补充；实现定义项锁 GCC 6.4。
> 结论：**P0 = 1（已修）、P1 = 0、P2 = 4（契约 / 2-TU 用例 / 负向 / 报告）**；库实现 +9/−4（`atomic.hpp` 2764→2769 行）；契约 §1 主表 55→56 行（A 32→33；B 11/C 8/D 4 不变）+ §1.11 边界 2 行（B12–B13）；负向 23→24 条；cxx14 20→25 TEST（新增 2-TU 链接 5 TEST）；本机 g++ 15.2.0 / clang++ 22.1.2 严格档、回退配置、独立 CMake/Ninja `ctest` 20/20 全过。

## 0. 结论摘要

- **范围**：`include/cxx14/atomic/atomic.hpp`（唯一公开头，2769 行）；`include/cxx14/detail/atomic/atomic_futex.hpp`（362 行）与 `atomic_futex_platform.hpp`（68 行）为内部支撑头；`include/cxx14/atomic/detail/` 下 2 个转发头（9 行）与 `include/cxx14/atomic/CMakeLists.txt` 未改。公开面声明/链接/ODR（[basic.def.odr]、[namespace.udir]、[dcl.fct.def.default]、[over.load] 等）。既有 1.1.5/1.1.6/1.1.7/1.1.8 结论不回退。
- **P0-1（已修）**：`atomic.hpp` 旧 `:1044` 的 `using namespace detail::atomic_builtin_shim;` 位于 `namespace detail` 关闭之后、`namespace cxx14` 顶层，且仅受 `#if !CXX14_HAS_ATOMIC_BUILTINS` 门控 → 在回退配置（`-DCXX14_HAS_ATOMIC_BUILTINS=0`；模拟 MSVC 默认后端/无 `__atomic_*` 内建的老编译器）下把 **17 个**内部 shim 名泄漏为 `cxx14::NAME` 可查名。修复：using-directive 移入 `namespace detail` 内（现 `atomic.hpp:1047`），`} // namespace detail` 移到 `#endif` 之后（`:1050`）。旧头副本探针 17/17 可限定解析（rc=0）；新头同探针 `cxx14::CXX14_ATOMIC_LOAD_N_SHIM` 两编译器均报未声明（rc=1）；负向 #21 锁定。
- **P1 = 0**：无新增 P1；B 边界登记见 §5（B12 shim 可见性、B13 全局 `__cxx14_futex_ll` 遗留，均属 1.1.9 声明/链接/可见性审查范围）。
- **P2 = 4**：2-TU 声明/链接/ODR 用例（5 TEST，53 字段地址表 + 流水线 + 共享对象 + 跨 TU 写 + futex）；负向 1 条（#21）；契约 §0/§1.10/§1.11/§3/§7/§16 同步；本报告。
- **审计要点**：`atomic.hpp` 无匿名命名空间、`extern "C"`、`extern`、`friend`、`extern template`、显式实例化、命名空间级 `static` 实体、`thread_local`；`spinlock_pool<Tag>::locks_` 为**类模板**静态成员（`atomic.hpp:277/281`，弱 COMDAT 跨 TU 合并，非 ODR 违规）；`using namespace` 仅 shim 一处（已收进 `detail`）；命名空间作用域 `using` 声明不产生实体；2-TU 目标对象 `cxx14::` 强符号 **0**（主 TU 51 弱 / 第二 TU 50 弱）。
- **验证**：严格档直编 cxx14 6 目标 / 25 TEST PASS、C++98 unit 14 TU / 75 TEST PASS（g++/clang++）；三后端 + 回退配置矩阵（除既存 `constexpr` 失败外全 PASS）；负向 24/24 默认与回退（两编译器）；契约 5/5、纯度 16/16、许可 bad=0、测试 include、平台、层、布局（仅 1 项既存非本模块）、`git diff --check`；CMake/Ninja `ctest -R "cxx14_test_(cxx14_atomic|unit_atomic)"` **20/20 PASS**。

## 1. 范围、口径与基线

- **轮次口径**：`接口属性审查范围.md` §6（1.1.9 专章：A 声明修饰与可见性；B 链接/ODR/跨 TU 地址一致/头文件非 inline 强符号/可见性边界；C 边界登记；P 级定义）；`docs/1.1.9计划书.md`；`docs/铁面测试规范.md`；`tests/cxx14/README.md`。
- **基线**：`ver119/integration` HEAD `966ce70c`（1.1.9 基线；1.1.8 基线 `1df01f22`，tag `7efd3b55`）。改动前原子模块：`atomic.hpp` 2764 行；cxx14 5 TU / 20 TEST PASS；unit 14 TU / 75 TEST PASS；负向 23/23 PASS；契约 §1 主表 55 行（A 32/B 11/C 8/D 4）。
- **写域**：`include/cxx14/atomic/atomic.hpp`、`tests/{cxx14,negative}/atomic/**`、`docs/test-contract/atomic.md`、`docs/验证/1.1.9/atomic.md`；`include/cxx14/detail/atomic/**` 审阅未改；未改 `include/cxx14/detail/platform/**`（`attributes.hpp` 等）、未改其它模块、未改 CMake、未 commit/切分支/push；未碰 `functional/bind.hpp`、`src/libs.cpp`、`function_objects.hpp`、`detail/container/functional.hpp`。
- **基准口径**：GCC 6.4 为唯一统一参考（`bits/atomic_base.h`、`bits/atomic_futex.h`、`ext/atomicity.h`）；宿主 std（libstdc++ 15）仅作标准强制可观察语义（size/align/lock-free 常量/接口可得性）对拍，实现定义项锁 GCC 6.4（单序 seq_cst 政策、后端选择、`__cxx14_futex_ll` 等）。
- **重建说明**：2026-12-23 08:39 工作区被外部清空，仓库由 lead 从 GitHub 1.1.8 重建并回到 1.1.9 基线；本模块 1.1.9 全部改动与验证在重建后的工作区从零完成（1.1.8 阶段历史证据不用于本报告）。

## 2. 审计：声明 / 链接 / ODR

### 2.1 方法与原始证据（全部本机真实执行）

1. **公开头扫描**（`wc -l include/cxx14/atomic/atomic.hpp` = 2769；`grep -c` 统计）：
   - `extern "C"` 0、`extern` 0、`friend` 0、`using namespace` 1（仅 shim using-directive，见 §3）、`thread_local` 0、`__thread` 0、`[[noreturn` 0、`[[deprecated` 0、`[[carries_dependency` 0、`CXX14_NORETURN` 0、`operator new` 0。
   - `static` 67 处：逐一核对为类内 `static` 成员函数/成员声明、局部 `static`、类模板静态成员 `spinlock_pool<Tag>::locks_`（`:277` 声明、`:281` 类外定义）；**无命名空间级 `static` 函数/变量**、无匿名命名空间。
   - 宏：本头仅定义 3 个宏——`CXX14_ATOMIC_HPP 1`（`:31` 包含守卫，既有）、内部辅助 `CXX14_DETAIL_FETCH_SHIM`（`:832` 定义、`:845–:849` 使用、`:851` `#undef`）、`__GCC_ATOMIC_TEST_AND_SET_TRUEVAL 1`（`:1162`，仅 `#ifndef` 时定义，来自 GCC 6.4 原文，既有）；1.1.9 未新增任何宏、无无消费点宏。
   - 命名空间结构：`cxx14`（`atomic.hpp:90` 起）；内部 `detail` 块：`:116–:171`、`:248–:1050`、`:1057–:1147`、`:1165–:1223`、`:2610–:2659`、`:2664–:2702`、`:2738–:2745`；`detail::atomic_builtin_shim` 仅在 `!CXX14_HAS_ATOMIC_BUILTINS` 声明（`#if` `:779`、命名空间 `:780`–`:1034`、`#endif` `:1035`）；`detail::atomic_futex_platform` 在独立头。
   - 默认实参：仅 futex 相关模板（既有接口/B 口径）；公开 `atomic`/`atomic_flag` 成员无默认实参。
   - `= default` 16 处全部位于注释（`= delete`/`= default` 改写为 C++98 私有未定义/显式初始化的说明），无代码级 `= default`；特殊成员语义由 1.1.5 的显式/私有声明承载，1.1.9 未改；`CXX14_DETAIL_NOEXCEPT`/`CXX14_DETAIL_CONSTEXPR`/`CXX14_ALIGNAS`/`CXX14_ALIGNOF` 使用为既有 1.1.5–1.1.8 结论。
2. **GCC 6.4 逐项对照**：
   - `bits/atomic_base.h:243-246` `_S_alignment`（对齐公式，1.1.8 已审）；`bits/atomic_base.h:152` `atomic_flag` 无 `alignas`；`bits/atomic_futex.h` 的 `_GLIBCXX_ATOMIC_FUTEX` 状态字与 `__atomic_futex_unsigned` 内部类（不暴露命名空间级全局 typedef；本库 `__cxx14_futex_ll` 为自身遗留，见 B13）。
   - `bits/atomic_base.h` 的 `__atomic_*` 内建名在 `namespace std` 内解析；GCC 6.4 无「把内建 shim 用 using-directive 注入公开命名空间」的写法 → 本库旧位置在回退配置下泄漏 `cxx14::` 名，属本库特有可见性缺陷（P0-1）。
   - `atomic` 家族在 GCC 6.4 均为头内模板/弱定义，无头内强符号；本库同形。
3. **命名空间/`using` 声明清单**（`atomic.hpp`）：`using detail::int_least8_t` 等 18 个 `<cstdint>` 整型别名（`cxx14` 顶层，:96–:113）、`using ::cxx14::detail::minimal::remove_cv`（`detail` 内，:124）、12 处 `using __base_type::operator __integral_type;`（`atomic` 成员，:1991 等）、尾部 7 个 using 位于 `cxx14::atomic_contract` 内部契约命名空间（5 个 `detail::atomic_ref_*` + `detail::atomic_futex::CXX14_ATOMIC_FUTEX_UNSIGNED`/`..._BASE`，:2758–:2764）。均为名字引入，不产生对象/函数实体；`cxx14` 顶层未把 `detail` 内模板提升为公开名（`atomic_contract`/`atomic_futex`/`atomic_builtin_shim` 仍为内部命名空间，公开面只暴露 `atomic`/`atomic_flag`、标准自由函数与 cstdint 别名）。
4. **2-TU 声明/链接/ODR 证据**（`tests/cxx14/atomic/atomic_cxx14_linkage_shared.hpp` 230 行、`atomic_cxx14_linkage_test.cpp` 361 行、`atomic_cxx14_linkage_test_tu2.cpp` 116 行；`<stem>_test.cpp` + `<stem>_test_*.cpp` 自动链接，未改 CMake）：
   - 共享 `AddressTable` **53 个字段**：49 个函数/成员指针（`atomic<int>`/`<long long>`/`<void*>` 的 `load/store/exchange/compare_exchange_strong/compare_exchange_weak/fetch_add/fetch_sub/fetch_and/fetch_or/fetch_xor`，`atomic::wait/notify_*` 或 futex 入口，`atomic_flag` 操作，`atomic_is_lock_free`，`atomic_contract` 内联函数、`spinlock_pool` 成员）与 4 个共享对象指针（`shared_const`/`shared_target`/`shared_counter`/`shared_raw`）；主 TU 逐项 `EXPECT_EQ(tu2_addr, host_addr)`，同特化跨 TU 同一实体。
   - `run_pipeline` 期望 `15617601`：去掉会随后端变化的 `atomic_is_lock_free` 加数后（原 `15618317` 在 LOCK 后端差 716），流水线在默认/SYNC/LOCK/回退后端结果一致；主 TU 与 `tu2_pipeline` 互调结果一致。
   - 共享对象跨 TU 地址：`tu2_addresses` 取 `shared_*` 地址逐项 `EXPECT_EQ`；`tu2_bump_shared`/`tu2_advance_shared_pointer` 第二 TU 写、主 TU 读可观察（跨 TU 单一定义，无重复强符号）。
   - futex 跨 TU：`tu2_futex_load`/`tu2_futex_store` 与主 TU 操作同一 `CXX14_ATOMIC_FUTEX_UNSIGNED<2147483648u>` 状态字（内部支撑头 `detail/atomic/atomic_futex.hpp` 的模板实例跨 TU 合并）。
   - 5 个 TEST 均带 `// CONTRACT: atomic:A33` 标记；g++/clang++ 严格档（`-O2`）均通过；`nm` 探针用 g++ `-O2` 对象。
5. **符号/ODR 探针**（`/home/wpx/桌面/tmp/cxx14-119-build-w118b6/evidence/nm/`；严格档 g++ `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -Ithird_party/googletest/include -c` 编译两 TU 对象；`nm -C --defined-only`）：
   - `atomic_cxx14_linkage_test.o`：`cxx14::` 弱符号（W/V/u）**51**、强符号（T/B/D/R）**0**；`atomic_cxx14_linkage_test_tu2.o`：弱 **50**、强 **0**。强符号仅测试函数/TestBody、gtest `test_info_`、`atomic_linkage_test::{shared_raw,shared_const,shared_target,shared_counter,shared_pointer}`、`main_addresses`/`tu2_*`。
   - 两 TU 公共强符号仅 `.LC0`（只读常量），无重复强实体；`error`/`iterator` 的同类结论不回归。
6. **负向**（`tests/negative/atomic/`，`run_negative_tests.py`，仅 `-c` 编译期）：#21 `neg_atomic_shim_names_not_leaked.cpp`（21 行，`// NEG-STD: c++14`，`using cxx14::CXX14_ATOMIC_LOAD_N_SHIM; // NEG-LINE`；`NEG-EXPECT: no member named|is not a member|has not been declared|not declared|does not name a type|undeclared`）。默认与 `-DCXX14_HAS_ATOMIC_BUILTINS=0` 回退两配置、g++/clang++ 两编译器均 PASS（按期望失败、错误原因正确）。

### 2.2 逐项结论（A–D 对照 §6）

| 审查项 | 结果 | 证据/说明 |
|---|---|---|
| A1 公开头命名空间归属/无 `using namespace` 污染公开面 | **修复后 PASS** | 旧 `:1044` using-directive 在 `cxx14` 顶层 → P0-1；现收进 `detail`（`:1047`）；17 个 shim 名限定解析探针：旧 17/17 rc=0，新 `cxx14::CXX14_ATOMIC_LOAD_N_SHIM` rc=1（两编译器） |
| A2 公开面 `using` 声明/别名不引入实体 | PASS | `using` 清单见 §2.1-3；仅 `atomic` 成员 `using __base_type::operator __integral_type`（既有）、`detail` 内整型别名与尾部内部 using；`nm` 无对应强符号 |
| A3 `extern "C"` / `extern` 声明 | PASS | 公开头 0 命中；C 库符号（`malloc`/`free`/`futex` 系统调用）走平台层既有声明，非公开面 |
| A4 `extern template` / 显式实例化 | PASS | 0 命中；模板实例全部隐式弱符号（2-TU 对象 51/50 弱、0 强） |
| A5 匿名命名空间/命名空间级 `static` | PASS | 0 命中；`static` 67 处均为类内/局部/类模板静态成员；`spinlock_pool<Tag>::locks_` 弱 COMDAT |
| A6 `friend` 注入/隐藏友元依赖 | PASS | 公开头 `friend` 0 命中；2-TU 用例仅经公开接口/成员与标准自由函数，无隐藏友元依赖 |
| A7 默认实参位置/同形 | PASS（既有口径） | 仅 futex 模板默认参数；与 GCC 6.4/1.1.8 契约一致，未新增 |
| A8 公开头非 inline 强符号 | PASS | `nm` 两 TU 对象 `cxx14::` 强符号 0；2-TU LINK 通过 |
| A9 跨 TU 地址唯一/ODR（A33） | PASS | 53 字段地址表 + 共享对象地址 + 流水线 + 跨 TU 写 + futex；5 TEST 两编译器四配置 PASS |
| A10 宏定义/消费点 | PASS | 本头仅定义 `CXX14_ATOMIC_HPP`/内部 `CXX14_DETAIL_FETCH_SHIM`（配对 undef）/`__GCC_ATOMIC_TEST_AND_SET_TRUEVAL`；无新增无消费点宏 |
| B 链接/ODR/可见性边界 | 登记 B12–B13 | 见 §5；B12 负向锁定，B13 跨模块登记 |
| C 边界（C++14 标准未强制/工具不可观测） | 沿用既有 C 类 | shim 私有名不可观测、弱符号合并策略、libstdc++/MSVC ABI 差异等；不新增伪造设施 |

## 3. P0 判定与修复

### P0-1 回退配置下内部 shim 名经 `cxx14::` 泄漏（可见性/公开面污染）

- **旧代码**（`atomic.hpp` 旧 `:1037-1044`）：`#if !CXX14_HAS_ATOMIC_BUILTINS` 内先 `} // namespace detail` 闭合 `detail`，再 `using namespace detail::atomic_builtin_shim;`（位于 `namespace cxx14` 顶层），随后 `#endif`。正常配置（x64 g++/clang++ 有 `__atomic_*` 内建，`CXX14_HAS_ATOMIC_BUILTINS=1`）该块不参与编译，故日常构建/测试不暴露；回退配置下 `cxx14::` 限定查找沿 using-directive 找到 `atomic_builtin_shim` 的 17 个名。
- **实证**（旧头副本 `$W/prefix/cxx14/atomic/atomic.hpp`，`-DCXX14_HAS_ATOMIC_BUILTINS=0 -I$W/prefix -Iinclude`）：
  - `using cxx14::NAME;` 探针 17/17 编译通过：`CXX14_ATOMIC_LOAD_N_SHIM`、`CXX14_ATOMIC_STORE_N_SHIM`、`CXX14_ATOMIC_COMPARE_EXCHANGE_N_SHIM`、`CXX14_ATOMIC_RAW_EXCHANGE_N`、`CXX14_ATOMIC_RAW_FETCH_ADD`、`RAW_FETCH_SUB`、`RAW_ADD_FETCH`、`RAW_SUB_FETCH`、`RAW_AND_FETCH`、`RAW_OR_FETCH`、`RAW_XOR_FETCH`、`RAW_FETCH_AND`、`RAW_FETCH_OR`、`RAW_FETCH_XOR`、`RAW_IS_LOCK_FREE`、`RAW_TEST_AND_SET`、`RAW_CLEAR`（`RAW_SYNC_*` 3 个在默认后端分支不声明、`fetch_add` 等 5 个仅经宏生成而非该名暴露 → 实测未泄漏）。
  - 泄漏影响：这些名字属于 `detail` 内部实现细节，不承诺公开面；用户代码经 `cxx14::NAME` 可查/可调用，形成非预期公开符号，且随平台内建后端差异而变化（`!CXX14_HAS_ATOMIC_BUILTINS` 配置/MSVC 默认/老编译器）。
- **修复**（`include/cxx14/atomic/atomic.hpp`，+9/−4）：
  1. `using namespace atomic_builtin_shim;` 移入 `namespace detail` 内（现 `:1047`，位于 `#if !CXX14_HAS_ATOMIC_BUILTINS` 块内），`} // namespace detail` 移到 `#endif` 之后（现 `:1050`）；注释说明 1.1.9 P0 修复与负向用例。
  2. 核实消费点：`atomic.hpp` 共 82 处 `CXX14_ATOMIC_RAW_*(` 调用；其中 76 处在 `detail` 块内（`atomic_contract` 等：`:427–:494`、`:1116–:1144`、`:1193–:1220` 等），经 `detail` 内 using-directive 解析 shim 函数。`detail` 外仅 6 处，全在 `class spinlock`（`:189–:219`）的条件编译分支：`#if CXX14_HAS_ATOMIC_BUILTINS` 用平台宏 `RAW_TEST_AND_SET`/`RAW_CLEAR`；`#else` 用平台宏 `RAW_SYNC_LOCK_TEST_AND_SET`/`RAW_SYNC_LOCK_RELEASE`（均为 `detail/platform/compiler/atomic_raw.hpp` 宏，非 shim 未限定名）；`RAW_LOAD_N/STORE_N/COMPARE_EXCHANGE_N` 在回退配置由该平台头宏显式限定 `::cxx14::detail::atomic_builtin_shim::*`。故收进 `detail` 后所有未限定 shim 消费均在 `detail` 内可见。
- **修后验证**：新头同探针 `using cxx14::CXX14_ATOMIC_LOAD_N_SHIM;` 在默认与回退两配置、g++/clang++ 两编译器均失败（`'CXX14_ATOMIC_LOAD_N_SHIM' has not been declared in 'cxx14'` / `no member named ... in namespace 'cxx14'`）；负向 #21 锁定；默认/回退全量负向 24/24 PASS；正常配置/三后端 cxx14 25 TEST 全 PASS（含 linkage 5/5），无回归。
- **判定理由**：属公开命名空间可见性缺陷（A 类），修复最小、无 ABI/语义变化（shim 仅在无内建回退配置参与编译，且只在 `detail` 内使用）；不改任何既有公开 API/宏/后端选择。

## 4. 测试变更

- **新增 2-TU 链接/ODR 用例**（`tests/cxx14/atomic/`，`<stem>_test.cpp` 自动链接）：
  - `atomic_cxx14_linkage_shared.hpp`（230 行）：`atomic_linkage_test::AddressTable`（53 字段）、共享对象 `shared_const`/`shared_target`/`shared_counter`/`shared_raw`、`run_pipeline`（期望 `15617601`）、`tu2_addresses`/`tu2_pipeline`/`tu2_bump_shared`/`tu2_advance_shared_pointer`/`tu2_futex_load`/`tu2_futex_store` 声明、`AtomicLinkage` 常量。
  - `atomic_cxx14_linkage_test.cpp`（361 行，5 TEST，均 `// CONTRACT: atomic:A33`）：`AddressTableMatchesAcrossTranslationUnits`、`PipelineMatchesAcrossTranslationUnits`、`SharedObjectAddressesAreIdenticalAcrossTranslationUnits`、`CrossTranslationUnitWritesAreObservable`、`FutexOperationsAcrossTranslationUnits`。
  - `atomic_cxx14_linkage_test_tu2.cpp`（116 行）：第二 TU 定义 `tu2_*` 实现与 `tu2_addresses` 取共享对象地址。
- **新增负向**（`tests/negative/atomic/neg_atomic_shim_names_not_leaked.cpp`，21 行）：`NEG-STD: c++14`；`NEG-EXPECT` 覆盖 g++/clang++ 报错文案；`NEG-LINE` 指向 `using cxx14::CXX14_ATOMIC_LOAD_N_SHIM;`；`NEG-DESC` 说明回退配置下内部 shim 名不得经 `cxx14::` 查到。负向总数 23→24。
- **既有测试**：cxx14 5 TU/20 TEST 与 unit 14 TU/75 TEST 未改断言；`linkage` 用例在 `-O2` 严格档与 `-DCXX14_HAS_ATOMIC_BUILTINS=0` 回退配置均通过。
- **计数**：cxx14 20→25 TEST（6 目标）；unit 14 TU/75 TEST（不变）；负向 23→24。

## 5. P1 / B 类边界与 C 类（登记，不改）

- **B12（1.1.9 新增，§1.11）— shim 私有名可见性边界**：`detail::atomic_builtin_shim` 的 17 个名只属内部实现，`cxx14::detail::atomic_builtin_shim::*` 仍可通过 detail 限定名访问（内部命名空间非标准公开面，不承诺稳定）；公开面不得经 `cxx14::NAME` 查到（P0-1 已修，负向 #21 锁定）。C 类：工具/标准不可观测的弱符号合并与后端内部名不在公开契约。
- **B13（1.1.9 新增，§1.11）— 全局 `__cxx14_futex_ll` typedef 遗留**：`include/cxx14/detail/atomic/atomic_futex.hpp:63` 在**全局命名空间**声明 `typedef ::cxx14::detail::atomic_futex_platform::futex_ll __cxx14_futex_ll;`（`include/` 下唯一全局声明）；注释称供既有测试引用，实测 `tests/` 与 `docs/` 0 命中；实际被 `include/cxx14/concurrency/future.hpp:728,749` 使用（`__cxx14_futex_ll` 作为局部变量类型）。属跨模块（concurrency 写域）历史遗留，1.1.9 在本模块登记、不改动；若后续迁移到 `cxx14::detail` 内部名，需同步 `future.hpp` 并保留旧名兼容（或按 lead 裁决处理）。已报 lead。
- **C 类沿用**：单序 seq_cst 政策下无 `memory_order`/依赖顺序（C1/C5，1.1.8 已登记）；`CXX14_ALIGNED_TYPE` 保留 GNU 扩展（C++14 无 typedef 对齐标准拼写，B11/1.1.8）；`atomic_flag` 1 字节对齐按 GCC 6.4 基线、不随宿主 MSVC 4 字节；`__atomic_*` 内建名解析依赖 GCC/Clang 平台（回退 shim 仅作非内建配置支撑，不保证与原生后端性能/实现等价）；MSVC x86 8 字节 load 修复保持 1.1.6 结论。
- **P1 = 0**：本模块内无需要跨模块协调才能修的 P1；B13 为遗留登记项。

## 6. P2 与契约/报告同步

- **契约 `docs/test-contract/atomic.md`**（347→370 行；+59/−12 diff 含 §16）：
  - §0 现状：公开头 2769 行；cxx14 7 TU/25 TEST；负向 24；完成状态标 1.1.9。
  - §1 主表：A 32→33（新增 A33 声明/链接/ODR 行）；B 11/C 8/D 4 不变；主表 55→56 行；新增 §1.10 A33（2-TU/ODR/地址表/流水线/弱符号/无注入）；新增 §1.11「1.1.9 声明与链接边界（B12–B13）」2 行（B12 shim 可见性 P0-1 锁定；B13 全局 `__cxx14_futex_ll` 遗留）；逻辑行数 58（56+2）。
  - §3 负向清单新增 #21（24 条）；§7 清单更新（`ctest` 当前 20：unit 14 + std14 6；1.1.9 项已勾选）；文末追加 §16「1.1.9 声明与链接（跨 TU / ODR / 可见性）审查」。
- **报告**：本文件 `docs/验证/1.1.9/atomic.md`（9 节）；1.1.6/1.1.7/1.1.8 报告保留、不回改。
- **测试文件**：新增 3 个 cxx14 文件 + 1 个负向文件，均含 SPDX 头，`check_license_headers` bad=0；`CONTRACT: atomic:A33` 标记 5 处，`check_contract_refs` 5/5 PASS。

## 7. 验证命令与结果（真实执行）

环境：Linux x64；g++ 15.2.0、clang++ 22.1.2；Python 3.11；`$W=/home/wpx/桌面/tmp/cxx14-119-build-w118b6`；构建操作加 `flock /home/wpx/桌面/tmp/cxx14-build.lock`、`-j2`；严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -Ithird_party/googletest/include`（C++98 unit 用 `-std=c++98`，既有 harness 口径）；gtest 1.8.1 头/静态库自建。以下均为本机真实执行结果（关键输出）：

| # | 命令 | 结果 |
|---|---|---|
| 1 | 严格档直编运行 cxx14 6 目标（attrs_align_tls 6 / constexpr 2 / linkage 5 / noexcept 4 / traits 5 / virtual_final 3 TEST）× g++/clang++ | **6 目标 / 25 TEST × 2 = 全 PASS**（`[  PASSED  ]` 计数 6+2+5+4+5+3=25；日志 `$W/evidence/final_summary.txt`） |
| 2 | 严格档/既有 harness 运行 unit 14 TU（C++98）× g++/clang++ | **14 TU / 75 TEST × 2 全 PASS**（8+6+6+6+6+4+2+6+7+3+7+5+5+4=75） |
| 3 | 三后端 + 回退/强制锁矩阵（`-DCXX14_FORCE_SYNC_BACKEND`、`-DCXX14_FORCE_LOCK_BACKEND`、`-DCXX14_HAS_ATOMIC_BUILTINS=0` 等）× 两编译器 | cxx14：默认全 PASS；SYNC `atomic_cxx14_constexpr_test` **rc=139（既存段错误）**、其余 5 目标全 PASS（含 linkage 5/5）；LOCK/force_lock `constexpr` **1 PASS/1 FAIL（rc=1，既存）**、其余全 PASS（含 linkage 5/5）；unit 四配置 14 TU/75 TEST 全 PASS。`constexpr` 失败在 1.1.8 旧头副本复跑同现象，非 1.1.9 回归（见 §8） |
| 4 | `python3 tools/run_negative_tests.py --repo . --module atomic --cxx g++ --jobs 2` | **24 项，FAIL 0**（默认配置） |
| 5 | 同上 `--cxx clang++` | **24 项，FAIL 0** |
| 6 | 同上两编译器 `--cxxflags=-DCXX14_HAS_ATOMIC_BUILTINS=0` | **24/24 PASS**（各）；定向 #21 两配置两编译器均 PASS（`atomic/neg_atomic_shim_names_not_leaked.cpp PASS`） |
| 7 | `python3 tools/check_contract_refs.py --repo . --module atomic` | **5/5 PASS**；A/B 接口契约行 27 条、B 边界行 18 条、契约标记 73 个（15 文件） |
| 8 | `python3 tools/test_purity.py --repo . --module atomic --gate` | **16/16 PASS**（R1–R16 FAIL 0；R14 0） |
| 9 | `python3 tools/check_license_headers.py --repo .` | `license headers: total=1193 derived=68 self=1125 bad=0` |
| 10 | `python3 tools/check_test_includes.py --repo .` | PASS（1492 条 cxx14 include / 21 头 / 0 细粒度、0 detail） |
| 11 | `python3 tools/platform_guard.py --repo . --gate` | 10/10 PASS，FAIL 0（R9 警告级 2 处：3 文件 `!defined(_WIN32) \|\| defined(__CYGWIN__)`，非本模块） |
| 12 | `python3 tools/layer_guard.py --repo . --gate` | PASS（162 头 / 652 边 / 违规 0 / 悬空 0 / 反向 0） |
| 13 | `python3 tools/check_layout.py --repo .` | 1 项既存违规 `src/libs.cpp <- <cxx14/functional/bind.hpp>`（lead 写域，非本模块）；本模块文件 0 违规 |
| 14 | `git diff --check` | rc=0 |
| 15 | `cmake -S . -B $W/cmake-atomic -G Ninja -DBUILD_TESTING=ON` + `cmake --build . --target <20 atomic 目标> -j2` | configure rc=0（std14 注册 133 TU、unit 282、integration 17、regression 41、总 374 tests）；build rc=0（`[47/47]` 链接完成） |
| 16 | `ctest -R "cxx14_test_(cxx14_atomic\|unit_atomic)" --output-on-failure -j2` | **100% tests passed, 0 failed out of 20**（unit 14 + cxx14 6；`cxx14_module_atomic` 20；0.08s） |
| 17 | `nm -C --defined-only` 两 TU 对象（严格档 g++ `-c`） | 主 TU `cxx14::` 弱 51 / 强 0；第二 TU 弱 50 / 强 0；两 TU 公共强符号仅 `.LC0` |

关键原始输出摘录：

```
# 负向
小结：24 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）
# 契约
契约文件：1 个；A/B 接口契约行：27 条；B 边界行：18 条；契约标记：73 个（15 个文件）
小结：5 项，FAIL 0 项
# ctest
100% tests passed, 0 tests failed out of 20
Label Time Summary:
cxx14_module_atomic    =   0.13 sec*proc (20 tests)
# nm
main: 51 weak, 0 strong     tu2: 50 weak, 0 strong
```

## 8. 跨模块风险与遗留

- **B13 全局 `__cxx14_futex_ll`**：`atomic_futex.hpp:63`（本模块内可改）→ `concurrency/future.hpp:728,749`（非本模块写域）。当前不阻塞：类型仅作 futex 状态字句柄；但它是 `include/` 下唯一命名空间级 typedef，污染全局命名空间（用户若定义同名 typedef 有冲突概率极低但非零）。建议 lead 在 concurrency 轮次（task-219）一并迁移到 `cxx14::detail` 内部名，或明确保留为兼容别名；本轮按 B 登记并报 lead，未越界修改。已用 grep 确认 `tests/`、`docs/` 无引用（仅 `future.hpp:728,729,749` 3 处使用）。
- **`constexpr` 既存失败**：SYNC 后端 `atomic_cxx14_constexpr_test` rc=139（段错误）；LOCK/force_lock 后端该文件 1 PASS/1 FAIL（`is_lock_free()` 与 std 常量对拍不符，`atomic_flag`/`atomic<T>` 锁定实现语义）。1.1.8 旧头副本复跑同现象；1.1.8 报告已记录为既存边界（§0 未列 P0）；1.1.9 不改后端语义。若 lead 要求在 1.1.9 修，需单列任务（涉及 `CXX14_ATOMIC_IS_ALWAYS_LOCK_FREE`/lockfree 常量与后端语义）；本报告按“不回归”口径记录。
- **`functional/bind.hpp` 既存 layout 违规** 与 **platform R9 警告**：均非本模块文件/改动；`bind.hpp` 为 lead 写域（本轮明令不碰）。
- **`attributes.hpp`**：只读引用，未改；1.1.8 结论（C++14 档 `[[noreturn]]`/`alignas`/`alignof` 映射）保持。
- **2-TU 用例的 CMake 自动链接**：`<stem>_test.cpp` + `<stem>_test_*.cpp` 由既有 glob 自动纳入；未改 CMakeLists；`ctest` 仅构建/运行本模块 20 目标，未跑全量 `build-1.1.9`。

## 9. 未执行声明与结论

- **未执行（留 lead 集成轮）**：全量 `ctest` / `build-1.1.9`（374 tests 全量仅 configure，未全量 build/run）；MSVC/三机（centos6/win11/macos）严格矩阵；GCC 6.4 实机（仅 `third_party/gcc-6.4/` 源码对照）；TSan/UBSan/ASan/覆盖率/mutation；`-m32` 2-TU 复跑（1.1.6/1.1.8 有 `-m32` 探针结论，本次未重跑）；`docs/验证/1.1.9/README.md` 状态更新（lead 维护，未改）；打 tag 前全量验证。
- **结论**：1.1.9 声明/链接/ODR 审查在 atomic 模块发现并修复 **P0-1**（回退配置 shim 名泄漏，17 个名；+9/−4 行，2769 行）；**P1 = 0**；B 类新增 B12/B13 登记不改；P2 完成 2-TU 5 TEST + 负向 #21 + 契约 + 报告；本机两编译器严格档、三后端/回退矩阵（除既存 `constexpr` 失败）、负向 24/24 两配置、CMake/Ninja `ctest` 20/20、门禁全部通过；1.1.6/1.1.7/1.1.8 既有结论未回退。B13 交 lead 裁决是否在 concurrency 轮次迁移。
