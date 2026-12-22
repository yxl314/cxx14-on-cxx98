# variadic 模块 1.1.7 审查报告（virtual / override / final 接口属性族）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.7 / **virtual / override / final（含析构、访问控制、异常规范）** |
| 模块 | `variadic`（`include/cxx14/variadic/variadic.hpp` 928 行、`include/cxx14/variadic/typelist.hpp` 376 行、`detail/variadic_pp_include.hpp` 11 行；`tests/**/variadic/**`；`docs/test-contract/variadic.md`） |
| 任务 | `task-181`（owner worker-3；先 `task-163 container`，后 `task-181 variadic`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-111-base` / `ver117/integration` @ `e282d19b5fba33c2fce4a8ba4a09daaf740e40f1`（`main` 基线；只读基线、未 commit / 未切分支 / 未建 worktree） |
| 参考 | `接口属性审查范围.md` §4（1.1.7 行与 §4.2 模块映射 variadic 行）、`docs/1.1.7计划书.md`（variadic 行：`无 virtual/override/final 代码 \| 契约/门禁/审计；报告 \| N/A \| 0.25`）、`docs/铁面测试规范.md`、`tests/cxx14/README.md`；GCC 6.4 `third_party/gcc-6.4/`（variadic 为 C++98 扩展，**无 GCC 6.4 对拍基线**；C++14 侧只对拍标准强制语义） |
| 编译器 / 矩阵 | 本机 `g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`clang++ 22.1.2`；严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors`（`-std=c++14` / `-std=c++98`）；`-Wsuggest-override` 仅作探针；全量 `ctest` 由 lead 最终轮统一执行 |
| 结论 | **P0 = 0；P1 = 0；P1-B = 0；B 类边界 0 新增；C 类 0 新增；P2 = 2**（① `_M_lvalue_ok` 私有访问控制补 C++98/C++14 双档负向锁定；② 契约计数/§3/§9 与本报告同步）。`include/cxx14/variadic/**` **未改**；零 `virtual`/`override`/`final` 关键字、零用户声明析构、零公开多态类；`-Wsuggest-override` 探针 C++14 档 0 告警；T0 `override_spec.hpp` 经聚合头传递可见但本模块 0 使用。 |
| 测试 | 新增 `tests/cxx14/variadic/variadic_cxx14_final_test.cpp`（509 行、4 TEST、62 处 `static_assert`、46 处 `EXPECT_*` + 15 处 `ASSERT_*`、20 条 `// CONTRACT: variadic:<row>` 标记）；新增负向 2 条（`neg_variadic_private_lvalue_detector.cpp` C++98、`neg_variadic_private_lvalue_detector_cxx14.cpp` `NEG-STD: c++14`）；既有 `tests/cxx14/variadic/` 2 TU / 4 TEST 回归；`tests/unit/variadic/` 14 TU / 79 TEST 双编译器 C++98 回归 |
| 源码改动 | `include/cxx14/variadic/**` **未改**；共享平台头/`tests/CMakeLists.txt`/根文档 **未改**；仅改 `docs/test-contract/variadic.md` 并新增测试与负向文件 |
| 结果 | 严格档：新 cxx14 测试 **4/4 PASS**（g++/clang++ 均 0 警告）；既有 cxx14 回归 **3/3 + 1/1 = 4/4 PASS**（两编译器）；负向 **9/9 PASS**（g++ 与 clang++）；unit C++98 **14 TU / 79 TEST PASS**（g++ 与 clang++）；多标准聚合头 TU g++/clang++ × c++98/11/14 **6/6 OK**；纯度门禁 16/16 PASS；契约对账 5/5 PASS（A/B 行 32、169 标记/16 文件）；`check_test_includes`/`check_layout`/`check_license_headers`/`layer_guard`/`platform_guard` 全 PASS；`git diff --check` rc=0。独立路径 `/tmp/cxx14-117-worker3`，未跑全量 `build-1.1.7`/ctest。 |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 模块内无任何 `virtual`/`override`/`final` 代码、无用户声明析构、无公开多态类；`construct` 只做 `new`/placement new + 构造，不继承目标类型、不做 EBO，final 目标（含多态 final 派生目标）天然成立；无库头硬错误 |
| **P1 / P1-B** | **0** | C++98/C++11 无 `override`/`final` 关键字属既有 B 口径；本模块 1.1.7 无新增 B 边界；无 C++98 可近似未做项 |
| **P2** | **2** | ① `construct` 1~8 元特化 `_M_lvalue_ok` 为 private 实现细节，补 C++98 与 C++14 双档负向锁定访问控制边界（A 类访问控制，不承诺公开接口）；② 契约同步（概览计数、§3 7→9 条、§8 清单、新增 §9）与本报告 |
| **C 类（明确不提供）** | **0 新增** | 沿用既有 C 类口径，1.1.7 无新增 |

- **范围对照**：`接口属性审查范围.md` §4.2 variadic 行「无 virtual/override/final 代码」；`docs/1.1.7计划书.md` variadic 行 1.1.7 工作为「契约/门禁/审计；报告」，定级 N/A。本次只读审计确认无 P0，工作集中在契约/负向/门禁与 1.1.6 回归不倒退验证。
- **验证概览**：见上表「结果」与 §5。

## 1. 审计口径与范围

### 1.1 P 级与判定口径（1.1.7）

- **P0**：公开接口或常用实例化出现硬编译错误/静默行为差异、C++14 模式下 `override`/`final` 语义与标准不符、虚析构/多态删除错误、访问控制越界等必须修复项。
- **P1**：非硬错误但语义/契约不完整；**P1-B**：受 C++98 语言限制以近似或 B 类边界收口。
- **P2**：契约/测试/文档同步与证据补强；不改变库行为。
- 语言基线：本模块为 C++98 扩展（`cxx14::typelist` / `cxx14::variadic::construct` / 元数宏族），C++14 模式仅改变 T0 宏展开与可用语言特性；对拍仅用标准强制且各实现一致的可观察语义。

### 1.2 检查面与结构扫描

- 关键字/语法面：`virtual`、`override`（含 `CXX14_DETAIL_OVERRIDE`）、`final`（含 `CXX14_DETAIL_FINAL`）、`CXX14_DETAIL_IS_FINAL`、用户声明析构 `~X(`、继承基类列表。
- 接口面：`construct` 0~8 元特化与主模板、`typelist`（`tuple_size`/`tuple_element`/`contains`/`index_of`/`push_front`/`push_back`/`concat`）、`arity`/`value_type`/`typelist_type`/`paramN`/`lparamN`/`apply`/`in_place`、元数宏族、`tag<X>` 目标透传。
- 访问控制：`public`/`private` 段分布、内部实现 `detail`、`_M_lvalue_ok` 可达性。
- 多态/析构：是否存在虚函数/虚析构、是否可被 `delete` 删除、`construct` 是否管理生命周期。
- 共享基建：T0 `override_spec.hpp` 宏经聚合头可见性与本模块使用计数；`-Wsuggest-override` 探针（variadic-only 与伞头）。

### 1.3 审计证据（文件:行）

| 检查项 | 证据 | 结论 |
|---|---|---|
| `virtual` / `override` / `final` 关键字 | `grep -rnE "virtual\|override\|final" include/cxx14/variadic/` → **0 行** | 无虚函数/覆盖/final 站点 |
| T0 宏使用 | `grep -rnE "CXX14_DETAIL_(OVERRIDE\|FINAL\|IS_FINAL)" include/cxx14/variadic/` → **0 行** | 未使用；仅经 include 链传递可见 |
| 用户声明析构 | `grep -rnE "~[A-Za-z_][A-Za-z0-9_]*\s*\(" include/cxx14/variadic/` → **0 行** | 无析构声明/虚析构 |
| 继承面（仅 9 处，均非多态） | `include/cxx14/variadic/typelist.hpp:108` `tuple_size<const TL> : public tuple_size<TL>`、`:113` volatile、`:118` const volatile；`:189`/`:194`/`:199` `contains<...> : public contains<TL, T>`；`:253`/`:258`/`:263` `index_of<...> : public index_of<TL, T>` | 公开继承 `typelist.hpp` 内部非多态 trait（无虚函数/无虚析构），不构成多态层次 |
| 公开类型面非多态 | 新增测试 `static_assert` 以 `std::is_polymorphic`/`std::has_virtual_destructor`/`std::is_final`/`std::is_base_of` 校验 `construct` 各特化、`null_type`、`typelist`、`tuple_size`/`tuple_element`/`contains`/`index_of`、cv 转发特化 | 全部非多态、无虚析构、非 final；cv 转发特化公开继承 |
| 访问控制 | `include/cxx14/variadic/variadic.hpp` 1~8 元特化的 `private:` 段（`_M_lvalue_ok`，`variadic.hpp:327/389/454/523/597/673/752/835` 附近的 private 段）；公开面仅 `paramN`/`lparamN`/`apply`/`in_place`/`arity`/`value_type`/`typelist_type`；0 元特化与 `typelist` 全 `public` | `_M_lvalue_ok` 外部不可访问（负向双档锁定） |
| 构造/析构语义 | `construct` 只执行 `new T(args...)` 或 placement new（`in_place` 返回 `T*`），不继承 T、不做 EBO、不持有/销毁对象；`variadic.hpp:65-66` 仅前向声明 `tag` | final 目标、多态 final 派生目标、数组/引用/`tag` 目标均成立；生命周期由调用方负责 |
| T0 宏可见性 | `<cxx14/variadic/variadic.hpp>` → `typelist.hpp` → `type_traits.hpp` → `platform.hpp` → `override_spec.hpp`；探针 `struct X CXX14_DETAIL_FINAL` 在 C++98/C++14 两档编译通过 | T0 宏可见；variadic 头自身 0 使用 |
| `-Wsuggest-override` | variadic-only TU（含 `CXX14_DETAIL_FINAL` 目标）g++/clang++ × C++98/C++14 → **0 告警 0 error**；C++14 伞头 `#include <cxx14/cxx14.hpp>` → **0 告警**（两编译器）；sanity 探针（缺 `override`）→ **1 告警**证明旗标有效 | variadic 不产生缺 `override` 建议；C++98 伞头因其他模块 `CXX14_DETAIL_OVERRIDE` 展开为空会产生 `-Wsuggest-override` 建议（该旗标仅作探针、不在严格档；非 variadic 问题） |
| GCC 6.4 对照 | variadic 为 C++98 扩展，GCC 6.4/libstdc++ 无对应模块，无对拍基线；1.1.6 既有 B 边界与报告 `docs/验证/1.1.6/variadic.md` 保持 | 无新增差异项 |

## 2. 新增/修改文件清单

| 文件 | 变更 | 说明 |
|---|---|---|
| `tests/cxx14/variadic/variadic_cxx14_final_test.cpp` | 新增（509 行） | 4 TEST / 62 处 `static_assert` / 46 `EXPECT_*` + 15 `ASSERT_*` / 20 条契约标记；final 目标、final 多态派生目标、0~8 元目标矩阵、`typelist` cv 转发与公开继承面、公开访问面、`tag` 透传 |
| `tests/negative/variadic/neg_variadic_private_lvalue_detector.cpp` | 新增（27 行） | C++98 档：外部引用 `_M_lvalue_ok<int>::value` 必须编译失败 |
| `tests/negative/variadic/neg_variadic_private_lvalue_detector_cxx14.cpp` | 新增（27 行） | C++14 档（`// NEG-STD: c++14`）：同语义双档锁定 |
| `docs/test-contract/variadic.md` | 修改 | 概览测试目录（cxx14 2→3 TU / 4→8 TEST；负向 7→9）、完成状态 1.1.7 段、§3 标题 7→9 与新增第 8/9 行、运行器行 9/9、§8 更新与 1.1.7 验收项、新增 `## 9. 1.1.7 接口属性族复核（task-181）`（9.1 结论/9.2 证据/9.3 测试与验证/9.4 残余风险） |
| `docs/验证/1.1.7/variadic.md` | 新增 | 本报告 |

**未改**：`include/cxx14/variadic/**`、`include/cxx14/detail/platform/**`、`tests/CMakeLists.txt`、根文档、tools、版本号、其他模块文件；未 commit / 未切分支 / 未建 worktree。

## 3. 负向测试（新增 2 条，A 类访问控制）

| # | 被拒绝用法 | 文件 | NEG-EXPECT | NEG-STD |
|---|---|---|---|---|
| 8 | 外部访问 `construct` 1~8 元特化私有左值族判定器 `_M_lvalue_ok` | `neg_variadic_private_lvalue_detector.cpp` | `is private\|private member\|within this context\|cannot access` | 默认（C++98） |
| 9 | 同上 | `neg_variadic_private_lvalue_detector_cxx14.cpp` | 同上 | `c++14` |

- 格式：`// NEG-STD` 在 `// NEG-EXPECT` 前、include 前；`// NEG-LINE` 位于访问 `_M_lvalue_ok<int>::value` 的同一行；不引用 `CXX14_DETAIL_*` / `cxx14::detail::`；`NEG-EXPECT` 措辞无关（g++ 报 `is private within this context`，clang++ 报 `is a private member of`，两者命中）。
- 实测：`python3 tools/run_negative_tests.py --repo . --module variadic --cxx g++ --cxxflags="-Wall -Wextra"` → `总计 9 项：PASS 9`；`--cxx clang++` 同 `9/9 PASS`。

## 4. 测试设计与对拍口径

### 4.1 新增正测试 `variadic_cxx14_final_test.cpp`

| TEST | 覆盖 |
|---|---|
| `VariadicFinal.FinalAndPolymorphicTargets` | `FinalValue`/`FinalEight`（final 值目标 1 元 / 8 元）、`FinalArray`（`A[N]`）、`FinalRef`（`A&`）、`FinalTagTarget`（`tag<X>` 透传）、`PolyBase` + `PolyDerived final`：`construct::apply` 返回 `PolyBase*`，经基类虚派发、`delete` 虚析构计数、`construct::in_place` 到 `alignas` 缓冲并显式 `b2->~PolyBase()` 计数 |
| `VariadicFinal.FinalTargetsArityMatrix` | final 目标在 0~8 元 `apply`/`in_place`、右值族与左值族、`A&`/`A[N]`/`tag<X>` 下均可用；类型不变式 `is_same<decltype(...), T*>`；多 `construct` 实例化并存 |
| `VariadicFinal.TypelistCvForwardingNonPolymorphic` | cv 转发：`tuple_size`/`contains`/`index_of` 对 `const`/`volatile`/`const volatile` 值正确、返回类型幂等；`std::is_base_of` 验证 cv 特化公开继承；`tuple_element` cv 并集与幂等；trait 非多态/无虚析构/非 final |
| `VariadicFinal.PublicAccessSurface` | `construct` 元信息（`arity`/`value_type`/`typelist_type`/`param1`/`lparam1`）、`push_front`/`push_back`/`concat` 结果类型、`param1` 公开可用 |

对拍口径：只断言标准强制且各实现一致的可观察语义（`std::is_final`/`std::is_polymorphic`/`std::has_virtual_destructor`/`std::is_base_of` 等标准 trait 值、虚派发目标、析构计数、对象取值）；不写宿主 std 实现定义差异断言，不引用内部名，只经公开聚合头 `<cxx14/variadic/variadic.hpp>`（`tag` 形态另含 `<cxx14/move/move.hpp>`）。`final` 多态目标由 `PolyDerived final : PolyBase`（基类 `virtual ~PolyBase` + `virtual int kind()`，派生类 `override`）表达；不在 `final` 类内部再写 `virtual` 成员（避免 clang `-Wunnecessary-virtual-specifier`，也符合「final 类内无需再写 virtual」的常规写法）。

### 4.2 既有回归

- `tests/cxx14/variadic/variadic_cxx14_constexpr_auto_test.cpp`：3/3 PASS（g++ / clang++，严格档）。
- `tests/cxx14/variadic/variadic_cxx14_noexcept_test.cpp`：1/1 PASS（g++ / clang++，严格档）。
- `tests/unit/variadic/` 14 TU / 79 TEST：g++ 与 clang++ `-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors` 全 PASS（gtest 以 `-isystem` 引入避免 `-Wvariadic-macros` 干扰；gtest98 对象自建：`/tmp/cxx14-117-worker3/gtest98-gcc`、`gtest98-clang`）。

## 5. 真实轻量验证（2026-12-21，worker-3 独立路径 `/tmp/cxx14-117-worker3`）

| 验证项 | 命令（要点） | 真实结果 |
|---|---|---|
| 新 cxx14 测试（g++） | `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Ithird_party/googletest/include tests/cxx14/variadic/variadic_cxx14_final_test.cpp gtest-all.o gtest_main.o -lpthread` → 运行 | **4/4 PASS**，编译 0 警告 |
| 新 cxx14 测试（clang++） | 同上换 `clang++` + `gtest-clang` 对象 | **4/4 PASS**，编译 0 警告 |
| 既有 cxx14 回归 | `variadic_cxx14_constexpr_auto_test.cpp`、`variadic_cxx14_noexcept_test.cpp`（两编译器） | **3/3 + 1/1 PASS**（各两编译器） |
| 负向 g++ | `python3 tools/run_negative_tests.py --repo . --module variadic --cxx g++ --cxxflags="-Wall -Wextra"` | **9/9 PASS** |
| 负向 clang++ | 同上 `--cxx clang++` | **9/9 PASS** |
| unit C++98 g++ | g++ `-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests -isystem third_party/googletest/include` × 14 TU | **14 TU / 79 TEST PASS** |
| unit C++98 clang++ | 同上换 `clang++` | **14 TU / 79 TEST PASS** |
| 多标准聚合头 TU | `#include <cxx14/variadic/variadic.hpp>` + `construct::apply` 运行；g++/clang++ × c++98/11/14，严格档 | **6/6 OK**（编译+运行） |
| `-Wsuggest-override` 探针 | variadic-only TU（`CXX14_DETAIL_FINAL` 目标）× g++/clang++ × c++98/14；C++14 伞头；sanity 探针 | variadic-only **4/4 0 告警**；C++14 伞头 **0 告警** 两编译器；sanity **1 告警** |
| 纯度门禁 | `python3 tools/test_purity.py --repo . --module variadic --gate` | **16/16 PASS** |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module variadic` | **5/5 PASS**；A/B 行 32；标记 **169 个 / 16 文件** |
| 包含粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（1261 条 include，21 允许头，0 细粒度/detail，0 detail 测试目录） |
| 布局守卫 | `python3 tools/check_layout.py --repo .` | PASS（161 头文件，两级公开面完整） |
| 许可头 | `python3 tools/check_license_headers.py --repo .` | `total=977 derived=68 self=909 bad=0` |
| 层叠守卫 | `python3 tools/layer_guard.py --repo . --gate` | PASS（161 头，违规 0，悬空 0） |
| 平台守卫 | `python3 tools/platform_guard.py --repo . --gate` | **10/10 PASS** |
| 空白检查 | `git diff --check -- include/cxx14/variadic tests/cxx14/variadic tests/negative/variadic docs/test-contract/variadic.md` | rc=0 |
| 未执行 | 全量 `build-1.1.7`/ctest、三机矩阵、覆盖率报告、GCC 4.4.7/Clang 3.4 等老编译器 | 由 lead 最终轮统一执行；本报告不声称已执行 |

## 6. 跨模块登记与残余风险

- **跨模块**：`variadic` 无 P0/P1，未改共享平台头；T0 `override_spec.hpp`（`CXX14_DETAIL_OVERRIDE/FINAL/IS_FINAL`）已由 lead/umbrella-version 提供并经 `platform.hpp` 传递可见，variadic 头 0 使用，无需其他模块配合。无需 lead 处理的共享改动。
- **对拍基线**：variadic 为 C++98 扩展、GCC 6.4 无对应模块，1.1.7 无 GCC 6.4 差分可做；C++14 只对拍标准 trait/语言语义，不做宿主 std 实现细节断言。
- **残余风险**：
  1. 本机仅 g++ 15.2 / clang++ 22.1；GCC 4.4.7、Clang 3.4 等老编译器由三机矩阵复核（本模块 1.1.7 未改库头，风险等同于 1.1.6）。
  2. `_M_lvalue_ok` 私有访问的编译器诊断措辞不同，已用措辞无关 `NEG-EXPECT` 正则锁定，且双档（C++98/C++14）覆盖。
  3. `construct` 不管理目标生命周期：多态目标删除要求目标析构为 virtual，测试已按调用方正确用法验证（`delete` 经基类指针 / 显式虚析构）；错误用法不属于接口承诺。
  4. `-Wsuggest-override` 在 C++98 模式对伞头会产生其他模块（1.1.7 使用 `CXX14_DETAIL_OVERRIDE` 的类）的建议告警，因 C++98 无该关键字；该旗标只作探针、不在严格档，variadic-only 在 C++98 亦 0 告警。
  5. 未跑全量 ctest 与覆盖率；1.1.6 报告中的既有 B 边界（`apply`/`in_place` 含 `new` 不可 constexpr、`tuple_size<null_type>::value` 不可 odr-use、空类型/对齐等）原样保持。

## 7. 结论

1.1.7 virtual/override/final 审查对 `variadic` 模块结论为 **P0=0、P1=0、P1-B=0、B 新增 0、C 新增 0、P2=2（均已闭环）**：模块本身无多态面与关键字站点，`construct` 构造语义对 final/多态目标天然成立，唯一继承面为非多态 cv 转发 trait；新增 final/多态目标正向测试（4 TEST）、私有访问控制双档负向（2 条）并完成契约与报告同步。库实现头未改动，1.1.6 行为不回退；真实轻量验证与静态门禁全部通过，残余风险已登记。
