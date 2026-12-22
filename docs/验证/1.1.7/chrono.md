# chrono 模块 1.1.7 审查报告（virtual/override/final）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.7（`virtual` / `override` / `final` 及异常类层次、访问控制、`CXX14_DETAIL_OVERRIDE/FINAL/IS_FINAL`） |
| 模块 | chrono（公开头 `include/cxx14/chrono/chrono.hpp` 1292 行、`include/cxx14/chrono/ratio.hpp` 729 行，共 2021 行；**库文件 0 改动**） |
| 任务 | `task-171`（owner worker-7；1.1.7 审查线程池顺序 task-170 error → task-175 cstddef → task-171 chrono） |
| 分支 / 基线提交 | `ver117/integration` @ `e282d19b`（只读基线；未 commit / 未切分支 / 未建 worktree） |
| 审查日期 | 2026-12-21 |
| 结论 | **P0 = 0（结构性：chrono 公开面 0 个多态类/虚函数/虚析构/纯虚/override 站点，无库内部派生用户类型）**；P1 = 0；P2 = 2（新增 C++14 正/负向证据测试；契约计数/负向同步——本模块契约 `docs/test-contract/chrono.md` 在写域内，已直接同步）；B 类 4 项、C 类 2 项登记 |
| 测试 | 新增 `tests/cxx14/chrono/chrono_cxx14_virtual_final_test.cpp`（231 行 / 3 TEST / 33 条可执行 `static_assert` / 36 `EXPECT_*`）；新增负向 `tests/negative/chrono/neg_chrono_duration_not_polymorphic.cpp`（20 行）、`neg_chrono_clock_not_polymorphic.cpp`（21 行，均 `NEG-STD: c++14`）；既有 cxx14 4 TU / 18 TEST、unit 12 主 TU + 2 辅 TU / 93 TEST、负向 18 条未改动并重跑通过 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）：新 TU 3/3 PASS（严格档 0 告警）；既有 cxx14 4 TU 18/18 PASS（clang++ 严格档）；独立 CMake `ctest -R chrono` **19/19 PASS**；负向 chrono 20/20 PASS（两编译器）；聚合头 C++98/C++11/C++14 语法探针 6/6；`-Wsuggest-override` 0 告警；门禁 purity 16 FAIL 0、contract_refs chrono 5/5、includes PASS、license bad=0、layout/platform/api_guard PASS；`git diff --check` rc=0 |
| 文件清单 | 新增 2 个负向 + 1 个 cxx14 测试 + 本报告；修改 `docs/test-contract/chrono.md`（+14/−4：§0 计数/维护/完成状态、§3.2 负向 #17/#18、§14）；**未改**任何库头/共享平台/根文档/CMake/tools/version |
| 独立构建/验证目录 | `/tmp/cxx14-117-worker7`（gtest 对象 `obj/gtest-all.o`、`obj/gtest_main.o`；独立 CMake 构建 `cmake/`；未使用共享构建目录） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 结构性 N/A：chrono 公开面 0 个多态类/虚函数/虚析构/纯虚/override/final 站点；无模板派生用户类型（无 EBO/派生包装）；修复 0 行 |
| **P1 / P1-B** | **0** | 无 C++98 可近似但未做项；B 类边界登记见 §5 |
| **P2** | **2** | ①新增 C++14 无多态/属性关键字证据正负向测试；②契约 `docs/test-contract/chrono.md` 计数/负向/§14 同步（本模块写域内，已完成） |
| **B 类边界** | 4 项 | B1 C++98/C++11 无 `override`/`final` 关键字（chrono 两头 0 引用 T0 宏）；B2 `is_steady`/`high_resolution_clock` 别名等实现定义项锁 GCC 6.4 基准；B3 `dynamic_cast` 非多态诊断措辞随编译器（正则用 `not polymorphic`）；B4 `system_clock`/`steady_clock` 继承内部模板基类 `__clock_steady_flag<false/true>` 为 C++98 ODR 弱符号既有设计（无虚函数、非 final） |
| **C 类（明确不提供）** | 2 项 | `chrono_literals`（C++14 字面量后缀，既有 C 类负向 `neg_chrono_literals_absent.cpp` 锁定）；`is_final` 公开类型特征不提供（范围 §4.4/§4.5；`__is_final`/`CXX14_DETAIL_IS_FINAL` 仅内部） |

- **P0 = 0 判定依据**（范围 §4.3）：逐项核对公开多态类虚析构/异常规范、纯虚未实现、覆盖签名/返回型/异常规范、`override` 未生效、`CXX14_DETAIL_OVERRIDE/FINAL` 在 C++14 被清空或破坏 C++98、用户 final 类型触发库头硬错误——chrono 仅值类型（`duration`/`time_point`/`ratio`/`duration_values`/`treat_as_floating_point`）与时段时钟（`system_clock`/`steady_clock`），无虚函数/继承用户类型/模板派生，全部审计项“不适用/无站点”，反向证据见 §2/§3。
- **范围对照**：`接口属性审查范围.md` §4.2 的 6 个公开多态类（functional/error/concurrency）、6 个内部 final 候选（smart_ptr/future）、4 个 C 组真实 P0（tuple/hashtable/allocate_shared/throw_with_nested）均不在 chrono；`-Wsuggest-override` chrono 0 条；`CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL`/`CXX14_DETAIL_IS_FINAL` 在 chrono 两头 0 引用。
- **1.1.6 语义保持**：chrono 两头 0 改动（`git diff` 为空）；1.1.6 的 constexpr/auto/返回类型与异常规范结论（§13）原样保持；未给无虚函数站点误加 T0 宏或 `override`/`final` 关键字。

## 1. 范围、口径与基线

- 依据：`接口属性审查范围.md` §4（v1.1.7 版）、`docs/1.1.7计划书.md`（chrono 任务行）、`docs/铁面测试规范.md`、`tests/cxx14/README.md`、`docs/test-contract/chrono.md`、`docs/验证/1.1.6/chrono.md`（1.1.6 基线）。
- 审查口径：**P0** = 公开多态类虚析构缺失/异常规范错误、纯虚未实现、覆盖签名/返回型/异常规范错误、`override` 未生效、`CXX14_DETAIL_OVERRIDE/FINAL` 在 C++14 被清空或破坏 C++98/严格档、用户 `final` 类型触发库头硬错误、C++98/严格档回归；**P1** = C++98 可近似但本轮未做；**B** = C++98/平台载体/实现定义边界，不写 A；**P2** = 测试/契约/文档；**C** = 明确不提供。
- 基线环境：Ubuntu 26.04.1 LTS x86_64；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2 (1ubuntu1)`；严格档统一 `-O2 -Wall -Wextra -Werror -pedantic-errors`（C++14 TU 用 `-std=c++14`，附加 `-Wsuggest-override`；C++98 unit 用 `-std=c++98`）。GCC 6.4 仅作仓库源码对照（`third_party/gcc-6.4/`），未实机运行。
- T0/T1 依赖（lead 已完成 task-161/162，本任务只读引用，不改共享平台头）：`override_spec.hpp` 经 `platform.hpp` 聚合，chrono 两头不使用 T0 宏；`run_negative_tests.py` 支持 `NEG-STD: c++14`（本任务新增负向使用）。
- 1.1.6 基线事实（未改，摘录）：`system_clock`/`steady_clock` 派生自内部模板基类 `__clock_steady_flag<false/true>`（`chrono.hpp:880-886`，`system_clock : __clock_steady_flag<false>` `:893`、`steady_clock : __clock_steady_flag<true>` `:940`；用于 C++98 非模板 static 成员的 vague linkage/ODR），`high_resolution_clock` 为 `system_clock` 别名（`:962`）；`chrono.hpp` 对 `constexpr`/`noexcept` 做 `push_macro`/`pop_macro` 窗口（`:98-99`、`:104`、`:1285-1286`），`system_clock::now`/`to_time_t`/`from_time_t`/`steady_clock::now` 的异常规范由 `CXX14_DETAIL_NOEXCEPT` 展开（`:909/:913/:920/:950/:980/:989`；C++98 为 `throw()`，C++11+ 为 `noexcept`）；`ratio` 在 `cxx14` 命名空间、`milli` 为 `cxx14::milli`；`duration`/`time_point` 私有数据成员（`chrono.hpp:539/769` 等）与 `ratio.hpp` 内部辅助模板私有段（10 处 `private:`）为既有封装，无 `protected`/`friend`。

## 2. 审计：公开多态类 / 内部类 / override / final / 虚析构 / 访问控制 / 异常规范

### 2.1 方法与原始证据

1. 两头全文 grep（`chrono.hpp`、`ratio.hpp`）：`virtual` = **0** / 0；`override` = **0** / 0；`final` 关键字 = **0** / 0（`ratio.hpp` 的 `__n_final`/`__d_final` 是内部 typedef 名，非 `final` 关键字，`grep -w final` 为 0）；`noexcept` 出现 14 处全部为注释/宏窗口与 `CXX14_DETAIL_NOEXCEPT` 展开点（无直接 `override`/`final` 关键字）；`protected` = 0 / 0；`friend` = 0 / 0；`private:` = 3 / 10（`chrono.hpp:202/539/769` 与 `ratio.hpp` 内部辅助模板/类私有成员）。
2. 公开类型清单：`cxx14::chrono::duration`、`time_point`、`duration_values`、`treat_as_floating_point`、`system_clock`、`steady_clock`、`high_resolution_clock`（别名）；`cxx14::ratio`、`cxx14::milli` 等 17 个 ratio 别名；`duration_cast`/`time_point_cast`/运算符/字面量（不提供）等自由函数。**无 class 拥有虚函数/虚析构/纯虚/基类用户可多态删除**。
3. 继承关系：仅 `system_clock`/`steady_clock` → `__clock_steady_flag<false/true>`（内部空模板基类，无成员函数虚/非 final；公开继承、`is_empty` 不影响 `sizeof`；属于 1.1.4 既有 C++98 ODR 设计，非 1.1.7 引入）；其余公开类型无继承、无内部派生用户类型。
4. `-Wsuggest-override` 探针（C++14 严格档 + `-Wsuggest-override -Werror`）：仅 include `<cxx14/chrono/chrono.hpp>` 并实例化 `duration`/`seconds`/`time_point` 的 TU 在 g++ 15.2.0 与 clang++ 22.1.2 下均 **0 告警**（rc=0）；新 C++14 测试 TU 同档 0 告警。
5. 类型特征证据（C++14 标准模式，`std::` 仅作共同可观察 trait 对照）：`duration<int>`、`duration<double, cxx14::milli>`、`time_point<system_clock>`、`system_clock`、`steady_clock`、`ratio<2,4>`、`duration_values<int>`、`treat_as_floating_point<double>` 的 `is_polymorphic` / `has_virtual_destructor` / `is_abstract` / `is_final` 全为 false；`is_nothrow_destructible` 为 true（析构公开 `noexcept`）；`is_polymorphic`/`has_virtual_destructor`/`is_abstract` 与 `std::chrono` 对应类型对拍一致（新 TU `:89-151`）。
6. 非 final 证据：用户派生类型 `derived_duration : ch::duration<int>`、`derived_time_point : ch::time_point<ch::system_clock, ch::seconds>`、`derived_ratio : cxx14::ratio<1,3>`、`derived_system_clock : ch::system_clock`、`derived_steady_clock : ch::steady_clock` 均可定义并实例化（新 TU `:58-77`、`:186-210`），固化公开类型非 final、访问控制为 public 继承。
7. 用户属性关键字证据：include 本库头后声明 `user_poly_derived final`、`~user_poly_derived() override`、`int value() const override`、`user_plain_final final`、`constexpr` 函数与 `noexcept` 函数均编译通过；`std::is_final` 断言为 true、虚派发值正确（新 TU `:32-54`、`:81-87`、`:212-229`）——本库宏窗口 push/pop 恢复完整，T0 属性宏不干扰用户代码。
8. 负向证据（C++14）：`[expr.dynamic.cast]` 要求 `dynamic_cast` 源类型为多态类型；对 `duration<int>` 与 `system_clock` 的 `dynamic_cast<void*>` 必须编译失败（新负向 2 条，`NEG-STD: c++14`、`NEG-EXPECT: not polymorphic`；g++ 报 `... (source type is not polymorphic)`、clang++ 报 `... is not polymorphic`，均命中）。
9. 异常规范证据：无虚函数 → 无覆盖异常规范站点；仅 `now`/`to_time_t`/`from_time_t` 带 `CXX14_DETAIL_NOEXCEPT`（C++98 `throw()` / C++11+ `noexcept`），既有 `chrono_cxx14_noexcept_parity_test.cpp` 6/6 PASS 与 C++98/C++11/C++14 严格档探针共同证明宏展开无回归；未新增/修改库内异常规范。
10. C++98 严格档回归证据：`g++/clang++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override` 编译并运行 include 聚合头 + 实例化探针 2/2 rc=0；独立 CMake `ctest -R chrono` 19/19 PASS（含 12 unit C++98 目标）。

### 2.2 逐项结论

| # | 审计项 | chrono 现状 | 结论 |
|---|---|---|---|
| 1 | 公开多态类虚析构/异常规范 | **0 个公开多态类**；全部公开类型非多态、无虚析构 | 无 P0（不适用） |
| 2 | 纯虚函数未实现/可实现却抽象 | 0 个虚函数/纯虚；`is_abstract` 全 false | 无 P0（不适用） |
| 3 | 公开虚函数覆盖签名/返回型/异常规范 | 0 个虚函数、0 处 `override` | 无 P1/P0（不适用） |
| 4 | 内部类 `final` 标定（smart_ptr/future 范围 §4.4） | 0 个内部 final 候选；内部基类 `__clock_steady_flag` 未标 final（用户可派生 `system_clock`） | 无写域冲突/无跨模块依赖 |
| 5 | 用户 `final` 类型触发库头硬错误（EBO/派生包装） | chrono 无 EBO/模板派生用户类型；`throw_with_nested` 落点不在 chrono | 无 P0（不适用） |
| 6 | `CXX14_DETAIL_OVERRIDE/FINAL` C++14 清空/破坏 C++98 | chrono 两头 0 引用 T0 宏 | 无 P0（不适用） |
| 7 | `CXX14_DETAIL_IS_FINAL` / `__is_final` 入口 | chrono 0 引用 | 无依赖、无共享改动 |
| 8 | 访问控制（public/protected/private、friend、公有继承） | 3+10 处 `private:` 为公开类私有数据/内部辅助模板私有段；0 `protected`/0 `friend`；公开类型 public 继承、公开成员/静态常量/别名可访问（新 TU `:186-210`） | 无问题 |
| 9 | C++98 `throw()` vs C++11 `noexcept` | `CXX14_DETAIL_NOEXCEPT` 宏窗口（`:99-104`/`:1285-1288`）在 C++98 展开 `throw()`、C++11+ 展开 `noexcept`；既有 spec 对拍 6/6 + 三标准严格档探针 PASS | 无 P0/P1 |
| 10 | `-Wsuggest-override` | chrono 0 条（两编译器严格档） | 报告登记 0 |
| 11 | 负向面 | 既有 18 条未改、重跑 PASS；新增 2 条 C++14 无多态负向 | C 类保持 + 新增证据 |
| 12 | C++98/严格档回归 | 库 0 改动；C++98 探针 + 12 unit 目标 + CMake 19/19 PASS | 无回归 |
| 13 | 1.1.6 语义保持 | constexpr/auto/返回类型、异常规范、GCC 6.4 基准结论未动；既有 cxx14 18/18 PASS | 无回归 |
| 14 | 契约同步 | `docs/test-contract/chrono.md` §0 计数、§3.2 负向 #17/#18、§14 已同步；§1 A/B 行与 CONTRACT 标记未动 | 已完成（§6） |

## 3. P0 判定与修复

- **P0 = 0；库文件 0 改动**（`git diff -- include/cxx14/chrono` 为空；`git status --short` 对两头为空）。逐项理由：
  1. **公开多态类/虚析构/纯虚/覆盖**：chrono 公开面全是值类型与静态时钟类型；仅 `system_clock`/`steady_clock` 继承内部空模板基类（静态 `is_steady` 的 C++98 ODR 载体，注释见 `chrono.hpp:868-886`），无虚函数/虚析构/虚基类。新 TU 以 `is_polymorphic`/`has_virtual_destructor`/`is_abstract`/`is_final` + `is_nothrow_destructible` 与 std 共同可观察 trait 对拍固化，负向以 `dynamic_cast` 拒绝固化“无多态”。
  2. **用户 final 类型库头硬错误**：范围 §4.3 点名的四条落点为 tuple EBO、hashtable EBO、allocate_shared final allocator、throw_with_nested final 包装；chrono 无 EBO、无模板派生用户类型、无 `final` 关键字，故不命中；公开类型自身不标 final（`derived_*` 与 `!is_final` 断言固化），不会阻断用户派生。
  3. **T0 宏错误**：`CXX14_DETAIL_OVERRIDE/FINAL/IS_FINAL` 在 chrono 两头 0 引用；C++98 严格档编译探针 rc=0，C++14 严格档 0 告警。
  4. **C++98/严格档回归**：库 0 改动；C++98 探针 2/2、C++11/C++14 探针均通过；独立 CMake 19/19 PASS；既有 cxx14 18/18、负向 20/20 PASS。
- 反向验证（真实执行）：若未来给 chrono 公开类型误加虚函数/虚基类，新 TU 的 `is_polymorphic==false`、`has_virtual_destructor==false` 断言与 2 条 `dynamic_cast` 负向将失败；若公开类型被误标 `final`，`derived_*` 类定义与 `!is_final` 断言失败；若宏窗口漏 pop 或 T0 宏错误清空属性，`UserOverrideAndFinalWorkAfterInclude` 无法编译或 `is_final` 断言失败。
- 排除项：1.1.6 的 constexpr/auto/返回类型与异常规范结论、`__clock_steady_flag` 设计、`ratio.hpp` 的 `__n_final` typedef 与 GCC 6.4 基准（`is_steady`/`high_resolution_clock` 别名）均为既有基线，非本轮改动。

## 4. 测试变更

### 4.1 新增 `tests/cxx14/chrono/chrono_cxx14_virtual_final_test.cpp`（231 行 / 3 TEST / 33 条可执行 `static_assert` / 36 `EXPECT_*`）

- 只 include `<cxx14/chrono/chrono.hpp>` + 标准 oracle 头（`<chrono>`/`<type_traits>`）+ `<gtest/gtest.h>`；`-std=c++14`；无 `#if/#ifdef`、无平台/能力分档宏、无 `tests/support`/`CXX14_*` 非公开测试宏、无 `cxx14::detail::`/`CXX14_DETAIL_*` 内部名、无 `using namespace`。
- 内容：
  1. `PublicTypesAreNonPolymorphicLikeStdOracle`（`:154-184`）：本库 8 个公开类型非多态/无虚析构/非抽象/非 final；`is_polymorphic`/`has_virtual_destructor`/`is_abstract` 与 `std::chrono` 对应类型对拍；std 侧自身也断言非多态。
  2. `PublicTypesRemainDerivableAndAccessible`（`:186-210`）：`derived_duration`/`derived_time_point`/`derived_ratio`/`derived_system_clock`/`derived_steady_clock` 可定义并继承语义（非 final 证据）；公开构造/成员/静态常量/别名可访问，且 `is_steady` 与别名按 GCC 6.4 唯一基准（system=false、steady=true、`high_resolution_clock` == `system_clock`、`system_clock::duration` == `nanoseconds`）。
  3. `UserOverrideAndFinalWorkAfterInclude`（`:212-229`）：include 后用户 `override`/`final`/`constexpr`/`noexcept` 仍有效；用户多态基类虚析构/虚派发正确；`std::is_final` 为 true。
- 编译期断言分组（`:81-151`）：用户属性（`:81-87`）；非多态（`:89-104`）；无虚析构（`:106-115`）；非抽象（`:117-126`）；非 final（`:128-141`）；`is_nothrow_destructible`（`:143-151`）。共 34 处 `static_assert`（含 1 处源文件注释/说明），其中 33 条可执行。
- 实测：g++ 15.2.0 与 clang++ 22.1.2 严格档（`-O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override`）0 告警编译、各 **3/3 PASS**（exit 0）；独立 CMake 中目标 `cxx14_test_cxx14_chrono_chrono_cxx14_virtual_final_test` 经 GLOB 自动注册、构建并运行 PASS（未改 `tests/CMakeLists.txt`）。
- 测试回归修正（记录）：初稿 `time_point<ch::system_clock>` 的 `time_since_epoch().count()` 期望 3/2，实际默认 duration 为 `nanoseconds`（3e9/2e9）→ 改为显式 `time_point<system_clock, seconds>`；不改语义、仅修正期望所对应的类型；另 `cxx14::milli` 命名空间与 gtest 宏逗号问题已在定稿前修正。

### 4.2 新增负向 2 条（`tests/negative/chrono/`，`NEG-STD: c++14`）

- `neg_chrono_duration_not_polymorphic.cpp`（20 行）：`dynamic_cast<void *>(&d)`（`duration<int>`，`NEG-LINE`）→ `NEG-EXPECT: not polymorphic`；`[expr.dynamic.cast]` 源非多态必须编译失败。
- `neg_chrono_clock_not_polymorphic.cpp`（21 行）：`dynamic_cast<void *>(&clk)`（`system_clock`）→ 同上。
- 语义：若未来给 duration/clock 误加虚函数/多态基类使 `dynamic_cast` 合法，用例不再失败、NEG-EXPECT 不命中，暴露回归；不引用内部名。
- 实测：`run_negative_tests.py --repo . --cxx g++ --jobs 4 --module chrono --gate` → **20 项 FAIL 0**；`--cxx clang++` → **20 项 FAIL 0**（18 既有 + 2 新）。
- 既有 18 条未弱化/未删；`tests/negative/chrono/` 当前 20 个文件；`tests/negative/chrono/` 与 `tests/negative/cxx14/` 分属不同模块目录，本任务未触碰后者。

### 4.3 既有测试重跑（未改动，仅回归证据）

- `tests/cxx14/chrono/` 既有 4 TU：`chrono_cxx14_constexpr_test`（5）、`chrono_cxx14_noexcept_parity_test`（6）、`chrono_cxx14_steady_contract_test`（2）、`chrono_cxx14_traits_test`（5），clang++ 严格档 **18/18 PASS**；新 TU 后合计 **5 TU / 21 TEST**。
- `tests/unit/chrono/` 12 主 TU + 2 辅助 TU / 93 TEST（C++98 严格档）：经独立 CMake 重建后 `ctest -R chrono` **19/19 PASS**（12 unit + 2 integration + 5 cxx14；`cxx14_module_chrono` 17 tests、`cxx14_std14` 5 tests、`cxx14_timing` 1 test）。

### 4.4 探针与原始输出（`/tmp/cxx14-117-worker7`，不入库）

- `chrono_inc_probe.cpp`（include 聚合头 + `cxx14::chrono::seconds` 实例化）：g++/clang++ × `-std=c++98`/`c++11`/`c++14`，严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override -fsyntax-only` 共 **6/6 rc=0**。
- `chrono_vf_probe.cpp`：`-Wsuggest-override` + 特征/派生检查，g++/clang++ C++14 严格档 0 告警。
- `chrono_dc_probe.cpp`：确认两编译器 `dynamic_cast` 非多态错误原文均含 `not polymorphic`（供负向正则；不入库）。
- 新 TU 二进制：`/tmp/cxx14-117-worker7/chrono_vf_g`、`chrono_vf_c`；CMake 构建 `cmake/`。

## 5. B 类边界与 C 类（登记，不改）

| 编号 | 形态 / 标准状态 | 本库处置 / 边界 | 证据 |
|---|---|---|---|
| B1（语言级，沿用） | C++98/C++11 无 `override`/`final` 关键字；`CXX14_DETAIL_OVERRIDE/FINAL` 在 C++98/C++11 为空（T0 口径） | chrono 两头 0 引用上述关键字与 T0 宏；C++14 属性语义不在 chrono 出现；C++98 严格档可解析 | 两头 grep（§2.1）；C++98/C++11/C++14 探针 6/6 |
| B2（沿用 1.1.6） | `is_steady` 与 `high_resolution_clock` 别名选择属实现定义（GCC 6.4 与宿主 std 可不同） | 新 TU 对 `is_steady`/`high_resolution_clock` 锁 GCC 6.4 唯一基准（system=false、steady=true、alias=system_clock）；std 仅用于 `is_polymorphic`/`has_virtual_destructor`/`is_abstract` 共同可观察 trait 对拍 | 新 TU `:186-210`；`docs/test-contract/chrono.md` §13 口径 |
| B3（新增登记） | `dynamic_cast` 源非多态的诊断措辞随编译器/版本不同（g++ 含 “source type is not polymorphic”、clang++ 为 “… is not polymorphic”） | 负向 `NEG-EXPECT` 只匹配共同子串 `not polymorphic`，不锁具体措辞/位置文本 | 负向 2 条；run_negative 20/20 PASS 两编译器 |
| B4（新增登记） | `system_clock`/`steady_clock` 公开继承内部模板基类 `__clock_steady_flag<false/true>`（`chrono.hpp:880-886`、`:893`、`:940`），该基类以 `__` 前缀处于 `cxx14::chrono` 可见面（非 `detail`） | 既有 1.1.4 C++98 ODR 弱符号设计（`is_steady` 非模板 static 成员取址/绑定引用 `-O0` 不重复定义）；基类无虚函数、非 final、空基类不改变 `sizeof`；本轮不改，`is_polymorphic`/`is_final`/派生证据固化其无多态、可派生 | 两头代码；新 TU `:89-151`、`:186-210`；`.1.6 基线 §13` |
| C 类 | `is_final` 公开类型特征不提供（范围 §4.4/§4.5；C 类边界，`__is_final`/`CXX14_DETAIL_IS_FINAL` 仅内部入口）；`chrono_literals` 不提供（C++14 字面量后缀超 C++98 单标准承诺） | chrono 不导出 `is_final`；`chrono_literals` 由既有负向 `neg_chrono_literals_absent.cpp` 锁定不可见；chrono 两头 0 引用 `CXX14_DETAIL_IS_FINAL` | 两头 grep；负向 20/20 PASS；`docs/test-contract/chrono.md` #53 |

## 6. P1 / P2 与文档交接

- **P1 = 0**：无 C++98 可近似但本轮未做的属性面项。
- **P2-1（已完成）新增 C++14 正/负向证据测试**：§4.1、§4.2；`tests/cxx14/chrono/` 由 4 TU / 18 TEST → **5 TU / 21 TEST**；chrono 负向由 18 条 → **20 条**。
- **P2-2（已完成，写域内）契约计数/负向/§14 同步**：`docs/test-contract/chrono.md` 在本任务写域（`docs/test-contract/chrono.md`）内，已直接更新（+14/−4，`git diff --stat`）：§0 测试目录（cxx14 5 TU/21 TEST、负向 20 条）、契约维护行（1.1.7 task-171 + 报告链接）、完成状态行（§14、5 TU/21 TEST、负向 20 条）；§3.2 说明 16→20 条并追加 #17/#18 两行；文末追加 `## 14. 1.1.7 virtual/override/final 属性审查（task-171，worker-7）`。§1 A/B 行 55 行（A40/B5/C9/D1）与 CONTRACT 标记 88 个/11 文件未改动；`check_contract_refs --module chrono` 5 项 FAIL 0。
- **P2-3（已完成）** 本报告 `docs/验证/1.1.7/chrono.md`；`docs/验证/1.1.6/chrono.md` 为历史快照不回改；1.1.6 的 constexpr/auto/返回类型与 GCC 6.4 基准结论继续有效。
- **写域与共享文件**：本任务改动仅 `tests/cxx14/chrono/**`、`tests/negative/chrono/**`、`docs/test-contract/chrono.md`、`docs/验证/1.1.7/chrono.md`；库头 0 改动；未触碰共享平台/根文档/CMake/tools/version。

## 7. 验证与证据（真实执行）

- 环境：`Ubuntu 26.04.1 LTS` x86_64；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`；`Ubuntu clang version 22.1.2 (1ubuntu1)`；分支 `ver117/integration`（HEAD `e282d19b`）；独立目录 `/tmp/cxx14-117-worker7`（gtest 1.8.1 自编 `obj/gtest-all.o`/`obj/gtest_main.o`；独立 CMake 构建在 `cmake/`）。
- 新增 cxx14 TU（两编译器严格档）：
  - `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override -Iinclude -isystem third_party/googletest/include -isystem third_party/googletest -c tests/cxx14/chrono/chrono_cxx14_virtual_final_test.cpp -o /tmp/cxx14-117-worker7/obj/chrono_vf_g.o`（rc=0，0 告警）→ 链接 gtest 对象 → `3 tests from 1 test case ran. [ PASSED ] 3 tests`（exit 0）。
  - 同命令换 `clang++` → rc=0（0 告警）→ `3 tests, 3 PASSED`（exit 0）。
- 独立 CMake：`cmake -S . -B /tmp/cxx14-117-worker7/cmake -G Ninja -DCXX14_BUILD_TESTS=ON` → `ctest --test-dir /tmp/cxx14-117-worker7/cmake -R chrono --output-on-failure` → **100% tests passed, 0 tests failed out of 19**（12 unit + 2 integration + 5 cxx14；`cxx14_module_chrono` 17、`cxx14_std14` 5、`cxx14_timing` 1）。
- 既有 cxx14 4 TU（clang++ 严格档重建运行）：5+6+2+5 = **18/18 PASS**。
- 负向 chrono 20 条：`python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 4 --module chrono --gate` → `20 项，FAIL 0`；`--cxx clang++` 同 `20 项，FAIL 0`。
- 聚合头语法探针：g++/clang++ × C++98/C++11/C++14 严格档 `-fsyntax-only` **6/6 OK**（`-Wsuggest-override` 0 告警）。
- 门禁（仓库工具真实执行；契约更新后复跑）：
  - `python3 tools/test_purity.py --repo . --module chrono --gate` → `16 项，FAIL 0`。
  - `python3 tools/check_contract_refs.py --repo . --module chrono` → `5 项，FAIL 0`（A/B 45 条、B 边界 0、88 标记/11 文件）。
  - `python3 tools/check_test_includes.py --repo .` → PASS（1268 条 include、21 头、0 细粒度/detail）。
  - `python3 tools/check_license_headers.py --repo .` → `total=983 derived=68 self=915 bad=0`。
  - `python3 tools/check_layout.py --repo .` → PASS（两级公开面完整）；`python3 tools/platform_guard.py --repo .` → `10 项，FAIL 0`；`python3 tools/api_guard.py --repo . --gate` → PASS。
  - `git diff --check -- docs/test-contract/chrono.md` → rc=0；新文件无尾随空白/冲突标记（grep 校验）。
- 变更范围核对：`git status --short -- include/cxx14/chrono` 为空（库 0 改动）；本任务写域 files：新 3 个测试文件 + 本报告 + `docs/test-contract/chrono.md`（M）；`git diff --stat -- docs/test-contract/chrono.md` = 1 file changed, 14 insertions(+), 4 deletions(-)。
- **未执行**：全量 `ctest`/全量构建（留 lead 统一集成，避免与其它 worker 争用共享/并行资源）；MSVC/GCC 6.4 实机、32 位/ARM、五机三机验证不在本轮 worker 范围（GCC 6.4 仅源码对照）；C++11 模式 constexpr 对拍（1.1.6 口径外）；`coverage_report.py`（沿用 1.1.6 基线，未重跑）；跨编译器 std 实现差异断言未写（按任务要求只做共同可观察 trait）。

## 8. 跨模块、风险与交接

- **无共享改动**：未触碰 `include/cxx14/detail/platform/**`、`cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、README/CHANGELOG、根文档、tools、其它模块；未 commit/切分支/建 worktree。
- 合并注意：
  1. 新 C++14 TU 经 `tests/CMakeLists.txt` GLOB 自动注册（独立 CMake 实测目标出现并 PASS）；集成前重新 configure 即可；若 lead 固定目标清单，确认 `cxx14_test_cxx14_chrono_chrono_cxx14_virtual_final_test`。
  2. 新负向位于 `tests/negative/chrono/`（与既有时段负向同目录），由 `run_negative_tests.py --module chrono` 覆盖；`NEG-STD: c++14` 依赖 T1（lead 已落地）。
  3. 契约已同步（§6 P2-2）；若其它 worker 同时改 `docs/test-contract/chrono.md`，集成时按 §14 与本报告差量复核。
- 残余风险：
  1. `is_steady`/`high_resolution_clock` 别名、时钟 epoch/分辨率等实现定义项按 GCC 6.4 唯一基准，宿主 std 不纳入这些断言；若未来平台矩阵改口径需重审 §5 B2。
  2. 负向依赖 C++14 `dynamic_cast` 源非多态语言规则与 `not polymorphic` 共同子串；若编译器措辞变化由负向工具直接暴露。
  3. `__clock_steady_flag` 为 `cxx14::chrono` 可见内部基类（非 `detail`），既有 B4 设计；若后续清理/改名，需保持 `system_clock`/`steady_clock` 非多态、非 final 及 ODR 行为，并重跑本 TU/负向/`-Wsuggest-override`。
  4. 1.1.6 报告未回改；1.1.7 后续若为 chrono 新增虚函数/多态站点（不应发生）需重审本结论与负向。
- 交接 lead：task-171 完成后，worker-7 队列（error → cstddef → chrono）三项全部完成并回执；契约差量已在本任务内闭合。

## 9. 结论

- **P0 = 0**、**P1 = 0**、**P2 = 2（测试已补；契约已同步）**；库文件 **0 改动**。
- chrono 在 1.1.7 属性族（`virtual`/`override`/`final`、异常类层次、访问控制、异常规范、T0 宏）上**结构性不适用**：公开面为值类型与静态时钟类型，无虚函数/虚析构/纯虚/override/final 站点；内部空模板基类 `__clock_steady_flag` 非多态、非 final。本报告以两头逐项 grep、类型特征对拍、`-Wsuggest-override` 探针、C++98/C++11/C++14 严格档探针、`dynamic_cast` 负向与独立 CMake 19/19 给出真实可复核证据。
- 新增 3 个测试文件与契约同步（+14/−4）均已真实执行/校验并记录于 §4/§7；1.1.6 的 constexpr/auto/返回类型与 GCC 6.4 基准结论保持不变。
