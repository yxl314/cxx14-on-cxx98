# bitset 模块 1.1.7 审查报告（virtual/override/final）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.7（`virtual` / `override` / `final` 及异常类层次、访问控制、`CXX14_DETAIL_OVERRIDE/FINAL/IS_FINAL`） |
| 模块 | bitset（公开头 `include/cxx14/bitset/bitset.hpp` 1494 行；**库文件 0 改动**） |
| 任务 | `task-174`（owner worker-4；1.1.7 审查线程池） |
| 分支 / 基线提交 | `ver117/integration` @ `e282d19b`（只读基线；未 commit / 未切分支 / 未建 worktree） |
| 审查日期 | 2026-12-22 |
| 结论 | **P0 = 0（结构性：bitset 公开面 0 个多态类/虚函数/虚析构/纯虚/override/final 站点，无库内部派生用户类型；库文件 0 改动）**；P1 = 0；P2 = 2（新增 C++14 正/负向证据测试；契约计数/负向/§11 同步——本模块契约在写域内，已直接同步）；B 类 4 项、C 类 1 项登记 |
| 测试 | 新增 `tests/cxx14/bitset/bitset_cxx14_virtual_final_test.cpp`（394 行 / 4 TEST / 41 条可执行 `static_assert`（42 处含 1 处注释）/ 75 条 `EXPECT_*` / 4 条 `// CONTRACT:`）；新增负向 `tests/negative/bitset/neg_bitset_not_polymorphic.cpp`（21 行）、`neg_bitset_reference_not_polymorphic.cpp`（22 行，均 `NEG-STD: c++14`）；既有 cxx14 5 TU / 19 TEST、unit 11 TU / 95 TEST、负向 3 条未改动并重跑通过 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）：新 TU 4/4 PASS（严格档 0 告警）；既有 5 cxx14 TU 严格档 rc=0；独立 CMake `ctest -R bitset` **17/17 PASS**；负向 bitset 5/5 PASS（两编译器）；聚合头 C++98/C++11/C++14 语法探针 6/6；`-Wsuggest-override`/`-Winconsistent-missing-override` 0 告警；属性探针两编译器严格档 rc=0；门禁 purity 16 FAIL 0、contract_refs bitset 5/5（56 行 A51/B5，175 标记/14 文件）、includes PASS（1305 includes/21 头）、license total=1016 bad=0、layout/platform_guard 10 FAIL 0/api_guard PASS；`git diff --check` rc=0 |
| 文件清单 | 新增 2 个负向 + 1 个 cxx14 测试 + 本报告；修改 `docs/test-contract/bitset.md`（+63/−6：头部计数/完成状态、§3 负向 #4/#5 与运行器证据、§8、§11）；**未改**任何库头/共享平台/根文档/CMake/tools/version |
| 独立构建/验证目录 | `/tmp/cxx14-117-worker4`（独立 CMake 构建：gtest 库 `tests/libcxx14_gtest.a`、`tests/libcxx14_gtest_main.a`；未使用共享构建目录）；探针与日志 `/home/wpx/桌面/tmp/cxx14-117-worker4-probes/`（/tmp 夜间曾被 tmpfs 清理，探针/日志已落持久目录） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 结构性 N/A：bitset 公开面 0 个多态类/虚函数/虚析构/纯虚/override/final 站点；无模板派生用户类型（无 EBO/派生包装）；修复 0 行 |
| **P1 / P1-B** | **0** | 无 C++98 可近似但未做项；B 类边界登记见 §5 |
| **P2** | **2** | ①新增 C++14 无多态/属性关键字证据正负向测试；②契约 `docs/test-contract/bitset.md` 计数/负向/§11 同步（本模块写域内，已完成） |
| **B 类边界** | 4 项 | B1 C++98/C++11 无 `override`/`final` 关键字（bitset 头 0 引用 T0 宏）；B2 `reference` 构造访问控制与 GCC 6.4/host 15 的既有边界（1.1.3 P0，非本轮）；B3 `dynamic_cast` 非多态诊断措辞随编译器（正则用 `not polymorphic`）；B4 `hash<bitset<N>>` 具体哈希值载体为表示差异（A #52 既有口径） |
| **C 类（明确不提供）** | 1 项 | `is_final` 公开类型特征不提供（范围 §4.4/§4.5；`__is_final`/`CXX14_DETAIL_IS_FINAL` 仅内部入口）；bitset 头 0 引用 |

- **P0 = 0 判定依据**（范围 §4.3）：逐项核对公开多态类虚析构/异常规范、纯虚未实现、覆盖签名/返回型/异常规范、`override` 未生效、`CXX14_DETAIL_OVERRIDE/FINAL` 在 C++14 被清空或破坏 C++98、用户 final 类型触发库头硬错误——bitset 公开面仅为值类型 `bitset<N>`、嵌套位代理 `reference` 与哈希适配器 `hash<bitset<N>>`（另有 `hash<bitset<0>>` 特化）；无虚函数、无多态基类、无库内部派生用户类型，全部审计项“不适用/无站点”，反向证据见 §2/§3。
- **范围对照**：`接口属性审查范围.md` §4.2 的 6 个公开多态类（functional/error/concurrency）、6 个内部 final 候选（smart_ptr/future）、4 个 C 组真实 P0（tuple/hashtable/allocate_shared/throw_with_nested）均不在 bitset；`-Wsuggest-override` bitset 0 条；`CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL`/`CXX14_DETAIL_IS_FINAL` 在 bitset 头 0 引用。
- **1.1.6 语义保持**：bitset 头 0 改动（`git diff -- include/cxx14/bitset` 为空）；1.1.6 的 constexpr 常量求值子集（B #56）、返回类型/异常规范/`noexcept` 结论原样保持；未给无虚函数站点误加 T0 宏或 `override`/`final` 关键字。1.1.6 B #31（concurrency `mutex`/`once_flag` 非字面）与本模块无关且未触碰。

## 1. 范围、口径与基线

- 依据：`接口属性审查范围.md` §4（v1.1.7 版）、`docs/1.1.7计划书.md`（bitset 任务行：无 virtual/override/final 代码，契约/门禁/审计 + 报告）、`docs/铁面测试规范.md`、`tests/cxx14/README.md`、`docs/test-contract/bitset.md`、`docs/验证/1.1.6/bitset.md`（1.1.6 基线）。
- 审查口径：**P0** = 公开多态类虚析构缺失/异常规范错误、纯虚未实现、覆盖签名/返回型/异常规范错误、`override` 未生效、`CXX14_DETAIL_OVERRIDE/FINAL` 在 C++14 被清空或破坏 C++98/严格档、用户 `final` 类型触发库头硬错误、C++98/严格档回归；**P1** = C++98 可近似但本轮未做；**B** = C++98/平台载体/实现定义边界，不写 A；**P2** = 测试/契约/文档；**C** = 明确不提供。
- 基线环境：Ubuntu 26.04.1 LTS x86_64；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2 (1ubuntu1)`；严格档统一 `-O2 -Wall -Wextra -Werror -pedantic-errors`（C++14 TU 用 `-std=c++14`，g++ 附 `-Wsuggest-override`、clang++ 附 `-Winconsistent-missing-override`；C++98 unit 用 `-std=c++98`）。GCC 6.4 仅作仓库源码对照（`third_party/gcc-6.4/`），未实机运行。
- T0/T1 依赖（lead 已完成 task-161/162，本任务只读引用，不改共享平台头）：`override_spec.hpp` 经 `platform.hpp` 聚合，bitset 头不使用 T0 宏；`run_negative_tests.py` 支持 `NEG-STD: c++14`（本任务新增负向使用）。
- 1.1.6 基线事实（未改，摘录）：`bitset.hpp` 1494 行；`class bitset` 私有继承内部 `_Base_bitset<CXX14_BITSET_WORDS(_Nb)>`（`:732-733`，`private:` `:735`）；`_Base_bitset<0>`/`<1>`/泛型三套实现（`:571`/`:434`/`:133`）；嵌套公开 `class reference`（`:771`）由 `bitset` 私有构造 `(bitset&, size_t)`（`:789-793`，1.1.3 P0 访问控制收紧；注释 `:781-788`）、未定义默认构造（`:779`）、析构/赋值/`~`/`operator bool`/`flip` 公开且 `CXX14_DETAIL_NOEXCEPT`（`:796-831`）；`friend` 仅 `template<typename> friend struct hash;`（`:764`）、`friend class bitset;`（`:773`）、`friend class reference;`（`:833`）三处；`hash<bitset<_Nb>>`（`:1466`）与 `hash<bitset<0>>`（`:1478`）公开继承 `cxx14::container::__hash_base`（A #52 载体约定）；越界/溢出经 `detail::bitset::__throw_out_of_range_fmt`/`__throw_overflow_error`（`:78-105`、`:352-367`、`:607`、`:744-748`）；1.1.6 constexpr 站点 31 处 `CXX14_DETAIL_CONSTEXPR`（B #56）。

## 2. 审计：公开多态类 / 内部类 / override / final / 虚析构 / 访问控制 / 异常规范

### 2.1 方法与原始证据

1. 头文件全文 grep（`bitset.hpp`）：`virtual` = **0**；`override` = **0**；`final` 关键字（`grep -w`）= **0**；`protected` = **0**；`dynamic_cast` = 0；`typeid` = 0；`#pragma GCC system_header` = 0；`#define constexpr`/`push_macro` 关键字宏窗口 = 0；`friend` 3 处（`:764`、`:773`、`:833`，另有 1 处注释 `:787`）；`private:` 1 处（`:735`）+ 嵌套 `reference` 私有区（`:773-793`）。
2. 公开类型清单：`cxx14::bitset<N>`（`:732`）、嵌套 `bitset<N>::reference`（`:771`）、`cxx14::hash<bitset<N>>`（`:1466`）与 `cxx14::hash<bitset<0>>`（`:1478`）、`hash` 继承的 `cxx14::container::__hash_base`（公开的哈希载体基类，无虚函数）；内部类型 `_Base_bitset<0/1/N>`、`__check_position`、`__shift_position`、`_Sanitize`、`_Sanitize_val` 为 `detail`/私有实现，不进入公开多态面。**无公开 class 拥有虚函数/虚析构/纯虚/虚基类。**
3. 继承关系：仅 `bitset : private _Base_bitset<...>`（内部基类，无虚函数、非 final）与 `hash : public __hash_base`（无虚函数、非 final）；`reference` 无基类。无库内部模板派生用户类型。
4. `-Wsuggest-override` 探针（C++14 严格档 + `-Wsuggest-override -Werror` / clang++ `-Winconsistent-missing-override -Werror`）：仅 include `<cxx14/bitset/bitset.hpp>` 并实例化 `bitset<0/8/100>`、`reference`、`hash` 的 TU（`w4_bs_vf_probe.cpp`）及 6 个 cxx14 bitset TU（既有 5 + 新增 1）在 g++ 15.2.0 与 clang++ 22.1.2 下均 **0 告警**（rc=0）。
5. 类型特征证据（C++14 标准模式，`std::` 仅作共同可观察 trait 对照）：`bitset<0>`、`bitset<8>`、`bitset<100>`、`bitset<8>::reference`、`hash<bitset<8>>`、`hash<bitset<0>>` 的 `is_polymorphic` / `has_virtual_destructor` / `is_abstract` / `is_final` 全为 false；`is_nothrow_destructible` 为 true（析构公开 noexcept）；`is_polymorphic`/`has_virtual_destructor`/`is_abstract` 与 `std::bitset<0/8/100>`、`std::hash<std::bitset<8>>` 对拍一致（新 TU `:93-136`）。
6. 非 final 证据：用户派生类型 `derived_bitset : bits8`、`final_bitset final : bits8`、`derived_hash : hash8`、`final_derived_hash final : hash8` 均可定义并实例化（新 TU `:64-82`、`:263-313`），固化 `bitset`/`hash` 公开类型非 final、可继承；`reference` 自身 `!is_final` 已由 `static_assert` 锁定，不另设派生用例（原因见 §5 B2 与 §7 残余风险）。
7. 用户属性关键字证据：include 本库头后声明 `user_poly_derived final`、`~user_poly_derived() override`、`int value() const override`、`user_plain_final final`、`constexpr` 函数与 `noexcept` 函数均编译通过；`std::is_final` 断言为 true、虚派发值正确（新 TU `:38-62`、`:315-336`）——本库无宏窗口，T0 属性宏不干扰用户代码。
8. 访问控制证据：`reference` 默认构造与 `(bitset&, size_t)` 构造均为私有（`!is_constructible<reference>`、`!is_constructible<reference, bitset<8>&, size_t>` 编译期断言）；`reference` 拷贝构造/赋值与 `operator bool` 公开；非 const `operator[]` 返回 `reference`（`:1102`），const `operator[]` 返回 `bool`（`:1106`）；`test()`/`count()`/`size()` 返回 `bool`/`size_t`；`_Unchecked_test` 为私有供 `operator[] const` 使用（`:1013`、`:1107`）。新 TU `:218-260` 实测代理读写穿透与 const 下标 `bool`。
9. 异常层次证据：`bitset<0>::test(0)` 抛 `std::out_of_range`，可被 `std::logic_error` 捕获；`bitset<100>` 全 1 的 `to_ulong()/to_ullong()` 抛 `std::overflow_error`，可被 `std::runtime_error` 捕获；`set/reset/flip` 位置 ≥ N 同为 `std::out_of_range`；与 GCC 6.4 `__throw_out_of_range`/`__throw_overflow_error` 流向一致，未改动异常类型（新 TU `:244-260`、`:333-391`）。
10. 负向证据（C++14）：`[expr.dynamic.cast]` 要求 `dynamic_cast` 源类型为多态类型；对 `bitset<8>` 与 `bitset<8>::reference` 的 `dynamic_cast<void*>` 必须编译失败（新负向 2 条，`NEG-STD: c++14`、`NEG-EXPECT: not polymorphic`；g++ 报 `... (source type is not polymorphic)`、clang++ 报 `... is not polymorphic`，均命中）。
11. 无虚函数 → 无覆盖异常规范站点；bitset 头无库内 `noexcept` 覆盖关系需核对；既有 `CXX14_DETAIL_NOEXCEPT` 展开与 1.1.6 `noexcept` 对拍测试未改动并重跑通过（cxx14 `bitset_cxx14_noexcept_test` 5/5）。
12. C++98/严格档回归证据：`g++/clang++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors` 编译并运行 include 聚合头 + 实例化/派生探针 2/2 rc=0；独立 CMake `ctest -R bitset` 17/17 PASS（含 11 个 unit C++98 目标）。

### 2.2 逐项结论

| # | 审计项 | bitset 现状 | 结论 |
|---|---|---|---|
| 1 | 公开多态类虚析构/异常规范 | **0 个公开多态类**；`bitset`/`reference`/`hash` 非多态、无虚析构 | 无 P0（不适用） |
| 2 | 纯虚函数未实现/可实现却抽象 | 0 个虚函数/纯虚；`is_abstract` 全 false | 无 P0（不适用） |
| 3 | 公开虚函数覆盖签名/返回型/异常规范 | 0 个虚函数、0 处 `override` | 无 P1/P0（不适用） |
| 4 | 内部类 `final` 标定（smart_ptr/future 范围 §4.4） | 0 个内部 final 候选；内部 `_Base_bitset` 未标 final（用户可派生 `bitset` 不受影响） | 无写域冲突/无跨模块依赖 |
| 5 | 用户 `final` 类型触发库头硬错误（EBO/派生包装） | bitset 无 EBO/模板派生用户类型；`throw_with_nested` 落点不在 bitset | 无 P0（不适用） |
| 6 | `CXX14_DETAIL_OVERRIDE/FINAL` C++14 清空/破坏 C++98 | bitset 头 0 引用 T0 宏 | 无 P0（不适用） |
| 7 | `CXX14_DETAIL_IS_FINAL` / `__is_final` 入口 | bitset 头 0 引用 | 无依赖、无共享改动 |
| 8 | 访问控制（public/protected/private、friend、公有继承） | `private:` 1 处 + `reference` 私有构造/未定义默认构造；0 `protected`；`friend` 3 处；`bitset` 私有继承内部基类、公开成员/类型别名可访问（新 TU `:263-313`） | 无问题（既有 1.1.3 P0 口径保持） |
| 9 | C++98 `throw()` vs C++11 `noexcept` | bitset 异常规范全经 `CXX14_DETAIL_NOEXCEPT`；1.1.6 noexcept 对拍 5/5 + 三标准严格档探针 PASS；本轮 0 改动 | 无 P0/P1 |
| 10 | `-Wsuggest-override` | bitset 0 条（两编译器严格档，6 个 cxx14 TU + 属性探针） | 报告登记 0 |
| 11 | 负向面 | 既有 3 条未改、重跑 PASS；新增 2 条 C++14 无多态负向（总 5 条） | C 类保持 + 新增证据 |
| 12 | C++98/严格档回归 | 库 0 改动；C++98 探针 + 11 unit 目标 + CMake 17/17 PASS | 无回归 |
| 13 | 1.1.6 语义保持 | constexpr 子集（B #56）、`noexcept`、返回类型、GCC 6.4 基准结论未动；既有 cxx14 5 TU 19/19 PASS | 无回归 |
| 14 | 契约同步 | `docs/test-contract/bitset.md` 头部计数/完成状态、§3 负向 #4/#5、§8、§11 已同步；§1 A/B 大表与既有 3 条负向未动 | 已完成（§6） |

## 3. P0 判定与修复

- **P0 = 0；库文件 0 改动**（`git diff -- include/cxx14/bitset` 为空；`git status --short -- include/cxx14/bitset` 为空）。逐项理由：
  1. **公开多态类/虚析构/纯虚/覆盖**：bitset 公开面是值类型 `bitset<N>`、位代理 `reference` 与哈希适配器 `hash<bitset<N>>`；`bitset` 仅私有继承内部存储基类 `_Base_bitset`（无虚函数/虚析构/虚基类、非 final），`hash` 公开继承无虚函数的 `__hash_base`。新 TU 以 `is_polymorphic`/`has_virtual_destructor`/`is_abstract`/`is_final` + `is_nothrow_destructible` 与 std 共同可观察 trait 对拍固化；负向以 `dynamic_cast` 拒绝固化“无多态”。
  2. **用户 final 类型库头硬错误**：范围 §4.3 点名的四条落点为 tuple EBO、hashtable EBO、allocate_shared final allocator、throw_with_nested final 包装；bitset 无 EBO、无模板派生用户类型、无 `final` 关键字，故不命中；公开类型自身不标 final（`derived_*` 与 `!is_final` 断言固化），不会阻断用户派生。
  3. **T0 宏错误**：`CXX14_DETAIL_OVERRIDE/FINAL/IS_FINAL` 在 bitset 头 0 引用；C++98 严格档编译探针 rc=0，C++14 严格档 0 告警。
  4. **C++98/严格档回归**：库 0 改动；C++98 探针 2/2、C++11/C++14 探针均通过；独立 CMake 17/17 PASS；既有 cxx14 19/19、负向 5/5 PASS。
- 反向验证（真实执行）：若未来给 bitset/reference/hash 误加虚函数或虚基类，新 TU 的 `is_polymorphic==false`/`has_virtual_destructor==false` 断言与 2 条 `dynamic_cast` 负向将失败；若公开类型被误标 `final`，`derived_*` 类定义与 `!is_final` 断言失败；若 `reference` 构造被误放开为 public，`!is_constructible<reference, bitset<8>&, size_t>` 断言失败；若异常类型被替换成非标准类型，新 TU 的 `catch (const std::logic_error&)`/`catch (const std::runtime_error&)` 与 `EXPECT_THROW` 将失败。
- 排除项：1.1.6 的 constexpr 子集（B #56）、`noexcept` 展开、GCC 6.4 基准、`reference` 私有构造（1.1.3 P0）、`hash` 数值载体（A #52）均为既有基线，非本轮改动。

## 4. 测试变更

### 4.1 新增 `tests/cxx14/bitset/bitset_cxx14_virtual_final_test.cpp`（394 行 / 4 TEST / 41 条可执行 `static_assert` / 75 `EXPECT_*` / 4 CONTRACT 标记）

- 只 include `<cxx14/bitset/bitset.hpp>` + 标准 oracle 头（`<bitset>`/`<cstddef>`/`<stdexcept>`/`<type_traits>`/`<utility>`）+ `<gtest/gtest.h>`；`-std=c++14`；无 `#if/#ifdef`、无平台/能力分档宏、无 `tests/support`/`CXX14_*` 非公开测试宏、无 `cxx14::detail::`/`CXX14_DETAIL_*` 内部名、无 `using namespace`。
- 内容（行号）：
  1. `PublicTypesAreNonPolymorphicLikeStdOracle`（`:176-214`，标记 `:175` → bitset:1）：本库 bitset 0/8/100、reference、hash 非多态/无虚析构/非抽象/非 final；`is_polymorphic`/`has_virtual_destructor`/`is_abstract` 与 std 对拍；std 侧自身也断言非多态。
  2. `ReferencesKeepAccessControlAndNonPolymorphism`（`:218-260`，标记 `:216`/`:217` → bitset:14/:19）：代理读写穿透、const 下标 `bool`、`reference` 不可由用户直接构造；越界/溢出异常为 std 标准异常。
  3. `PublicTypesRemainDerivableAndHashable`（`:263-313`，标记 `:262` → bitset:52）：`derived_bitset`/`final_bitset`、`derived_hash`/`final_derived_hash` 可定义/可哈希；相等对象 hash 同值、`bitset<0>` 恒 0；公开成员可访问。
  4. `UserOverrideFinalAndExceptionSemanticsStayIntact`（`:315-392`）：include 后用户 `override`/`final`/`constexpr`/`noexcept` 仍有效；用户多态虚派发正确；bitset 异常可按标准基类捕获。
- 编译期断言分组（`:85-172`）：公开面用户类型（`:40-82` 定义，`:85-91` 断言）；非多态（`:93-102`）；无虚析构（`:104-113`）；非抽象（`:115-118`）；非 final（`:120-127`）；`is_nothrow_destructible`（`:129-136`）；非 final 可派生（`:139-151`）；访问控制（`:154-172`）。共 42 处 `static_assert`（含 1 处注释/说明），其中 41 条可执行。
- 实测：g++ 15.2.0 与 clang++ 22.1.2 严格档（`-O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override`/`-Winconsistent-missing-override`）0 告警编译、各 **4/4 PASS**（exit 0）；独立 CMake 中目标 `cxx14_test_cxx14_bitset_bitset_cxx14_virtual_final_test` 经 GLOB 自动注册、构建并运行 PASS（未改 `tests/CMakeLists.txt`）。
- 测试回归修正（记录）：①`typedef cxx14::hash<bitset<8> > hash8;` 笔误（`bitset` 非模板实参）→ 改为 `bitset<8>`/`bits8`；②`bitset<0>::test(0)` 实际抛 `std::out_of_range`（消息 `bitset::test: __position (which is 0) >= _Nb (which is 0)`），初稿 `EXPECT_FALSE(zero.test(0))` → 改为 `EXPECT_THROW(zero.test(0), std::out_of_range)`；不改语义、仅修正期望；另 `dynamic_cast` 负向探针对 g++/clang++ 诊断措辞差异用共同子串 `not polymorphic`。

### 4.2 新增负向 2 条（`tests/negative/bitset/`，`NEG-STD: c++14`）

- `neg_bitset_not_polymorphic.cpp`（21 行）：`dynamic_cast<void *>(&b)`（`bitset<8>`，`NEG-LINE`）→ `NEG-EXPECT: not polymorphic`；`[expr.dynamic.cast]` 源非多态必须编译失败。
- `neg_bitset_reference_not_polymorphic.cpp`（22 行）：`dynamic_cast<void *>(&r)`（`bitset<8>::reference`）→ 同上。
- 语义：若未来给 bitset/reference 误加虚函数/多态基类使 `dynamic_cast` 合法，用例不再失败、NEG-EXPECT 不命中，暴露回归；不引用内部名。
- 实测：`run_negative_tests.py --repo . --cxx g++ --jobs 3 --module bitset --gate` → **5 项 FAIL 0**；`--cxx clang++` → **5 项 FAIL 0**（3 既有 + 2 新）。
- 既有 3 条未弱化/未删；`tests/negative/bitset/` 当前 5 个文件；未触碰 `tests/negative/cxx14/` 与 1.1.11 既有负向。

### 4.3 既有测试重跑（未改动，仅回归证据）

- `tests/cxx14/bitset/` 既有 5 TU：`a_review`（3）、`constexpr`（5）、`conversion`（3）、`noexcept`（5）、`special_members`（3），两编译器严格档 `-fsyntax-only` 全 rc=0；新 TU 后合计 **6 TU / 23 TEST**。
- `tests/unit/bitset/` 11 主 TU / 95 TEST（C++98 严格档）：经独立 CMake 重建后 `ctest -R bitset` **17/17 PASS**（11 unit + 6 cxx14；`cxx14_module_bitset` 17 tests、`cxx14_public` 17 tests、`cxx14_std14` 6 tests；0.34s）。

### 4.4 探针与原始输出（`/home/wpx/桌面/tmp/cxx14-117-worker4-probes/`，不入库）

- `w4_bs_inc_probe.cpp`（include 聚合头 + `cxx14::bitset<8>` 实例化/派生）：g++/clang++ × `-std=c++98`/`c++11`/`c++14`，严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors`（C++14 档加 `-Wsuggest-override`；C++11 档不加，避免既有 `error/system_error.hpp` `what` 的 `-Wsuggest-override` 假告警）共 **6/6 rc=0**；修正记录：C++98 档探针中的 `ULL` 字面量改 `UL`（`-Wlong-long`）。
- `w4_bs_inc2.cpp`：C++98 运行探针（派生 `bitset` 并实例化）g++/clang++ 严格档编译+运行 rc=0。
- `w4_bs_vf_probe.cpp`：属性/派生/访问/异常探针，g++/clang++ C++14 严格档 **0 告警**、运行 rc=0；`w4_bs_copy_probe.cpp`（`reference r = b[0];`）g++ `-Werror=deprecated-copy` rc=0。
- 负向诊断探针 `w4_bs_neg1.cpp`/`w4_bs_neg2.cpp`：g++ `error: cannot ‘dynamic_cast’ ‘& b’ (of type ‘class cxx14::bitset<8>*’) to type ‘void*’ (source type is not polymorphic)`；clang++ `error: 'cxx14::bitset<8>' is not polymorphic`；reference 同（`... (of type ‘class cxx14::bitset<8>::reference*’) ...` / `'cxx14::bitset<8>::reference' is not polymorphic`）。
- 新 TU 二进制：`w4_bs_vf_test_g++`、`w4_bs_vf_test_clang++`；日志 `verify-bitset.log`、`gates-bitset.log`、`bitset-build2.log`、`bitset-ctest.log`；CMake 构建在 `/tmp/cxx14-117-worker4`。

## 5. B 类边界与 C 类（登记，不改）

| 编号 | 形态 / 标准状态 | 本库处置 / 边界 | 证据 |
|---|---|---|---|
| B1（语言级，沿用） | C++98/C++11 无 `override`/`final` 关键字；`CXX14_DETAIL_OVERRIDE/FINAL` 在 C++98/C++11 为空（T0 口径） | bitset 头 0 引用上述关键字与 T0 宏；C++14 属性语义不在 bitset 出现；C++98 严格档可解析 | 头 grep（§2.1）；C++98/C++11/C++14 探针 6/6 |
| B2（沿用 1.1.3/1.1.6） | `reference` 构造访问控制与 GCC 6.4/host 15 的既有边界：C++14 `[bitset.reference]` 仅规定公开成员（析构/`operator=`/`operator~`/`operator bool`/`flip`），`(bitset&, size_t)` 构造不是公开接口；host libstdc++ 15 与 libc++ 为 private，GCC 6.4 的 public 为历史扩展；`reference` 未声明 `= default` 拷贝 ctor（host 15 已补），导致 g++ `-Werror=deprecated-copy` 对派生自 `const reference` 左值的派生类告警 | 1.1.3 P0 已收紧为 private（`:781-793`）；本轮新 TU 以 `!is_constructible` 断言固化私有构造，对 GCC 6.4 扩展不作 std 对拍；不派生 `reference`（见 §7 残余风险），负向 `dynamic_cast` 与 `!is_final` 已锁定非多态/非 final；不改库头（非 1.1.7 属性面）。 | 头 `:771-833`；新 TU `:154-172`、`:218-260`；负向 5/5 |
| B3（新增登记） | `dynamic_cast` 源非多态的诊断措辞随编译器/版本不同（g++ 含 “source type is not polymorphic”、clang++ 为 “… is not polymorphic”） | 负向 `NEG-EXPECT` 只匹配共同子串 `not polymorphic`，不锁具体措辞/位置文本 | 负向 2 条；run_negative 5/5 PASS 两编译器；诊断探针原文（§4.4） |
| B4（沿用 A #52） | `hash<bitset<N>>` 具体哈希值载体为表示差异：`[unord.hash]` 仅要求相等对象同值、程序期内稳定；本库 FNV-1a 与 libstdc++ `_Hash_bytes` 数值不同；`hash<bitset<0>>` 恒 0 | 新 TU 仅断言相等对象 hash 同值、`bitset<0>` 恒 0、`noexcept`，不断言具体数值/实现定义布局；标准不要求多态，std 共同 trait 对拍 | `docs/test-contract/bitset.md` #52；新 TU `:280-299` |
| C 类 | `is_final` 公开类型特征不提供（范围 §4.4/§4.5；`__is_final`/`CXX14_DETAIL_IS_FINAL` 仅内部入口） | bitset 不导出 `is_final`；bitset 头 0 引用 `CXX14_DETAIL_IS_FINAL` | 头 grep；`docs/test-contract/bitset.md`；范围 §4.4 |

## 6. P1 / P2 与文档交接

- **P1 = 0**：无 C++98 可近似但本轮未做的属性面项。
- **P2-1（已完成）新增 C++14 正/负向证据测试**：§4.1、§4.2；`tests/cxx14/bitset/` 由 5 TU / 19 TEST → **6 TU / 23 TEST**；bitset 负向由 3 条 → **5 条**。
- **P2-2（已完成，写域内）契约计数/负向/§11 同步**：`docs/test-contract/bitset.md` 在本任务写域内，已直接更新（+63/−6，`git diff --stat`）：头部「测试目录」行（cxx14 6 TU / 23 TEST、负向 5 条）、「完成状态」行（§11、6 TU/23 TEST、负向 5 条）；§3 负向表标题 3→5 条并追加 #4/#5 两行与运行器证据；§8 计数与 1.1.7 验收条目；文末追加 `## 11. 1.1.7 virtual/override/final 属性审查（task-174，worker-4）`（11.1 结论 / 11.2 公开面属性矩阵 / 11.3 新增测试与负向 / 11.4 验证与门禁 / 11.5 边界与残余风险 / 11.6 文件清单）。§1 A/B 行 56 行（A51/B5/C0/D0）与既有 3 条负向未改动；CONTRACT 标记由 171 个/13 文件 → 175 个/14 文件；`check_contract_refs --module bitset` 5 项 FAIL 0。
- **P2-3（已完成）** 本报告 `docs/验证/1.1.7/bitset.md`；`docs/验证/1.1.6/bitset.md` 为历史快照不回改；1.1.6 的 constexpr/auto 返回类型与 GCC 6.4 基准结论继续有效。
- **写域与共享文件**：本任务改动仅 `tests/cxx14/bitset/**`、`tests/negative/bitset/**`、`docs/test-contract/bitset.md`、`docs/验证/1.1.7/bitset.md`；库头 0 改动；未触碰共享平台/根文档/CMake/tools/version/其它模块。

## 7. 验证与证据（真实执行）

- 环境：`Ubuntu 26.04.1 LTS` x86_64；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`；`Ubuntu clang version 22.1.2 (1ubuntu1)`；分支 `ver117/integration`（HEAD `e282d19b`）；独立目录 `/tmp/cxx14-117-worker4`（独立 CMake 构建，gtest 1.8.1 库 `tests/libcxx14_gtest.a`/`tests/libcxx14_gtest_main.a`）；探针/日志在 `/home/wpx/桌面/tmp/cxx14-117-worker4-probes/`。
- 新增 cxx14 TU（两编译器严格档）：
  - `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override -Iinclude -Itests -isystem third_party/googletest/include -isystem third_party/googletest tests/cxx14/bitset/bitset_cxx14_virtual_final_test.cpp /tmp/cxx14-117-worker4/tests/libcxx14_gtest_main.a /tmp/cxx14-117-worker4/tests/libcxx14_gtest.a -lpthread -o .../w4_bs_vf_test_g++`（rc=0，0 告警）→ `4 tests from 1 test case ran. [ PASSED ] 4 tests`（exit 0）。
  - 同命令换 `clang++` 与 `-Winconsistent-missing-override` → rc=0（0 告警）→ `4 tests, 4 PASSED`（exit 0）。
- 独立 CMake：`cmake -S . -B /tmp/cxx14-117-worker4 -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCXX14_BUILD_TESTS=ON -DCXX14_ENABLE_CXX14_TESTS=ON`；仅构建 17 个 bitset 目标（`ninja -j1`，40/40 步，rc=0）→ `ctest --test-dir /tmp/cxx14-117-worker4 -R bitset --output-on-failure` → **100% tests passed, 0 tests failed out of 17**（11 unit + 6 cxx14；0.34s；`cxx14_module_bitset` 17、`cxx14_public` 17、`cxx14_std14` 6）。
- 既有 cxx14 5 TU（g++/clang++ 严格档 `-fsyntax-only`）全 rc=0。
- 负向 bitset 5 条：`python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 3 --module bitset --gate` → `5 项，FAIL 0`；`--cxx clang++` 同 `5 项，FAIL 0`。
- 聚合头语法探针：g++/clang++ × C++98/C++11/C++14 严格档 `-fsyntax-only` **6/6 OK**；C++98 运行探针 2/2 rc=0。
- 门禁（仓库工具真实执行；契约更新后复跑）：
  - `python3 tools/test_purity.py --repo . --module bitset --gate` → `16 项，FAIL 0`（gtest TU 17、负向 5、helper 4、合计 26；C++14 标准模式 6）。
  - `python3 tools/check_contract_refs.py --repo . --module bitset` → `5 项，FAIL 0`（A/B 56 条、B 边界 0、175 标记/14 文件）。
  - `python3 tools/check_test_includes.py --repo .` → PASS（1305 条 include、21 头、0 细粒度/detail）。
  - `python3 tools/check_license_headers.py --repo .` → `total=1016 derived=68 self=948 bad=0`。
  - `python3 tools/check_layout.py --repo .` → PASS（161 头、855 消费者）；`python3 tools/platform_guard.py --repo .` → `10 项，FAIL 0`（扫 161 头；R9 建议级警告非 FAIL）；`python3 tools/api_guard.py --repo . --gate` → PASS（违规 0、未覆盖 0）。
  - `git diff --check` → rc=0；`git diff --numstat -- docs/test-contract/bitset.md` = 63/6；新文件无尾随空白/冲突标记。
- 变更范围核对：`git status --short -- include/cxx14/bitset` 为空（库 0 改动）；本任务写域文件：新 3 个测试文件 + 本报告 + `docs/test-contract/bitset.md`（M）；`git diff --stat -- docs/test-contract/bitset.md` = 1 file changed, 63 insertions(+), 6 deletions(-)。
- **未执行**：全量 `ctest`/全量构建（留 lead 统一集成，避免与其它 worker 争用共享/并行资源）；MSVC/GCC 6.4 实机、32 位/ARM、跨机矩阵不在本轮 worker 范围（GCC 6.4 仅源码对照）；`coverage_report.py`（沿用 1.1.6 基线，未重跑）；跨编译器 std 实现差异断言未写（按任务要求只做共同可观察 trait）。

## 8. 跨模块、风险与交接

- **无共享改动**：未触碰 `include/cxx14/detail/platform/**`、`cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、README/CHANGELOG、根文档、tools、其它模块；未 commit/切分支/建 worktree。
- 合并注意：
  1. 新 C++14 TU 经 `tests/CMakeLists.txt` GLOB 自动注册（独立 CMake 实测目标出现并 PASS）；集成前重新 configure 即可；若 lead 固定目标清单，确认 `cxx14_test_cxx14_bitset_bitset_cxx14_virtual_final_test`。
  2. 新负向位于 `tests/negative/bitset/`（与既有时段负向同目录），由 `run_negative_tests.py --module bitset` 覆盖；`NEG-STD: c++14` 依赖 T1（lead 已落地）。
  3. 契约已同步（§6 P2-2）；若其它 worker 同时改 `docs/test-contract/bitset.md`，集成时按 §11 与本报告差量复核。
- 残余风险：
  1. `reference` 无派生用例：g++ `-Werror=deprecated-copy` 对“以 `const reference` 左值初始化派生类基类”告警（`reference` 有用户 `operator=(const reference&)`、隐式拷贝 ctor 被弃用；GCC 6.4 同设计缺 `= default` 拷贝 ctor，host 15 已补 `= default`）。非 1.1.7 属性面问题；负向 `dynamic_cast` 与 `!is_final` 已足以锁定非多态/非 final。若后续补 `= default` 拷贝 ctor，可恢复派生用例（跨模块/后续项，不在本轮）。
  2. `reference` 构造访问控制按 1.1.3 P0 后的 private 口径；GCC 6.4 的 public 为历史扩展（既有 B2）；若未来调整该边界需同步重审负向/断言与契约。
  3. 负向依赖 C++14 `dynamic_cast` 源非多态语言规则与 `not polymorphic` 共同子串；若编译器措辞变化由负向工具直接暴露。
  4. `hash<bitset>` 数值载体与 host std 不同（A #52 表示差异）；新 TU 仅断言相等同值与 `bitset<0>` 恒 0，不对拍具体数值。
  5. 1.1.6 报告未回改；1.1.6 B #31（concurrency `mutex`/`once_flag` 非字面）与本模块无关且未触碰；1.1.7 后续若为 bitset 新增虚函数/多态站点（不应发生）需重审本结论与负向。
- 交接 lead：task-174 完成后，worker-4 当前队列已清空（1.1.6 与 1.1.7 已分配任务均已交付）；按 lead 指示如无 ready 任务先汇报并等待分配。

## 9. 结论

- **P0 = 0**、**P1 = 0**、**P2 = 2（测试已补；契约已同步）**；库文件 **0 改动**。
- bitset 在 1.1.7 属性族（`virtual`/`override`/`final`、异常类层次、访问控制、异常规范、T0 宏）上**结构性不适用**：公开面为值类型 `bitset<N>`、位代理 `reference` 与哈希适配器 `hash<bitset<N>>`，无虚函数/虚析构/纯虚/override/final 站点；内部存储基类 `_Base_bitset` 无多态、非 final。本报告以头文件逐项 grep、类型特征对拍、`-Wsuggest-override` 探针、C++98/C++11/C++14 严格档探针、`dynamic_cast` 负向与独立 CMake 17/17 给出真实可复核证据。
- 新增 3 个测试文件与契约同步（+63/−6，新增 §11）均已真实执行/校验并记录于 §4/§7；1.1.6 的 constexpr 子集（B #56）、`noexcept` 与 GCC 6.4 基准结论保持不变。
