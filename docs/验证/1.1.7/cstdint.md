# cstdint 模块 1.1.7 审查报告（virtual/override/final）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.7（`virtual` / `override` / `final` 及异常类层次、访问控制、`CXX14_DETAIL_OVERRIDE/FINAL/IS_FINAL`） |
| 模块 | cstdint（公开头 `include/cxx14/cstdint.hpp` 100 行；内部实现 `include/cxx14/detail/platform/compiler/stdint.hpp` 98 行、`stdint_limits.hpp` 439 行；三头共 637 行；**库文件 0 改动**） |
| 任务 | `task-176`（owner worker-1，1.1.7 审查线程池；顺序 task-166 type_traits → task-176 cstdint → task-179 typeindex） |
| 分支 / 基线提交 | `ver117/integration` @ `e282d19b5fba33c2fce4a8ba4a09daaf740e40f1`（只读基线；未 commit / 未切分支 / 未建 worktree） |
| 审查日期 | 2026-12-21 |
| 结论 | **P0 = 0（结构性：公开面仅 28 个整型别名 + 55 个宏，无类/函数/成员/构造函数/析构函数/虚函数/虚析构/基类 → 无 override/final 站点、无内部 final 候选、无访问控制/异常规范站点）**；P1 = 0；P2 = 2（新增 C++14 正/负向证据测试；契约计数同步登记，见 §6）；B 类 5 项、C 类 2 项登记 |
| 测试 | 新增 `tests/cxx14/cstdint/cstdint_cxx14_virtual_final_test.cpp`（449 行 / 4 TEST / 120 处 `static_assert` 文本（119 可执行断言 + 1 处注释）/ 114 `EXPECT_*`）与 `tests/negative/cstdint/neg_cstdint_int32_t_not_polymorphic.cpp`（25 行，`NEG-STD: c++14`）；既有 cxx14 3 TU / 10 TEST、unit 5 测试 TU / 21 TEST 均未改动并重跑通过；cstdint 无独立负向文件（本轮新建 `tests/negative/cstdint/` 目录） |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）：新 TU 4/4 PASS（两编译器严格档 0 告警）；既有 cxx14 cstdint 3 TU 10/10 PASS（两编译器严格档 0 告警）；unit 5 目标 21/21 PASS；独立 CMake 构建 `ctest -R cstdint` **9/9 PASS**；负向 cstdint 1/1 PASS（两编译器）；C++98/C++14 `-Wsuggest-override` 探针 4 组 rc=0 0 告警；门禁 purity 16/16、includes PASS、license bad=0、layer/platform PASS、contract refs 全量 23/23 与 cxx14 5/5；`git diff --check` rc=0、库三头 `git diff` 为空 |
| 文件清单 | 新增 2 个测试文件 + 本报告；**未改** `include/cxx14/cstdint.hpp`、`include/cxx14/detail/platform/compiler/stdint.hpp`、`include/cxx14/detail/platform/compiler/stdint_limits.hpp` 及任何共享平台/根文档/CMake/tools/version |
| 独立构建/验证目录 | `/tmp/cxx14-117-worker1`（`w1/` 存探针与门禁日志；gtest 静态库 `tests/libcxx14_gtest.a`、`tests/libcxx14_gtest_main.a`；独立 CMake 构建 `cmake/`；未使用共享 `build-1.1.6`，未与其它 worker 并发跑全量构建） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 结构性 N/A：cstdint 公开面 0 个多态类、0 个用户声明函数/成员/析构、0 处虚函数/纯虚/override/final 站点；三头中 `virtual`/`override`/`final`/`noexcept`/`throw`/`class`/`struct`/`template` 等关键字出现次数全为 0；修复 0 行 |
| **P1 / P1-B** | **0** | 无 C++98 可近似未做项；B 类边界登记见 §5 |
| **P2** | **2** | ①新增 C++14 无多态类证据正/负向测试；②契约计数同步（`docs/test-contract/cxx14.md` 非本任务写域，登记并交接 lead/owner，§6） |
| **B 类边界** | 5 项 | B1 C++98/C++11 无 `override`/`final` 关键字且本模块 0 引用 T0 宏/`__is_final`；B2 定宽整型别名按标准是标量类型，非类/非多态/非 final（无实现选择，已用 `is_final`/`is_polymorphic` 对拍锁定）；B3 `dynamic_cast` 源类型非多态的报错措辞随编译器（负向正则用语义并集吸收）；B4 limits 宏宿主类型差异（沿用 1.1.6 B4：只锁值/整数常量表达式，不锁类型身份）；B5 1.1.6 既有 B1/B2/B3 宿主/标准档边界（WCHAR/SIG_ATOMIC 不提供、C++98 移动即拷贝、auto/decltype 仅 C++14 测试侧） |
| **C 类（明确不提供）** | 2 项 | `is_final` 维持 C 类不提供（归属 type_traits，由 `tests/negative/type_traits/neg_is_final_not_provided.cpp` 与范围 §4.4 锁定）；`WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX` 不提供（1.1.6 B1 既有） |

- **P0 = 0 判定依据**（范围 §4.3）：逐项核对公开多态类虚析构/异常规范、纯虚未实现、覆盖签名/返回型/异常规范、`override` 未生效、`CXX14_DETAIL_OVERRIDE/FINAL` 在 C++14 被清空或破坏 C++98、用户 `final` 类型触发库头硬错误——cstdint 仅 28 个标量整型 typedef（`using detail::T` → `typedef ::T`）与 55 个宏，全部审计项均“不适用/无站点”，反向证据见 §2/§3。
- **范围对照**：`接口属性审查范围.md` §4.2 的 6 个公开多态类（functional/error/concurrency）、6 个内部 final 候选（smart_ptr/future）、4 个 C 组真实 P0（tuple/hashtable/allocate_shared/throw_with_nested）均不在 cstdint；`-Wsuggest-override` cstdint 0 条；`CXX14_DETAIL_OVERRIDE`/`FINAL`/`IS_FINAL` 与 `__is_final` 在三头 0 引用。
- **1.1.6 语义保持**：三头 0 改动（`git diff` 为空）；1.1.6 的 constexpr/auto/返回类型与 B1–B4 结论（P0=0、3 TU / 10 TEST、B4 limits 宏类型口径）原样保持；未给无声明可标的 cstdint 误加 `constexpr`/`noexcept`/T0 宏。

## 1. 范围、口径与基线

- 依据：`接口属性审查范围.md` §4（v1.1.7 版：§4.2 模块映射表、§4.3 P0/P1/B/P2、§4.4 内部类 final 候选与 `__is_final`、§4.5 任务编号）、`docs/1.1.7计划书.md`（cstdint 任务行，`:95`：无 virtual/override/final 代码，契约/门禁/审计 + 报告，N/A，0.25）、`docs/铁面测试规范.md`、`tests/cxx14/README.md`、`docs/test-contract/cxx14.md`（cstdint 契约并入该文件，行 18）、`docs/验证/1.1.6/cstdint.md`（1.1.6 基线）。
- 审查口径：**P0** = 公开多态类虚析构缺失/异常规范错误、纯虚未实现、覆盖签名/返回型/异常规范错误、`override` 未生效、`CXX14_DETAIL_OVERRIDE/FINAL` 在 C++14 被清空或破坏 C++98/严格档、用户 `final` 类型触发库头硬错误、C++98/严格档回归；**P1** = C++98 可近似但本轮未做；**B** = C++98/平台载体边界，不写 A；**P2** = 测试/契约/文档；**C** = 明确不提供。
- 基线环境：Ubuntu 26.04.1 LTS x86_64；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2 (1ubuntu1)`；严格档统一 `-O2 -Wall -Wextra -Werror -pedantic-errors`（C++98 unit 用 `-std=c++98`，C++14 TU 用 `-std=c++14`，附加 `-Wsuggest-override` 探针）。GCC 6.4 仅作仓库源码对照（`third_party/gcc-6.4/`），未实机运行。
- T0/T1 依赖（lead 已完成 task-161/162，本任务只读引用，不改共享平台头）：
  - `include/cxx14/detail/platform/compiler/override_spec.hpp`：`CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL`（C++14+ 展开，C++98/C++11 空）、`CXX14_DETAIL_IS_FINAL(_Tp)`（GCC<4.7 回退 0）；由 `platform.hpp:51` include。**cstdint 三头不使用该头/宏**，故 T0 宏行为变化对 cstdint 无影响。
  - `tools/run_negative_tests.py`：支持 `NEG-STD: c++14`（本任务新增负向使用）。
- 1.1.6 基线事实（未改，摘录）：公开面 83 项 = 28 别名 + 45 limits 宏 + 10 `*_C` 宏；三头结构扫描 `constexpr`/`auto`/`decltype`/`class`/`struct`/`template`/`virtual` 等全 0；`cstdint.hpp:61-96` 为 28 条 `using detail::T`；`stdint.hpp:62-93` 为 28 条 `typedef ::T T`；`stdint_limits.hpp:39` `# pragma GCC system_header`（仅 GNU/Clang 后端，K9 白名单既有项）；B4 口径：limits 宏只锁值/整数常量表达式/整型且宽度不超过提升型，不锁宿主宏类型身份。

## 2. 审计：公开多态类 / 内部类 / override / final / 虚析构 / 访问控制 / 异常规范

### 2.1 方法与原始证据

1. 三头全文 grep（`include/cxx14/cstdint.hpp`、`include/cxx14/detail/platform/compiler/stdint.hpp`、`stdint_limits.hpp`，`grep -rEn "\b<pat>"` 行计数）：
   - `virtual` = 0、`override` = 0、`final` = 0、`noexcept` = 0、`throw` = 0；
   - `class ` = 0、`struct ` = 0、`union ` = 0、`enum ` = 0、`template` = 0、`operator` = 0、`explicit` = 0；
   - `private` = 0、`protected` = 0、`public` = 0；
   - `constexpr` = 0、`auto` = 0、`decltype` = 0；
   - `is_final` = 0、`CXX14_DETAIL_OVERRIDE` = 0、`CXX14_DETAIL_FINAL` = 0、`CXX14_DETAIL_IS_FINAL` = 0、`__is_final` = 0（`grep -nE 'is_final|OVERRIDE|FINAL|__is_final'` 0 命中）。
2. 公开面清单：28 个标量整型别名（exact 8、least 8、fast 8、intptr/uintptr 2、intmax/uintmax 2）+ 55 个宏（45 limits + 10 `*_C`）。**0 个类/结构/联合/枚举/模板/用户声明函数/成员/运算符**；全部别名经 `using detail::T` → `typedef ::T T` 转发宿主 `<stdint.h>` typedef，宏为预处理器常量。**无 class/多态/继承体系/继承基类**。
3. `-Wsuggest-override` 探针（`/tmp/cxx14-117-worker1/w1/probe_cstdint.cpp`：仅 `#include <cxx14/cstdint.hpp>` + 使用 `cxx14::int32_t`）：`g++`/`clang++` × `-std=c++98`/`-std=c++14` 加严格档与 `-Wsuggest-override` 4 组均 **rc=0、0 告警**；新 C++14 测试 TU 也以 `-Wsuggest-override -Werror` 编译 0 告警（§7）。
4. 类型特征证据（C++14 标准模式，`std::` 为 oracle，见新 TU `:53-128`）：28 个别名逐项 `is_same<Cx, Std>`、符号性/宽度一致；`is_polymorphic`/`has_virtual_destructor`/`is_abstract`/`is_final` 与 `std::` 对拍为 false；`!is_class`/`!is_union`/`!is_enum`/`!is_function`/`!is_reference`/`!is_pointer`；`is_integral`/`is_arithmetic`/`is_scalar`/`is_literal_type`/`is_trivially_*`/`is_nothrow_*` 成立；`noexcept(T())`/`noexcept(T(static_cast<T>(0)))`/`noexcept(T()+T())` 成立。
5. 负向证据（C++14）：`dynamic_cast` 源类型必须为多态类型（`[expr.dynamic.cast]`）——从 `cxx14::int32_t *` 到 `void *` 的 `dynamic_cast` 必须编译失败。新负向 `neg_cstdint_int32_t_not_polymorphic.cpp` 实测：g++ `error: cannot 'dynamic_cast' '& value' ... (source is not a pointer to class)`、clang++ `error: 'int' is not a class type`；`NEG-EXPECT: not a pointer to class|not a class type|not polymorphic` 两编译器均命中（`run_negative_tests.py --module cstdint` 各 PASS）。
6. 访问控制证据：三头 0 个 `private`/`protected`/`public` 访问说明符、0 个类、0 个 friend；28 别名与 55 宏均为命名空间/预处理器公开面，不存在成员访问级别；`alias_parity`/`alias_audit` 模板在测试 TU 仅实例化公开别名。
7. 异常规范证据：三头 0 个用户声明函数/成员函数/构造/析构/运算符 → 无 C++98 `throw()` 与 C++11 `noexcept` 混用/覆盖站点；`noexcept(...)` 断言只作用于语言内建标量表达式（语言保证，不涉及库声明）；宏展开为整数常量，无异常规范。
8. C++98 严格档回归证据：三头 0 改动；`g++/clang++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override` 编译并运行 `include <cxx14/cstdint.hpp>` 探针 2 组 rc=0（0 告警）；C++98 unit 5 目标 21/21 PASS（§7）。

### 2.2 逐项结论

| # | 审计项 | cstdint 现状 | 结论 |
|---|---|---|---|
| 1 | 公开多态类虚析构/异常规范（error/concurrency/functional 唯一 P0 面） | **0 个公开多态类**；公开面仅标量别名与宏，无任何类类型 | 无 P0（不适用） |
| 2 | 纯虚函数未实现 / 可实现却抽象 | 0 个虚函数/纯虚；别名 `is_abstract`/`is_polymorphic` 与 std 对拍 false | 无 P0（不适用） |
| 3 | 公开虚函数覆盖签名/返回型/异常规范 | 0 个虚函数、0 处 override | 无 P1/P0（不适用） |
| 4 | 内部类 `final` 标定（smart_ptr/future 范围 §4.4） | **0 个内部类/0 个 final 候选**；三头无类定义 | 无写域冲突/无跨模块依赖 |
| 5 | 用户 `final` 类型触发库头硬错误（EBO/派生包装） | 三头无模板/无继承/无 EBO/无派生包装；不派生任何无关用户类型 | 无 P0（不适用） |
| 6 | `CXX14_DETAIL_OVERRIDE/FINAL` C++14 清空/破坏 C++98 | 三头 0 引用 T0 宏（含 `CXX14_DETAIL_IS_FINAL`/`__is_final` 0 引用） | 无 P0（不适用） |
| 7 | `CXX14_DETAIL_IS_FINAL` / `__is_final` 入口 | 三头 0 引用；`is_final` 标准对非类恒为 false，新 TU 锁定 | 无依赖、无共享改动 |
| 8 | 访问控制（public/protected/private、friend、公有继承） | 无类/无成员/无继承；28 别名 + 55 宏均为公开面 | 无问题 |
| 9 | C++98 `throw()` vs C++11 `noexcept` | 无用户声明函数/无异常规范站点 | 无 P0/P1 |
| 10 | `-Wsuggest-override` | cstdint 0 条（4 组探针 + 新 TU 严格档 0 告警） | 报告登记 0 |
| 11 | 负向面（C 类 `is_final` 不提供、`dynamic_cast` 非多态） | 新增 1 条 `tests/negative/cstdint/` 负向（C++14）；type_traits 的 `neg_is_final_not_provided.cpp` 既有未改 | C 类保持 + 新增证据 |
| 12 | C++98/严格档回归 | 库 0 改动；C++98 探针 2/2 rc=0、unit 5 目标 21/21 PASS | 无回归 |
| 13 | 1.1.6 语义保持 | constexpr/auto/返回类型、B4 宏类型口径、宏值/常量表达式结论未动；既有 cxx14 10/10 PASS | 无回归 |

## 3. P0 判定与修复

- **P0 = 0；库文件 0 改动**（`git diff --stat -- include/cxx14/cstdint.hpp include/cxx14/detail/platform/compiler/stdint.hpp include/cxx14/detail/platform/compiler/stdint_limits.hpp` 为空；`git status --short` 对三头为空）。逐项理由：
  1. **公开多态类/虚析构/纯虚/覆盖**：C++14 [cstdint.syn] 只规定 28 个整型 typedef 与宏；三头实际实现也只是 `using`/`typedef` 转发与宏，0 个类/函数/成员。新 TU 以 `is_polymorphic`/`has_virtual_destructor`/`is_abstract`/`is_final` 与 `std::` 对拍 false，负向以 `dynamic_cast` 编译失败固化“无多态类型”，反向覆盖“误把别名实现成多态类”的回归。
  2. **用户 final 类型库头硬错误**：范围 §4.3 四条落点为 tuple EBO、hashtable EBO、allocate_shared final allocator、throw_with_nested final 包装；cstdint 无类/无模板/无继承/无 EBO/无派生包装，不命中。
  3. **T0 宏错误**：`CXX14_DETAIL_OVERRIDE/FINAL/IS_FINAL` 与 `__is_final` 在三头 0 引用；C++98 严格档探针 rc=0、C++14 严格档新 TU 4/4 PASS，T0 宏行为不影响本模块。
  4. **C++98/严格档回归**：库 0 改动；C++98 探针 2/2 rc=0、C++98 unit 5 目标 21/21 PASS；C++14 既有 10/10 + 新增 4/4 PASS（两编译器严格档 0 告警）。
- 反向验证（真实执行）：`git diff` 空；若别名实现被误改为带虚函数的类，`std::is_polymorphic`/`!is_class` 等 `static_assert` 将失败且负向 `dynamic_cast` 不再编译失败（NEG-EXPECT 不命中）；若 `is_final` 对别名误报 true，`!is_final` 逐项断言失败；若宏被误改为类类型，`!is_class<decltype(MACRO)>` 断言失败。
- 排除项：1.1.6 的 P2-1/P2-2 与 B4 跨主机口径属既有基线（本轮未改）；`is_final` 不提供属 type_traits C 类（既有负向锁定），非 cstdint 本轮改动；`WCHAR_*`/`SIG_ATOMIC_*` 不提供为 1.1.6 B1 既有决定。

## 4. 测试变更

### 4.1 新增 `tests/cxx14/cstdint/cstdint_cxx14_virtual_final_test.cpp`（449 行 / 4 TEST / 120 处 `static_assert` 文本（119 可执行断言 + 1 处注释）/ 114 `EXPECT_*` / 1 CONTRACT 标记）

- 只 include `<cxx14/cstdint.hpp>` + 标准 oracle 头（`<cstddef>`/`<cstdint>`/`<limits>`/`<type_traits>`）+ `<gtest/gtest.h>`；`-std=c++14`；无 `#if/#ifdef`、无平台/能力分档宏、无 `tests/support`/`CXX14_*` 非公开测试宏、无 `cxx14::detail::`/`CXX14_DETAIL_*` 内部名、无 `using namespace`；不写实现定义差异断言（fast 族宽度只与 std 同型对拍、不以具体字节数硬编码）。
- 结构：
  - `:53-105` `alias_audit<T>`：单别名无多态/无类/非 final 审计模板（整型/算术/标量/字面/平凡/不抛/非类/非联合/非枚举/非多态/非抽象/无虚析构/非 final/非函数/非引用/非指针/`numeric_limits` 有特化且为整数）；`:108-128` `alias_parity<Cx, Std>`：与宿主 `std::` 同型、符号性/宽度/多态性/虚析构/抽象性/final 属性逐项对拍。
  - `:130` `// CONTRACT: cxx14:18` 锚点 + `:131-184` 28 个别名与各自 `std::` 对拍的 `alias_parity` 完整性实例化；`:186-198` 12 条 `is_final` 为 false 断言；`:200-260` limits 宏值/整数常量表达式断言；`:263-277` `*_C` 宏常量表达式与值断言。
  - 运行期 4 个 `TEST(CstdintCxx14VirtualFinal, ...)`：
    1. `ExactAndLeastAliasesAreNonPolymorphicScalars`（`:279-320`）：exact/least 宽度与值域、与 std 同型、非类/非多态/非抽象/无虚析构/非 final 复核、`INT32_MIN/MAX`/`UINT32_MAX` 运行期值。
    2. `FastPointerAndMaxAliasesAreNonPolymorphicScalars`（`:322-362`）：fast/pointer/max 宽度下界与指针宽度、与 std 同型、非类/非多态/无虚析构/非 final、`intptr_t`/`uintptr_t` 往返、`INTPTR_*`/`INTMAX_*`/`UINTMAX_*` 值。
    3. `AliasSpecialMembersAreTrivialNoexceptScalars`（`:364-401`）：12 别名 `noexcept(T())`、平凡特殊成员、拷贝/移动/赋值值语义等价。
    4. `LimitsAndConstantMacrosStayConstexprWithoutClassSurface`（`:403-447`）：`constexpr` 变量承接 limits/`*_C` 宏、`std::numeric_limits` 值对拍、`!is_class`/`!is_polymorphic`/`!is_final<decltype(MACRO)>`（宏展开为纯值）。
- 修正登记（真实发生，非弱化）：初稿 `constexpr cx::uint32_t fast32_max = UINT_FAST32_MAX;` 在 g++ 严格档报 `-Werror=overflow`（`UINT_FAST32_MAX` 为 `18446744073709551615UL`，`uint_fast32_t` 为 64 位宿主类型）；已改为 `constexpr cx::uint_fast32_t fast32_max = UINT_FAST32_MAX;`，保持“fast 族与宿主同型”口径并继续锁值与常量表达式。
- 实测：g++ 15.2.0 与 clang++ 22.1.2 严格档（`-O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override`）0 告警编译、各 **4/4 PASS**（exit 0）；独立 CMake 构建中目标 `cxx14_test_cxx14_cstdint_cstdint_cxx14_virtual_final_test` 经 GLOB 自动注册、构建并运行 PASS（未改 `tests/CMakeLists.txt`）。

### 4.2 新增 `tests/negative/cstdint/neg_cstdint_int32_t_not_polymorphic.cpp`（25 行，`NEG-STD: c++14`）

- 新建目录 `tests/negative/cstdint/`（本任务写域；按模块归置，`run_negative_tests.py --module cstdint` 可独立运行；不动 `tests/negative/cxx14/` 既有 13 条）。
- 内容：版权头 + “无多态类证据”说明 + `// NEG-STD: c++14`（`:17`）+ `// NEG-EXPECT: not a pointer to class|not a class type|not polymorphic`（`:18`）+ `#include <cxx14/cstdint.hpp>` + `cxx14::int32_t value = 0;` + `(void)dynamic_cast<void *>(&value); // NEG-LINE`（`:24`）。
- 语义：`[expr.dynamic.cast]` 要求 `dynamic_cast` 源类型为多态类型；`int32_t` 是标量非类 → 编译失败。若未来误把该别名实现为多态类（或引入多态基类），转换将合法、本应失败用例不再命中 `NEG-EXPECT`，暴露回归。
- 诊断实测与正则修正：g++ 报 `error: cannot 'dynamic_cast' '& value' (of type 'cxx14::detail::int32_t*' {aka 'int*'}) to type 'void*' (source is not a pointer to class)`；clang++ 报 `error: 'int' is not a class type`。初版 `NEG-EXPECT: not polymorphic` 两编译器均未命中（该措辞仅适用于类类型非多态情形）；按语义等价并集改为 `not a pointer to class|not a class type|not polymorphic`，不锁具体措辞/位置（B3）。
- `run_negative_tests.py --repo . --module cstdint --cxx g++/clang++ --gate` → **1/1 PASS、FAIL 0**（两编译器，`[std=c++14]`）。

### 4.3 既有测试重跑（未改动，仅回归证据）

- `tests/cxx14/cstdint/`（3 既有 TU）：g++/clang++ 严格档：`cstdint_constexpr_auto_cxx14_test.cpp` 6/6、`cstdint_cxx14_exception_spec_test.cpp` 1/1、`cstdint_macro_cxx14_test.cpp` 3/3，合计 **10/10 PASS**（两编译器，0 告警）。
- `tests/unit/cxx14/cstdint_*`（C++98 严格档）：5 个测试目标 `cstdint_const_test`（5 TEST）、`cstdint_conv_test`（7）、`cstdint_ref_test`（3）、`cstdint_special_members_test`（1）、`cstdint_test`（5，含 `cstdint_test_host_first.cpp`/`cstdint_test_lib_first.cpp` 两个 include 顺序辅助 TU）全部 PASS，合计 **21/21**。
- 独立 CMake（`/tmp/cxx14-117-worker1`，配置见 §7）：构建全部 9 个 cstdint 目标后 `ctest -R cstdint --output-on-failure` → **9/9 PASS**（5 unit + 4 cxx14，含新增 `..._cstdint_cxx14_virtual_final_test`；`cxx14_module_cstdint` 4、`cxx14_module_cxx14` 5、`cxx14_public` 9、`cxx14_std14` 4）。

### 4.4 探针与原始输出（`/tmp/cxx14-117-worker1/w1`，不入库）

- `probe_cstdint.cpp`（仅 include `<cxx14/cstdint.hpp>` 与 `cxx14::int32_t`）：`g++`/`clang++` × `c++98`/`c++14`，加 `-O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override` → 4 组均 rc=0、0 告警。
- `neg_probe`：新负向在两编译器下的原始错误行见 §4.2（探针仅用于确认负向正则，不入库）。
- 门禁日志：`/tmp/cxx14-117-worker1/w1/g_purity.txt`、`g_includes.txt`、`g_license.txt`、`g_contract.txt`、`g_contract_cxx14.txt`、`g_layer.txt`、`g_platform.txt`。

## 5. B 类边界与 C 类（登记，不改）

| 编号 | 形态 / 标准状态 | 本库处置 / 边界 | 证据 |
|---|---|---|---|
| B1（语言级，沿用 1.1.5/1.1.6） | C++98/C++11 无 `override`/`final` 关键字；`CXX14_DETAIL_OVERRIDE/FINAL` 在 C++98/C++11 为空（T0 口径） | cstdint 三头 0 引用上述关键字与 T0 宏/`__is_final`；公开头纯 C++98 可解析；C++14 专属属性语义不在 cstdint 出现 | 三头 grep（§2.1）；C++98 探针 2 组 rc=0；C++14 新 TU 4/4 |
| B2（新增登记，标准强制） | 定宽整型别名是整型/标量，按标准非类、非多态、非 final；`is_final`/`is_polymorphic`/`has_virtual_destructor` 对非类类型由标准规定为 false | 新 TU 逐项锁定 28 别名 `!is_class`/`!is_polymorphic`/`!is_abstract`/`!has_virtual_destructor`/`!is_final` 并与 `std::` 同型对拍；负向以 `dynamic_cast` 编译失败固化“无多态类型” | 新 TU `:53-128,:131-198,:279-401`；负向文件 `:24` |
| B3（新增登记） | `dynamic_cast` 源非多态的 error 措辞随编译器/版本不同（g++：`source is not a pointer to class`；clang++：`'int' is not a class type`） | 负向 `NEG-EXPECT` 用语义等价并集 `not a pointer to class|not a class type|not polymorphic`；不锁具体措辞/位置文本 | 负向文件 `:18`；run_negative 两编译器 1/1 PASS |
| B4（沿用 1.1.6 B4） | 宿主 limits 宏类型：GCC6/libstdc++ 提升型 vs MSVC 8/16 位 `i8`/`i16`/`ui8`/`ui16` 窄字面量；C11 7.20.2.1 未规定 limits 宏类型 | 新 TU limits 宏只锁值/整数常量表达式/与 `numeric_limits` 相等（不锁宿主宏类型身份）；`*_C` 宏锁常量表达式与值（不锁宏类型身份）；fast/least 别名只与 `std::` 同型对拍、不硬编码实现定义宽度 | 新 TU `:200-277,:403-447`；1.1.6 §2.2/§4 B4 |
| B5（沿用 1.1.6 B1/B2/B3） | `WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX` 属 wchar/信号原子域，C 类不承诺；C++98 无移动语义（标量移动即拷贝）；C++14 `auto`/`decltype(auto)`/尾置返回仅在 C++14 测试侧 | cstdint 不造替代实现、不新增 WCHAR/SIG_ATOMIC 宏、不给标量别名加声明；C++14 专属语法仅出现在 `-std=c++14` 单 TU 的测试面/断言中，库头保持 C++98 可解析 | 1.1.6 §4 B1–B3；三头 grep 0 声明；C++98 探针与 unit 21/21 |
| C 类 | `is_final` 公开类型特征不提供（归属 type_traits，lead 已确认 C 类）；`WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX` 不提供 | cstdint 不导出 `is_final`；`is_final` 不提供由 `tests/negative/type_traits/neg_is_final_not_provided.cpp` 与范围 §4.4 锁定；cstdint 别名按标准 `is_final` 恒 false 由新 TU 锁定 | 三头 grep；新 TU `:186-198`；范围 §4.4/§4.5 |

## 6. P1 / P2 与文档交接

- **P1 = 0**：无 C++98 可近似但本轮未做的属性面项。
- **P2-1（已完成）新增 C++14 正/负向证据测试**：§4.1、§4.2；仅扩展测试，不引入任何库头/平台宏依赖；`tests/cxx14/cstdint/` 由 3 TU / 10 TEST → **4 TU / 14 TEST**；`tests/negative/cstdint/` 由不存在 → **1 条**（新建模块目录，不动 `tests/negative/cxx14/` 的 13 条）。
- **P2-2（写域外，登记交接）契约计数同步**：cstdint 无独立契约文件（`docs/test-contract/cstdint.md` 不存在；`check_contract_refs.py --module cstdint` 报未知模块），cstdint 契约并入 `docs/test-contract/cxx14.md`（行 18，`cxx14.md:56`），该文件不在 task-176 写域（写域仅 `docs/test-contract/cstdint.md`），本任务**未修改**。合并后需同步的陈旧点（以当前树实测为准）：
  - `docs/test-contract/cxx14.md:13`：`tests/cxx14/` 自有目录口径由 `cxx14 2 TU / 7 TEST、cstdint 3 TU / 10 TEST、cstddef 3 TU / 13 TEST`（8 TU / 30 TEST）→ **`cstdint 4 TU / 14 TEST`，合计 9 TU / 34 TEST**；
  - 同文件 `:13` 的 `tests/negative/cxx14/`（13 条）与全量 `tests/cxx14/` TU 计数（89 TU = 76 + 13）当前仍成立：本任务新增的 1 条负向在**新目录 `tests/negative/cstdint/`**（未计入 cxx14 目录 13 条；模块级统计如按目录汇总需 +1）；全量 `tests/cxx14/` 89 TU 已包含本任务新 TU（新 TU 创建于 19:35，cxx14.md 19:36 快照已计入）；
  - 同文件 `:56`（行 18 证据列）：现列 3 个 cstdint 既有 C++14 TEST 名，可选补列新用例 `cxx14/cstdint/cstdint_cxx14_virtual_final_test.cpp:TEST(CstdintCxx14VirtualFinal, ExactAndLeastAliasesAreNonPolymorphicScalars)` 等 4 个 TEST；A/B 契约行与 `// CONTRACT: cxx14:18` 锚点无需改动（本任务新增 1 个合法标记，`check_contract_refs --module cxx14` 实测 122 标记/29 文件、5 项 FAIL 0）。
  - 建议由 lead 转交 `cxx14.md` 当前 owner（umbrella-version worker）在集成时统一刷新；本报告已写清差量。
- **P2-3（已完成，沿历史）** `docs/验证/1.1.6/cstdint.md` 为历史快照不回改；1.1.6 的 B1–B4 与 3 TU / 10 TEST 结论继续有效。
- **P2-4** 本报告 `docs/验证/1.1.7/cstdint.md`。

## 7. 验证与证据（真实执行）

- 环境：`Ubuntu 26.04.1 LTS` x86_64；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`；`Ubuntu clang version 22.1.2 (1ubuntu1)`；分支 `ver117/integration`（HEAD `e282d19b5fba33c2fce4a8ba4a09daaf740e40f1`）；独立目录 `/tmp/cxx14-117-worker1`（gtest 1.8.1 由源码自编静态库 `tests/libcxx14_gtest.a`/`tests/libcxx14_gtest_main.a`；独立 CMake 构建 `cmake/`，`-G Ninja`、`-DCMAKE_BUILD_TYPE=Debug`、`-DCMAKE_CXX_FLAGS="-O2 -Wall -Wextra -Werror -pedantic-errors -g"`、`-DCXX14_ENABLE_API_GUARD=OFF -DCXX14_ENABLE_COVERAGE=OFF -DCXX14_ENABLE_INFRA_TESTS=ON`、`CXX14_ENABLE_CXX14_TESTS=ON`）。
- 新增 cxx14 TU（两编译器严格档，命令与结果）：
  - `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override -Iinclude -isystem third_party/googletest/include -isystem third_party/googletest tests/cxx14/cstdint/cstdint_cxx14_virtual_final_test.cpp /tmp/cxx14-117-worker1/tests/libcxx14_gtest_main.a /tmp/cxx14-117-worker1/tests/libcxx14_gtest.a -lpthread -o /tmp/cxx14-117-worker1/w1/cstdint_vf_gcc` → rc=0（0 告警）→ `4 tests from 1 test case, 4 PASSED`（exit 0）。
  - 同命令换 `clang++` → `cstdint_vf_clang`：rc=0（0 告警）→ `4 tests, 4 PASSED`（exit 0）。
- 独立 CMake 构建：`cmake -S . -B /tmp/cxx14-117-worker1 -G Ninja ...` 重配置（rc=0）→ 构建 cstdint 9 个目标（5 unit + 4 cxx14，含新目标 `cxx14_test_cxx14_cstdint_cstdint_cxx14_virtual_final_test`，GLOB 自动注册）→ `ctest --test-dir /tmp/cxx14-117-worker1 -R cstdint --output-on-failure` → **9/9 tests passed, 0 failed**（`cxx14_public` 9、`cxx14_std14` 4、`cxx14_module_cstdint` 4、`cxx14_module_cxx14` 5）。
- 既有 cxx14 cstdint 3 TU：g++（ctest 内）与 clang++（直接严格档编译运行）均 6/6、1/1、3/3，合计 **10/10 PASS**（0 告警）。
- unit cxx14 cstdint 5 目标（C++98 严格档，独立 CMake 构建 g++）：`cstdint_const_test` 5、`cstdint_conv_test` 7、`cstdint_ref_test` 3、`cstdint_special_members_test` 1、`cstdint_test` 5 = **21/21 PASS**（ctest 5/5）。注：clang++ 对 C++98 unit 5 目标的直接重跑未做（沿用 1.1.6 两编译器结论；CMake ctest 默认 g++）。
- 负向 cstdint 1 条：`python3 tools/run_negative_tests.py --repo . --module cstdint --cxx g++ --gate` 与 `--cxx clang++ --gate` → 各 **1 项 PASS、FAIL 0**（`[std=c++14]`）。
- `-Wsuggest-override` 探针：`probe_cstdint.cpp` × {g++, clang++} × {c++98, c++14} 加严格档 → 4/4 rc=0、0 告警。
- 门禁（仓库工具真实执行）：
  - `python3 tools/test_purity.py --repo . --gate` → **rc=0**，16 项 FAIL 0（R1–R16 全 0）。
  - `python3 tools/check_test_includes.py --repo .` → **PASS**（检查 1268 条 cxx14 include、允许 21 个头；0 条细粒度/detail include、0 个 detail 测试目录）。
  - `python3 tools/check_license_headers.py --repo .` → `total=983 derived=68 self=915 bad=0`（新测试文件均带标准许可头）。
  - `python3 tools/check_contract_refs.py --repo .` → **23 项 FAIL 0**；`--module cxx14` → **5 项 FAIL 0**（A/B 契约行 14、B 边界 0、122 标记/29 文件；新增 `// CONTRACT: cxx14:18` 1 个）。
  - `python3 tools/layer_guard.py --repo .` → **PASS**（头文件 161、违规 0、悬空 0）。
  - `python3 tools/platform_guard.py --repo .` → **10 项 FAIL 0**。
- 变更范围核对：`git diff --stat -- include/cxx14/cstdint.hpp include/cxx14/detail/platform/compiler/stdint.hpp include/cxx14/detail/platform/compiler/stdint_limits.hpp` 为空（库 0 改动）；`git status --short -- tests/cxx14/cstdint tests/negative/cstdint` 仅见新增新 TU 与负向文件；`git diff --check -- tests/cxx14/cstdint tests/negative/cstdint` rc=0（`git diff --check` 对未跟踪新文件不生效，已用编译与 grep 确认无尾随空白/冲突标记）。
- **未执行**：全量 `ctest`/全量构建（留给 lead 统一集成，避免与其它 worker 争用）；全量负向（含其它模块，留 lead 集成）；MSVC/GCC 6.4 实机、32 位/ARM、五机三机验证不在本轮 worker 范围；GCC 6.4 仅源码对照；clang++ 对 C++98 unit 5 个 cstdint 目标的直接重跑未做（沿用 1.1.6 两编译器结论；CMake ctest 默认 g++）；`tests/negative/` 全量重跑未做（只跑 `--module cstdint`）。
- 变更文件：新增 `tests/cxx14/cstdint/cstdint_cxx14_virtual_final_test.cpp`（449 行）、`tests/negative/cstdint/neg_cstdint_int32_t_not_polymorphic.cpp`（25 行）、`docs/验证/1.1.7/cstdint.md`（本报告）；库文件 0 改动；`docs/test-contract/cxx14.md` 未改（写域外，§6 交接）。

## 8. 跨模块、风险与交接

- **无共享改动**：未触碰 `include/cxx14/detail/platform/**`（`stdint.hpp`/`stdint_limits.hpp` 仅只读审计）、`override_spec.hpp`、`cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、README/CHANGELOG、根文档、tools、其它模块；未 commit/切分支/建 worktree。
- 合并注意：
  1. 新 C++14 TU 经 `tests/CMakeLists.txt` GLOB 自动注册（独立 CMake 实测目标出现并 PASS）；集成前重新 configure 即可；若 lead 固定目标清单，集成时确认 `cxx14_test_cxx14_cstdint_cstdint_cxx14_virtual_final_test`。
  2. **新负向目录 `tests/negative/cstdint/`**：cstdint 首次拥有独立负向目录（1 条）；`run_negative_tests.py --module cstdint` 已实测 PASS；全量负向或按目录汇总统计时需计入该目录 +1 条（与 `tests/negative/cxx14/` 的 13 条并列）。`NEG-STD: c++14` 依赖 T1（lead 已落地）。
  3. cstdint 契约并入 `docs/test-contract/cxx14.md`（无独立 cstdint.md）；本任务写域仅 cstdint.md（不存在），故契约计数未同步（§6 P2-2 差量：cstdint 3→4 TU、10→14 TEST；cxx14 自有目录 8→9 TU / 30→34 TEST；全量 89 TU 快照已含本 TU）；请 lead 转交 cxx14.md owner 在集成时统一刷新，避免并发编辑冲突。
  4. 本任务未改 `tests/negative/cxx14/` 既有 13 条与其它 worker 的 1.1.7 新增测试；负向目录总数（cxx14 13 + cstdint 1 + 其它模块目录）由 owner/lead 集成时汇总核对。
- 残余风险：
  1. limits 宏宿主类型、fast 族宽度属 B4 实现定义（沿用 1.1.6；32 位/MSVC 未实机复测）；新 TU 已按“只锁值/常量表达式/与 std 同型”口径书写，不锁宏类型身份。
  2. 新负向依赖 C++14 语言规则 `dynamic_cast` 源非多态报错；g++/clang++ 措辞差异已由语义并集吸收（B3）；若未来编译器改措辞需同步 `NEG-EXPECT`（负向工具会直接暴露）。
  3. 新 TU 的 `!is_final<decltype(MACRO)>` 断言对 limits 宏/literal 类型成立（C++14 标准：非类类型 is_final 为 false）；MSVC/Clang 对扩展字面量亦为标量类型，预期成立（未实机）；若某宿主把宏做成类类型（违反 C11 7.20.2.1）则断言失败，属预期门禁。
  4. `is_final` 公开不提供为 C 类决定（type_traits 域）；cstdint 侧只锁别名按标准非 final，不导出 `is_final`；1.1.6 报告未回改。
- 交接 lead：task-176 完成后按顺序领取 task-179（typeindex）；契约差量见 §6 P2-2。

## 9. 结论

- **P0 = 0**、**P1 = 0**、**P2 = 2（测试已补；契约计数同步已登记交接）**；库文件 **0 改动**。
- cstdint 在 1.1.7 属性族（`virtual`/`override`/`final`、异常类层次、访问控制、异常规范、T0 宏）上**结构性不适用**：三头 0 类/0 用户声明函数/0 虚函数/0 T0 宏引用；本报告以逐项 grep、28 别名类型特征与 `std::` 对拍、`-Wsuggest-override` 探针、C++98/C++14 严格档编译与 `dynamic_cast` 负向给出真实、可复核证据；1.1.6 的 constexpr/auto/返回类型与 B4 结论保持不变。
- 新增 2 个测试文件与独立验证（新 TU 4/4、既有 cxx14 10/10、unit 21/21、CMake ctest 9/9、负向 1/1、门禁全 PASS）均已真实执行并记录于 §7。
