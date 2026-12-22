# cstddef 模块 1.1.7 审查报告（virtual/override/final）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.7（`virtual` / `override` / `final` 及异常类层次、访问控制、`CXX14_DETAIL_OVERRIDE/FINAL/IS_FINAL`） |
| 模块 | cstddef（公开头 `include/cxx14/cstddef.hpp` 52 行；内部实现 `include/cxx14/detail/platform/compiler/stddef.hpp` 72 行；**库文件 0 改动**） |
| 任务 | `task-175`（owner worker-7，1.1.7 审查线程池；顺序 task-170 error → task-175 cstddef → task-171 chrono） |
| 分支 / 基线提交 | `ver117/integration` @ `e282d19b5fba33c2fce4a8ba4a09daaf740e40f1`（只读基线；未 commit / 未切分支 / 未建 worktree） |
| 审查日期 | 2026-12-21 |
| 结论 | **P0 = 0（结构性：无公开多态类、无虚函数/虚析构/纯虚/override 站点、无用户声明函数 → 无异常规范/访问控制站点）**；P1 = 0；P2 = 2（新增 C++14 正/负向证据测试；契约计数同步登记，见 §6）；B 类 5 项、C 类 1 项登记 |
| 测试 | 新增 `tests/cxx14/cstddef/cstddef_cxx14_virtual_final_test.cpp`（180 行 / 3 TEST / 32 `static_assert` / 31 `EXPECT_*`）与 `tests/negative/cxx14/neg_cstddef_max_align_t_not_polymorphic.cpp`（22 行，`NEG-STD: c++14`）；既有 cxx14 2 TU / 10 TEST、unit 6 测试 TU / 34 TEST、负向 2 条均未改动并重跑通过 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）：新 TU 3/3 PASS（严格档 0 告警）；既有 cxx14 cstddef 2 TU 10/10 PASS（两编译器）；unit cxx14 cstddef 6 目标 34/34 PASS；独立 CMake 构建 `ctest -R cstddef` **9/9 PASS**；负向 cstddef 3/3 PASS（两编译器）；C++98/C++14 `-Wsuggest-override` 探针 0 告警；门禁 purity 16/16、includes PASS、license bad=0、layer/platform PASS、contract refs 全量 23/23 与 cxx14 5/5；`git diff --check`（写域）rc=0 |
| 文件清单 | 新增 2 个测试文件 + 本报告；**未改** `include/cxx14/cstddef.hpp`、`include/cxx14/detail/platform/compiler/stddef.hpp` 及任何共享平台/根文档/CMake/tools/version |
| 独立构建/验证目录 | `/tmp/cxx14-117-worker7`（gtest 对象 `obj/gtest-all.o`、`obj/gtest_main.o`；独立 CMake 构建 `cmake/`；未使用共享 `build-1.1.6`，未与其它 worker 并发跑全量构建） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 结构性 N/A：cstddef 公开面 0 个多态类/虚函数/虚析构/纯虚/override/final 站点，无库内部派生用户类型（无 EBO/模板基类）；修复 0 行 |
| **P1 / P1-B** | **0** | 无 C++98 可近似未做项；B 类边界登记见 §5 |
| **P2** | **2** | ①新增 C++14 无多态证据正/负向测试；②契约计数同步（`docs/test-contract/cxx14.md` 非本任务写域，登记并交接 lead/owner，§6） |
| **B 类边界** | 5 项 | B1 C++98/C++11 无 `override`/`final` 关键字（本模块 0 引用 T0 宏）；B2 `max_align_t` 非 `final` 为库实现选择（标准仅要求 POD，不锁 `std::is_final` 对拍）；B3 `dynamic_cast` 源类型非多态报错形式随编译器（负向正则用 `not polymorphic`）；B4 `max_align_t` 成员布局/对齐实现定义（沿 1.1.6）；B5 `offsetof`/`NULL` 为宿主 C 宏透传 |
| **C 类（明确不提供）** | 1 项 | `is_final` 维持 C 类不提供（lead 已确认）；`cxx14::nullptr_t`/`cxx14::byte` 维持 C 类负向 2 条 |

- **P0 = 0 判定依据**（范围 §4.3）：逐项核对公开多态类虚析构/异常规范、纯虚未实现、覆盖签名/返回型/异常规范、`override` 未生效、`CXX14_DETAIL_OVERRIDE/FINAL` 在 C++14 被清空或破坏 C++98、用户 final 类型触发库头硬错误——cstddef 仅 2 类型别名 + 1 聚合 POD `max_align_t` + 2 宿主宏，全部审计项均“不适用/无站点”，反向证据见 §2/§3。
- **范围对照**：`接口属性审查范围.md` §4.2 的 6 个公开多态类（functional/error/concurrency）、6 个内部 final 候选（smart_ptr/future）、4 个 C 组真实 P0（tuple/hashtable/allocate_shared/throw_with_nested）均不在 cstddef；`-Wsuggest-override` cstddef 0 条；`CXX14_DETAIL_OVERRIDE`/`FINAL`/`IS_FINAL` 在 cstddef 两头 0 引用（仅 detail include guard `CXX14_DETAIL_PLATFORM_COMPILER_STDDEF_HPP` 3 行）。
- **1.1.6 语义保持**：cstddef 两头 0 改动（`git diff` 为空）；1.1.6 的 constexpr/auto/返回类型与异常规范结论（P0=0、B1–B4、C 类）原样保持；未给无声明可标的 cstddef 误加 `constexpr`/`noexcept` 或 T0 宏。

## 1. 范围、口径与基线

- 依据：`接口属性审查范围.md` §4（v1.1.7 版：§4.2 模块映射表、§4.3 P0/P1/B/P2、§4.4 内部类 final 候选与 `__is_final`、§4.5 任务编号）、`docs/1.1.7计划书.md`（cstddef 任务行）、`docs/铁面测试规范.md`、`tests/cxx14/README.md`、`docs/test-contract/cxx14.md`（cstddef 契约并入该文件，行 19）、`docs/验证/1.1.6/cstddef.md`（1.1.6 基线）。
- 审查口径：**P0** = 公开多态类虚析构缺失/异常规范错误、纯虚未实现、覆盖签名/返回型/异常规范错误、`override` 未生效、`CXX14_DETAIL_OVERRIDE/FINAL` 在 C++14 被清空或破坏 C++98/严格档、用户 `final` 类型触发库头硬错误、C++98/严格档回归；**P1** = C++98 可近似但本轮未做；**B** = C++98/平台载体边界，不写 A；**P2** = 测试/契约/文档；**C** = 明确不提供。
- 基线环境：Ubuntu 26.04.1 LTS x86_64；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2 (1ubuntu1)`；严格档统一 `-O2 -Wall -Wextra -Werror -pedantic-errors`（C++98 unit 用 `-std=c++98`，C++14 TU 用 `-std=c++14`，附加 `-Wsuggest-override` 探针）。GCC 6.4 仅作仓库源码对照（`third_party/gcc-6.4/`），未实机运行。
- T0/T1 依赖（lead 已完成 task-161/162，本任务只读引用，不改共享平台头）：
  - `include/cxx14/detail/platform/compiler/override_spec.hpp`：`CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL`（C++14+ 展开，C++98/C++11 空）、`CXX14_DETAIL_IS_FINAL(_Tp)`（GCC<4.7 回退 0）；由 `platform.hpp:51` include。**cstddef 两头不使用该头/宏**，故 T0 宏行为变化对 cstddef 无影响。
  - `tools/run_negative_tests.py`：支持 `NEG-STD: c++14`（本任务新增负向使用）。
- 1.1.6 基线事实（未改，摘录）：`size_t`/`ptrdiff_t` 为 `using ::std::...` 同型转发（`cstddef.hpp:44-45`）；`max_align_t` 为 4 公开标量成员的聚合 POD（`stddef.hpp:57-67`：GNU/Clang `struct __attribute__((aligned)) max_align_t` :60，MSVC 自然对齐 :58；成员 `long double` :63、`compiler::long_long` :64、`void *` :65、`void (*)()` :66）；`offsetof`/`NULL` 为宿主 `<cstddef>` 宏透传（`cstddef.hpp:36`）。

## 2. 审计：公开多态类 / 内部类 / override / final / 虚析构 / 访问控制 / 异常规范

### 2.1 方法与原始证据

1. 两头全文 grep（`include/cxx14/cstddef.hpp`、`include/cxx14/detail/platform/compiler/stddef.hpp`）：
   - `virtual` = 0 / 0；`override` = 0 / 0；`final` = 0 / 0；`noexcept` = 0 / 0；`throw` = 0 / 0；`private`/`protected` = 0 / 0；
   - `class`/`struct` 声明 = 0 / 2（`stddef.hpp:58` MSVC 分支与 `:60` GNU/Clang 分支，同一 `struct max_align_t` 的平台归一化写法，非继承、无成员函数、无基类）；
   - 用户声明函数/成员函数/构造/析构/运算符 = 0；
   - `CXX14_DETAIL_` 出现 = 0 / 3（`stddef.hpp:7-8,72` 仅 include guard `CXX14_DETAIL_PLATFORM_COMPILER_STDDEF_HPP`）；`CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL`/`CXX14_DETAIL_IS_FINAL` = 0 / 0。
2. 公开类清单：`cxx14::size_t`、`cxx14::ptrdiff_t`（标量整型别名，`using ::std::...`）；`cxx14::max_align_t`（`using detail::max_align_t`，聚合 POD，4 公开标量成员，无 `alignas`/无用户特殊成员）；`offsetof`、`NULL`（宏）。**无 class/多态/继承体系**。
3. `-Wsuggest-override` 探针（C++14、严格档）：仅 include `<cxx14/cstddef.hpp>` 并实例化 `max_align_t` 的 TU 在 g++ 15.2.0 与 clang++ 22.1.2 下均 **0 告警**（rc=0）；新 C++14 测试 TU 也以 `-Wsuggest-override -Werror` 编译 0 告警。
4. 类型特征证据（C++14 标准模式，`std::` 为 oracle，见新 TU `:53-121`）：`max_align_t` 的 `is_polymorphic`/`has_virtual_destructor`/`is_abstract` 与 `std::max_align_t` 对拍为 false；`is_final` 为 false；`is_class`/`is_standard_layout`/`is_pod`/`is_literal_type`/`is_trivially_*` 成立；`noexcept(M())`/`noexcept(M{...})` 与隐式特殊成员一致。
5. 负向证据（C++14）：`dynamic_cast` 源类型必须为多态类型（`[expr.dynamic.cast]`）——从 `max_align_t *` 到 `void *` 的 `dynamic_cast` 必须编译失败；新负向 `neg_cstddef_max_align_t_not_polymorphic.cpp` 实测 g++ `error: cannot 'dynamic_cast' ... (source type is not polymorphic)`、clang++ `error: 'cxx14::detail::max_align_t' is not polymorphic`，均命中 `NEG-EXPECT: not polymorphic`。
6. 访问控制证据：4 成员聚合初始化 `constexpr cx::max_align_t full = {1.0L, 2LL, nullptr, nullptr};`（`tests/cxx14/cstddef/cstddef_cxx14_virtual_final_test.cpp:48`）在严格档通过 → 4 个标量成员均为 public 且顺序与声明一致；两头无 `private`/`protected`/friend 声明。
7. 异常规范证据：两头 0 个用户声明函数 → 不存在 C++98 `throw()` 与 C++11 `noexcept` 混用/覆盖站点；`max_align_t` 仅隐式特殊成员（平凡；`noexcept(...)` 为 true，与 std 对拍）；`offsetof`/`NULL` 为宿主宏，无异常规范。
8. C++98 严格档回归证据：`g++/clang++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override` 编译并运行 `include <cxx14/cstddef.hpp>` 探针 rc=0（两编译器）；C++98 6 个 unit 目标 34/34 PASS。

### 2.2 逐项结论

| # | 审计项 | cstddef 现状 | 结论 |
|---|---|---|---|
| 1 | 公开多态类虚析构/异常规范（error/concurrency/functional 唯一 P0 面） | **0 个公开多态类**；`max_align_t` 无虚函数/虚析构、非多态 | 无 P0（不适用） |
| 2 | 纯虚函数未实现 / 可实现却抽象 | 0 个虚函数/纯虚；`is_abstract` 与 std 对拍 false | 无 P0（不适用） |
| 3 | 公开虚函数覆盖签名/返回型/异常规范 | 0 个虚函数、0 处 override | 无 P1/P0（不适用） |
| 4 | 内部类 `final` 标定（smart_ptr/future 范围 §4.4） | **0 个内部类/0 个 final 候选**；`max_align_t` 非 final | 无写域冲突/无跨模块依赖 |
| 5 | 用户 `final` 类型触发库头硬错误（EBO/派生包装） | cstddef 无模板/无继承/无 EBO；不派生任何无关用户类型 | 无 P0（不适用） |
| 6 | `CXX14_DETAIL_OVERRIDE/FINAL` C++14 清空/破坏 C++98 | cstddef 两头 0 引用 T0 宏 | 无 P0（不适用） |
| 7 | `CXX14_DETAIL_IS_FINAL` / `__is_final` 入口 | cstddef 0 引用 | 无依赖、无共享改动 |
| 8 | 访问控制（public/protected/private、friend、公有继承） | 无成员函数/无继承；4 成员全 public（聚合初始化证据 + `is_standard_layout` POD） | 无问题 |
| 9 | C++98 `throw()` vs C++11 `noexcept` | 无用户声明函数/无异常规范站点；隐式特殊成员平凡 `noexcept(true)` | 无 P0/P1 |
| 10 | `-Wsuggest-override` | cstddef 0 条（两编译器严格档） | 报告登记 0 |
| 11 | 负向面（C 类 `nullptr_t`/`byte`） | 既有 2 条未改、重跑 PASS；新增 1 条无多态/动态转换负向 | C 类保持 + 新增证据 |
| 12 | C++98/严格档回归 | 库 0 改动；C++98 探针 + 6 unit 目标 34/34 PASS | 无回归 |
| 13 | 1.1.6 语义保持 | constexpr/auto/返回类型、异常规范、对齐/布局结论未动；cxx14 既有 10/10 PASS | 无回归 |

## 3. P0 判定与修复

- **P0 = 0；库文件 0 改动**（`git diff -- include/cxx14/cstddef.hpp include/cxx14/detail/platform/compiler/stddef.hpp` 为空；`git status --short` 对两头为空）。逐项理由：
  1. **公开多态类/虚析构/纯虚/覆盖**：cstddef 公开面仅有 2 个标量别名 + 1 个聚合 POD + 2 个宿主宏；`max_align_t` 的标准口径是“POD 类型”（[cstddef.syn]），POD/standard-layout 使虚函数/虚基类不可能存在；新 TU 以 `is_polymorphic`/`has_virtual_destructor`/`is_abstract` 与 `std::max_align_t` 对拍为 false 固化，负向以 `dynamic_cast` 编译失败固化“无多态”。
  2. **用户 final 类型库头硬错误**：范围 §4.3 点名的四条落点为 tuple EBO、hashtable EBO、allocate_shared final allocator、throw_with_nested final 包装；cstddef 无 EBO、无模板、无派生包装、无 `final` 关键字，故不命中；`max_align_t` 本身未标 `final`（`!is_final` 且用户可派生，新 TU `derived_from_max_align` 固化），不会阻断用户派生。
  3. **T0 宏错误**：`CXX14_DETAIL_OVERRIDE/FINAL/IS_FINAL` 在 cstddef 两头 0 引用；T0/T1 是否在 C++14 展开/在 C++98 破坏语法对 cstddef 无影响（C++98 strict 编译探针 rc=0）。
  4. **C++98/严格档回归**：库 0 改动；C++98 单元 6 目标 34/34 PASS、C++14 既有 10/10 + 新增 3/3 PASS（两编译器严格档 0 告警）。
- 反向验证（真实执行）：`git diff` 空；新 TU 编译前若 `max_align_t` 被误加虚函数/虚基类，`is_polymorphic==false` 的 `static_assert` 将失败；若被误标 `final`，`derived_from_max_align` 定义与 `!is_final` 断言将失败；若误删虚析构等均无关。
- 排除项：1.1.6 的 B1–B4/P2 结论、A5 nothrow 测试与 cxx14 constexpr/auto 测试均属既有基线，非本轮改动；`max_align_t` 的 4 成员布局与无参 `__attribute__((aligned))` 为 1.1.4/1.1.6 既有实现，非 1.1.7 属性族改动。

## 4. 测试变更

### 4.1 新增 `tests/cxx14/cstddef/cstddef_cxx14_virtual_final_test.cpp`（180 行 / 3 TEST / 32 `static_assert` / 31 `EXPECT_*`）

- 只 include `<cxx14/cstddef.hpp>` + 标准 oracle 头（`<cstddef>`/`<type_traits>`）+ `<gtest/gtest.h>`；`-std=c++14`；无 `#if/#ifdef`、无平台/能力分档宏、无 `tests/support`/`CXX14_*` 非公开测试宏、无 `cxx14::detail::`/`CXX14_DETAIL_*` 内部名、无 `using namespace`；不引用实现定义布局字节数作跨平台断言。
- 内容（`TEST(CstddefCxx14VirtualFinal, ...)` 位于 `:124`、`:144`、`:160`）：
  1. `MaxAlignTypeIsNonPolymorphicAggregate`（`:124-142`）：`is_polymorphic`/`has_virtual_destructor`/`is_abstract` 与 `std::max_align_t` 对拍且为 false；`is_final` 为 false；standard-layout/POD；空/满参聚合初始化与 `sizeof` 一致性；`alignof(cx::max_align_t) >= alignof(std::max_align_t)` 与对齐整除断言（可移植形态）。
  2. `PublicAggregateMembersAllowDerivation`（`:144-158`）：`derived_from_max_align : cx::max_align_t` 可定义（非 final 证据）、派生类非多态/无虚析构；4 成员公开聚合初始化证据；对齐下界（`void*`、函数指针、`long double`）。
  3. `SizeAliasesAreScalarNonPolymorphic`（`:160-178`）：`size_t`/`ptrdiff_t` 与 std 同型、非类、非多态、无虚析构、非 final、整型/字面类型；常量表达式与运行期类型转换。
- 编译期断言分组（`:53-121`）：`max_align_t` 多态/虚析构/抽象/类类型（`:53-77`）；普通 POD/字面/平凡性质（`:81-91`）；别名同型/非类/非多态/非 final/整型/字面（`:94-115`）；隐式特殊成员 `noexcept` 对拍（`:118-122`）。**注**：`is_final` 不与宿主 `std::max_align_t` 做等值对拍——标准只要求 POD 未禁止实现标 final，故只锁“本库实现非 final、可派生”，避免跨 std 实现差异误报（B2）。
- 实测：g++ 15.2.0 与 clang++ 22.1.2 严格档（`-O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override`）0 告警编译、各 **3/3 PASS**（exit 0）；独立 CMake 构建中目标 `cxx14_test_cxx14_cstddef_cstddef_cxx14_virtual_final_test` 经 GLOB 自动注册、构建并运行 PASS（未改 `tests/CMakeLists.txt`）。
- 测试回归修正：初稿曾对 `is_final` 与 `std::max_align_t` 做等值对拍，复核标准后改为只断言本库非 final（理由如上），不弱化“无 final 误标”证据。

### 4.2 新增 `tests/negative/cxx14/neg_cstddef_max_align_t_not_polymorphic.cpp`（22 行，`NEG-STD: c++14`）

- 内容：版权头 + “无多态类证据”说明 + `// NEG-STD: c++14`（`:14`）+ `// NEG-EXPECT: not polymorphic`（`:15`）+ `#include <cxx14/cstddef.hpp>` + `cxx14::max_align_t value = {};` + `(void)dynamic_cast<void *>(&value); // NEG-LINE`（`:21`）。
- 语义：`[expr.dynamic.cast]` 要求 `dynamic_cast` 源类型为多态类型；`max_align_t` 非多态 → 编译失败。若未来误加虚函数/多态基类使转换合法，用例不再失败、NEG-EXPECT 不命中，从而暴露回归。
- 不引用内部名；诊断实测：g++ `... (source type is not polymorphic)`、clang++ `... 'cxx14::detail::max_align_t' is not polymorphic`，均命中 `not polymorphic`。
- `run_negative_tests.py --repo . --module cxx14 --filter cstddef --cxx g++/clang++ --gate` → **3/3 PASS、FAIL 0**（两编译器；含既有 2 条 `neg_cstddef_byte_not_exported.cpp`、`neg_cstddef_nullptr_t_not_exported.cpp` 与新 1 条）。
- 既有 2 条负向未弱化/未删；`tests/negative/cxx14/` 当前共 13 个文件，其中 4 条（`neg_final_nested_exception_derivation.cpp`、`neg_is_final_not_exported.cpp`、`neg_override_bad_function_call_missing_const.cpp`、`neg_override_system_error_wrong_return.cpp`）为其它 worker 并发新增，非本任务改动（§8）。

### 4.3 既有测试重跑（未改动，仅回归证据）

- `tests/cxx14/cstddef/`（2 既有 TU：`cstddef_constexpr_auto_cxx14_test.cpp`、`cstddef_cxx14_a5_nothrow_test.cpp`）：g++/clang++ 严格档各 6/6 与 4/4 PASS（合计 10/10）。
- `tests/unit/cxx14/cstddef_*`：C++98 严格档（`-O2 -Wall -Wextra -Werror -pedantic-errors`）6 个测试目标（`cstddef_const_test` 4、`cstddef_implicit_test` 6、`cstddef_nothrow_test` 5、`cstddef_ref_test` 5、`cstddef_special_members_test` 9、`cstddef_test` 4；后者含 `cstddef_test_host_first.cpp`/`cstddef_test_lib_first.cpp` 两个 include 顺序辅助 TU）全部 PASS，合计 34/34。
- 独立 CMake（`/tmp/cxx14-117-worker7/cmake`，`-G Ninja -DCXX14_BUILD_TESTS=ON`）：构建全部 cstddef 目标后 `ctest -R cstddef --output-on-failure` → **9/9 PASS**（6 unit 目标 + 3 cxx14 目标，含新增 `..._cstddef_cxx14_virtual_final_test`；`cxx14_module_cstddef` 3 tests、`cxx14_std14` 3 tests 全绿）。

### 4.4 探针与原始输出（`/tmp/cxx14-117-worker7`，不入库）

- `probe98.cpp`（`-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override -Iinclude`）：g++/clang++ 编译并运行 rc=0。
- `probe14.cpp`（`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override -Iinclude`）：g++/clang++ 编译并运行 rc=0（`-Wsuggest-override` 0 告警）。
- `neg_probe.cpp`：g++/clang++ 编译 `<cxx14/cstddef.hpp>` 后 `dynamic_cast<void*>(&value)` 的原始错误行见 §2.1 第 5 条（该探针只用于确认负向正则，不入库）。
- 负向/门禁的完整日志：`/tmp/cxx14-117-worker7/g_purity.txt`、`g_includes.txt`、`g_license.txt`、`g_contract.txt`、`g_contract_cxx14.txt`、`g_layer.txt`、`g_platform.txt`。

## 5. B 类边界与 C 类（登记，不改）

| 编号 | 形态 / 标准状态 | 本库处置 / 边界 | 证据 |
|---|---|---|---|
| B1（语言级，沿用 1.1.5/1.1.6） | C++98/C++11 无 `override`/`final` 关键字；`CXX14_DETAIL_OVERRIDE/FINAL` 在 C++98/C++11 为空（T0 口径） | cstddef 两头 0 引用上述关键字与 T0 宏；公开头纯 C++98 可解析；C++14 专属属性语义不在 cstddef 出现 | 两头 grep（§2.1）；C++98 探针与 unit 34/34；C++14 新 TU 3/3 |
| B2（新增登记） | 标准只要求 `std::max_align_t` 为 POD（[cstddef.syn]），未规定实现能否标 `final`；`is_final` 结果可为实现定义 | 本库 `max_align_t` 不标 `final`、用户可派生；新 TU 只断言本库 `!is_final` + 可派生，**不与 `std::max_align_t` 的 `is_final` 等值对拍**（避免 libc++/MSVC STL 差异误报） | 新 TU `:48-52,:71-77,:144-158` |
| B3（新增登记） | `dynamic_cast` 源非多态时的诊断措辞随编译器/版本不同（g++ 含 “source type is not polymorphic”，clang++ 为 “… is not polymorphic”） | 负向 `NEG-EXPECT` 只匹配共同子串 `not polymorphic`；不锁具体措辞/位置文本 | 负向文件 `:15`；run_negative 3/3 PASS 两编译器 |
| B4（沿用 1.1.6 B2/B3） | `max_align_t` 成员布局/`sizeof`/对齐取值实现定义；`offsetof` 编译期常量上下文依赖宿主 C 宏 | 新 TU 只锁标准/契约保证性质：POD/字面类型、`alignof >=` 标量与 `std::max_align_t`、对齐整除、4 成员聚合初始化；不锁精确字节数/成员偏移 | 新 TU `:124-158`；1.1.6 §4 |
| B5（沿用 1.1.6） | `offsetof`/`NULL` 为宿主 `<cstddef>` 宏透传（`cstddef.hpp:36`）；`NULL` 空指针常量形态实现定义 | 本模块不造替代实现、不做宏包装/重定义；1.1.6 已锁定透传/共存与 `offsetof` 运行期语义 | 1.1.6 cstddef 报告 §2.1/§2.3；本轮未改 |
| B6（三机 x86 新增） | 宿主栈帧对齐不保证达到 `alignof(max_align_t)`（MSVC x86 栈帧 4 字节对齐时局部对象绝对地址可为 4 mod 8） | 用例 3 的绝对地址取模断言改为相对 base 偏移断言 `(aligned_addr - base) % alignof(cxx14::max_align_t) == 0`；`offsetof`/字段相对布局断言保留 | 测试 `:476-480`；MSVC x86 最终 6/6 PASS（三机报告 §3.1 第 5 条） |
| C 类 | `is_final` 公开类型特征不提供（lead 已确认 C 类）；`cxx14::nullptr_t`、`cxx14::byte` 不提供（C++98 单标准 / C++17 超范围） | cstddef 不导出 `is_final`；`nullptr_t`/`byte` 由既有负向 2 条锁定不可见；`__is_final`/`CXX14_DETAIL_IS_FINAL` 仅内部入口，cstddef 不使用 | 两头 grep；负向 3/3 PASS；范围 §4.4/§4.5 |

## 6. P1 / P2 与文档交接

- **P1 = 0**：无 C++98 可近似但本轮未做的属性面项。
- **P2-1（已完成）新增 C++14 正/负向证据测试**：§4.1、§4.2；仅扩展测试，不引入任何库头/平台宏依赖；`tests/cxx14/cstddef/` 由 2 TU / 10 TEST → **3 TU / 13 TEST**；cstddef 负向由 2 条 → **3 条**。
- **P2-2（写域外，登记交接）契约计数同步**：cstddef 无独立契约文件（`docs/test-contract/cstddef.md` 不存在；`check_contract_refs.py --module cstddef` 报未知模块），cstddef 契约并入 `docs/test-contract/cxx14.md`（行 19，`cxx14.md:56`），该文件不在 task-175 写域（写域仅 `docs/test-contract/cstddef.md`），本任务**未修改**。合并后需同步的陈旧点：
  - `docs/test-contract/cxx14.md:13`：`tests/cxx14/cstddef/` 计数 2 TU / 10 TEST → **3 TU / 13 TEST**；`tests/negative/cxx14/` 负向条数 8 → 当前目录实测 **13**（含本任务 1 条与其它 worker 并发 4 条，owner 按集成时点核对）。
  - `docs/test-contract/cxx14.md:13` 全量 `tests/cxx14/` TU 计数 76 → 78（本任务 +1 TU；另 1 条为其它 worker 并发新增，同样需 owner 复核）。
  - `docs/test-contract/cxx14.md:56`（行 19 证据列）：可选补列新用例 `cxx14/cstddef/cstddef_cxx14_virtual_final_test.cpp:TEST(CstddefCxx14VirtualFinal, MaxAlignTypeIsNonPolymorphicAggregate)` 等 3 个 TEST；A/B 契约行与 CONTRACT 标记无需改动。
  - 建议由 lead 转交 `cxx14.md` 当前 owner（umbrella-version worker）在集成时统一刷新；本报告已写清差量。
- **P2-3（已完成，沿历史）** `docs/验证/1.1.6/cstddef.md` 为历史快照不回改；1.1.6 的 B1–B4/C 类结论继续有效。
- **P2-4** 本报告 `docs/验证/1.1.7/cstddef.md`。
- **P2-5（三机 x86 实测新增，已完成）** MSVC x86 首轮在 `CstddefConstexprAuto.MaxAlignAlignmentAndOffsetofForwarding` 失败：`aligned_addr` 绝对地址 `% alignof(max_align_t)` 为 4（栈帧仅 4 字节对齐），非库缺陷；已改为相对 base 偏移断言（B6），重跑 MSVC x86 6/6 PASS；测试行数不变，三机报告 §3.1 已记。

## 7. 验证与证据（真实执行）

- 环境：`Ubuntu 26.04.1 LTS` x86_64（`uname -m` = `x86_64`）；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`；`Ubuntu clang version 22.1.2 (1ubuntu1)`；分支 `ver117/integration`（HEAD `e282d19b5fba33c2fce4a8ba4a09daaf740e40f1`）；独立目录 `/tmp/cxx14-117-worker7`（gtest 1.8.1 由源码自编 `obj/gtest-all.o`/`obj/gtest_main.o`；独立 CMake 构建在 `cmake/`）。
- 新增 cxx14 TU（两编译器严格档，命令与结果）：
  - `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override -Iinclude -isystem third_party/googletest/include -isystem third_party/googletest -c tests/cxx14/cstddef/cstddef_cxx14_virtual_final_test.cpp -o /tmp/cxx14-117-worker7/obj/cstddef_vf_g++.o`（rc=0，0 告警）→ 链接 gtest 对象 → `3 tests from 1 test case, 3 PASSED`（exit 0）。
  - 同命令换 `clang++` → rc=0（0 告警）→ `3 tests, 3 PASSED`（exit 0）。
- 独立 CMake 构建：`cmake -S . -B /tmp/cxx14-117-worker7/cmake -G Ninja -DCXX14_BUILD_TESTS=ON`（rc=0）→ 构建 cstddef 9 个目标（6 unit + 3 cxx14，含新目标 `cxx14_test_cxx14_cstddef_cstddef_cxx14_virtual_final_test`，GLOB 自动注册）→ `ctest --test-dir /tmp/cxx14-117-worker7/cmake -R cstddef --output-on-failure` → **9/9 tests passed, 0 failed**（`cxx14_std14` 3、`cxx14_module_cstddef` 3、`cxx14_module_cxx14` 6）。
- 既有 cxx14 cstddef 2 TU：g++/clang++ 严格档分别 6/6、4/4 PASS（合计 10/10）。
- unit cxx14 cstddef 6 目标（C++98 严格档）：4+6+5+5+9+4 = 34/34 PASS（g++；clang++ CMake 目标同源，见下条 ctest 9/9 的 CMake 默认编译器为 g++；unit 另以直接 clang++ 编译未重跑——沿用 1.1.6 两编译器结论，§7 未执行项如实登记）。注：直接 g++ 编译 6 目标均 PASS；独立 CMake ctest 9/9 使用默认 g++。
- 负向 cstddef 3 条（2 既有 + 新 1 条）：`python3 tools/run_negative_tests.py --repo . --module cxx14 --filter cstddef --cxx g++ --gate` 与 `--cxx clang++ --gate` → 各 **3 项 PASS、FAIL 0**（新用例在 `[std=c++14]` 档）。
- 门禁（仓库工具真实执行）：
  - `python3 tools/test_purity.py --repo . --gate` → **rc=0**，16 项 FAIL 0（R1–R16 全 0）。
  - `python3 tools/check_test_includes.py --repo .` → **PASS**（1261 条 cxx14 include、0 条细粒度/detail include、0 个 detail 测试目录）。
  - `python3 tools/check_license_headers.py --repo .` → `total=977 derived=68 self=909 bad=0`（新测试文件均带标准许可头）。
  - `python3 tools/check_contract_refs.py --repo .` → **23 项 FAIL 0**；`--module cxx14` → **5 项 FAIL 0**（A/B 14 行、B 边界 0、121 标记/28 文件；本任务未增 CONTRACT 标记）。
  - `python3 tools/layer_guard.py --repo .` → **PASS**（头文件 161、违规 0、悬空 0）。
  - `python3 tools/platform_guard.py --repo .` → **10 项 FAIL 0**。
- 变更范围核对：`git status --short -- include/cxx14/cstddef.hpp include/cxx14/detail/platform/compiler/stddef.hpp` 为空（库 0 改动）；`git diff --check -- tests/cxx14/cstddef tests/negative/cxx14 docs/test-contract/cxx14.md` rc=0（新文件无尾随空白/冲突标记；`git diff --check` 对未跟踪新文件不生效，已用 `sed`/编译确认无尾随空白）。
- **未执行**：全量 `ctest`/全量构建（留给 lead 统一集成，避免与其它 worker 争用）；MSVC/GCC 6.4 实机、32 位/ARM、五机三机验证不在本轮 worker 范围；GCC 6.4 仅源码对照；clang++ 对既有 C++98 unit 26 个 cstddef 目标的直接重跑未做（沿用 1.1.6 两编译器结论；CMake ctest 默认 g++ 9/9）。
- 变更文件：新增 `tests/cxx14/cstddef/cstddef_cxx14_virtual_final_test.cpp`（180 行）、`tests/negative/cxx14/neg_cstddef_max_align_t_not_polymorphic.cpp`（22 行）、`docs/验证/1.1.7/cstddef.md`（本报告）；库文件 0 改动；`docs/test-contract/cxx14.md` 未改（写域外，§6 交接）。

## 8. 跨模块、风险与交接

- **无共享改动**：未触碰 `include/cxx14/detail/platform/**`（`stddef.hpp` 仅只读审计）、`cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、README/CHANGELOG、根文档、tools、其它模块；未 commit/切分支/建 worktree。
- 合并注意：
  1. 新 C++14 TU 经 `tests/CMakeLists.txt` GLOB 自动注册（独立 CMake 实测目标出现并 PASS）；集成前重新 configure 即可；若 lead 固定目标清单，集成时确认 `cxx14_test_cxx14_cstddef_cstddef_cxx14_virtual_final_test`。
  2. 新负向在 `tests/negative/cxx14/`（cstddef 负向与 cxx14 模块共用该目录），由 `run_negative_tests.py --module cxx14 --filter cstddef` 或全量运行覆盖；`NEG-STD: c++14` 依赖 T1（lead 已落地）。
  3. cstddef 契约在 `docs/test-contract/cxx14.md`（无独立 cstddef.md）；本任务写域仅 cstddef.md（不存在），故契约计数未同步（§6 P2-2 差量）；请 lead 转交 cxx14.md owner 在集成时统一刷新，避免与其它 worker 并发编辑冲突。
  4. 并行 worker 在 `tests/negative/cxx14/` 新增了 4 条非 cstddef 负向（`neg_final_nested_exception_derivation.cpp`、`neg_is_final_not_exported.cpp`、`neg_override_bad_function_call_missing_const.cpp`、`neg_override_system_error_wrong_return.cpp`）；本任务未改/未删它们，负向目录总数 13 由 owner 汇总核对。
- 残余风险：
  1. `max_align_t` 成员布局/对齐取值、`offsetof`/`NULL` 宿主宏形态属 B 类实现定义（1.1.5/1.1.6 既有，本轮未改）；三机 8 配置（含 MSVC x86/x64）已实机验证，见 `docs/验证/1.1.7-three-machine.md`；ARM 未实机验证。
  2. `is_final` 不与宿主 std 等值对拍（B2）；若未来宿主 libc++/MSVC STL 对 `std::max_align_t` 标 final 不影响本测试；本库如改为 final 将触发 `!is_final` 与派生类定义失败（预期门禁）。
  3. 新负向依赖 C++14 语言规则 `dynamic_cast` 源非多态报错；各编译器措辞差异已由 `not polymorphic` 子串吸收（g++/clang++ 实测）；若未来编译器改措辞需同步 `NEG-EXPECT`（负向工具会直接暴露）。
  4. 1.1.6 报告未回改；1.1.7 后续若给 cstddef 平台头增加多态/属性站点（不应发生，POD 要求）需重审 B2/B3 与负向。
- 交接 lead：task-175 完成后按顺序领取 task-171（chrono）；契约差量见 §6 P2-2。

## 9. 结论

- **P0 = 0**、**P1 = 0**、**P2 = 2（测试已补；契约计数同步已登记交接）**；库文件 **0 改动**。
- cstddef 在 1.1.7 属性族（`virtual`/`override`/`final`、异常类层次、访问控制、异常规范、T0 宏）上**结构性不适用**，本报告以头文件逐项 grep、类型特征对拍、`-Wsuggest-override` 探针、C++98/C++14 严格档编译与 `dynamic_cast` 负向给出真实、可复核证据；1.1.6 的 constexpr/auto/返回类型与异常规范结论保持不变。
- 新增 2 个测试文件与独立验证（新 TU 3/3、既有 cxx14 10/10、unit 34/34、CMake ctest 9/9、负向 3/3、门禁全 PASS）均已真实执行并记录于 §7。
