# move 模块 1.1.7 审查报告（virtual/override/final）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.7（`virtual` / `override` / `final` 及继承、访问控制、异常规范、`CXX14_DETAIL_OVERRIDE/FINAL/IS_FINAL`） |
| 模块 | move（公开头 `include/cxx14/move/move.hpp` 1342 行；`detail/` 3 个头仅路径转发；**库文件 0 改动**） |
| 任务 | `task-178`（owner worker-5；1.1.7 审查线程池顺序 task-172 tuple → task-169 functional → task-178 move） |
| 分支 / 基线提交 | `ver117/integration` @ `e282d19b`（只读基线；未 commit / 未切分支 / 未建 worktree） |
| 审查日期 | 2026-12-21（审计）；2026-12-22（测试复跑与报告落盘） |
| 结论 | **P0 = 0（结构性：move 公开面 0 个多态类/虚函数/虚析构/纯虚/override 站点；0 处 `virtual`/`override`/`final` 记号；无库内部派生用户类型）**；P1 = 0；P2 = 2（新增 C++14 正/负向证据测试；契约计数/负向同步——本模块契约 `docs/test-contract/move.md` 在写域内，已直接同步）；B 类 5 项、C 类 2 项登记 |
| 测试 | 新增 `tests/cxx14/move/move_cxx14_virtual_final_test.cpp`（429 行 / 3 TEST / 64 条可执行 `static_assert`（含 1 条 C++14 模式自检）/ 47 `EXPECT_EQ` + 30 `EXPECT_FALSE` + 13 `EXPECT_TRUE` + 1 `ASSERT_EQ` + 1 `ASSERT_TRUE`）；新增负向 `tests/negative/move/neg_move_tag_not_polymorphic.cpp`（22 行）、`neg_move_rvalue_not_polymorphic.cpp`（22 行）、`neg_move_tag_void_ctor_private.cpp`（20 行，均 `NEG-STD: c++14`）；既有 cxx14 4 TU / 15 TEST、unit 12 主 TU + 1 辅助 TU / 113 TEST、负向既有 12 条未改动并重跑通过 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）：新 TU 3/3 PASS（两编译器严格档 0 告警）；move 相关 5 cxx14 + integration 严格档 `-Wsuggest-override` 0 告警；独立 CMake `ctest` move 精确子集 **18/18 PASS**（18 目标 / 133 TEST）；负向 move **15/15 PASS**（两编译器）；头文件 C++98/C++11/C++14/C++17 冒烟 8/8；门禁 purity 16 FAIL 0、contract_refs move 5/5（133 标记/17 文件）、includes PASS、license bad=0、layout/platform PASS；`git diff --check` rc=0 |
| 文件清单 | 新增 3 个负向 + 1 个 cxx14 测试 + 本报告；修改 `docs/test-contract/move.md`（+21/−5：§0 计数/维护/完成状态、§3 标题/运行行/负向 #13–#15 与表后注、§11）；**未改**任何库头/共享平台/根文档/CMake/tools/version |
| 独立构建/验证目录 | `/tmp/cxx14-117-worker5`（`gtest/`、`gtest_clang/` 独立 gtest 静态库；`cmake/` 独立 CMake 构建；`mv_strict/` 严格档对象与探针；未使用共享构建目录） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 结构性 N/A：move 公开面 0 个多态类/虚函数/虚析构/纯虚/override/final 站点；无模板派生用户类型（无 EBO/派生包装）；修复 0 行 |
| **P1 / P1-B** | **0** | 无 C++98 可近似但未做项；B 类边界登记见 §5 |
| **P2** | **2** | ①新增 C++14 无多态/访问控制/用户 override·final 交互证据正负向测试；②契约 `docs/test-contract/move.md` 计数/负向/§11 同步（本模块写域内，已完成） |
| **B 类边界** | 5 项 | B1 C++98/C++11 档无 `override`/`final` 关键字（T0 宏空展开；move 0 引用）；B2 move 载体 `tag`/`rvalue` 为 C++98 兼容载体（1.1.6 B-1：非字面类型、`mutable`、非 constexpr `addressof`；1.1.7 不重开）；B3 `rvalue<T> : public tag<T>` 公开非虚继承 + `tag<void>` 私有默认构造占位；B4 诊断措辞随编译器（负向正则跨编译器）；B5 GCC<4.7 无 `__is_final`（T0 回退 0，move 不引用 `CXX14_DETAIL_IS_FINAL`） |
| **C 类（明确不提供）** | 2 项 | `is_final` 公开类型特征不提供（`type_traits.hpp:32`/`:5657`；`__is_final`/`CXX14_DETAIL_IS_FINAL` 仅内部）；`override`/`final` 关键字在 C++98/C++11 档不提供（T0 宏空展开，本库只承诺 C++14 档语义） |

- **P0 = 0 判定依据**（范围 §4.3）：逐项核对公开多态类虚析构/异常规范、纯虚未实现、覆盖签名/返回型/异常规范、`override` 未生效、`CXX14_DETAIL_OVERRIDE/FINAL` 在 C++14 被清空或破坏 C++98、用户 final 类型触发库头硬错误——move 公开面仅值类型/载体（`tag<T>`/`tag<void>`/`rvalue<T>`）、trait（`move_traits`/`is_tag`/`is_rvalue`）与自由函数（`move`/`move_if_noexcept`/`fwd`/`forward`/`swap`/`exchange`/`make_rvalue*`），**0 个多态类/虚函数/虚析构/纯虚/override/final 站点**，全部审计项“不适用/无站点”，反向证据见 §2/§3。
- **范围对照**：`接口属性审查范围.md` §4.2 的 6 个公开多态类（functional/error/concurrency）、6 个内部 final 候选（smart_ptr/future）、4 个 C 组真实 P0（tuple/hashtable/allocate_shared/throw_with_nested）均不在 move；`-Wsuggest-override` move 0 条；`CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL`/`CXX14_DETAIL_IS_FINAL` 在 move 目录 0 引用。
- **1.1.6 语义保持**：`include/cxx14/move/move.hpp` 0 改动（`git diff HEAD -- include/cxx14/move/` 为空）；1.1.6 的 constexpr/auto/返回类型与异常规范结论原样保持；1.1.6 登记的 B-1（`tag`/`rvalue` 载体链非字面类型、`mutable`、非 constexpr `addressof`）继续作为 B 边界，不误报为 1.1.7 回归；未给无虚函数站点误加 T0 宏或 `override`/`final` 关键字。

## 1. 范围、口径与基线

- 依据：`接口属性审查范围.md` §4（1.1.7 版）、`docs/1.1.7计划书.md`（move 任务行：`:97` “无 virtual/override/final 代码 → 契约/门禁/审计；报告”）、`docs/铁面测试规范.md`、`tests/cxx14/README.md`、`docs/test-contract/move.md`、`docs/验证/1.1.6/move.md`（1.1.6 基线）。
- 审查口径：**P0** = 公开多态类虚析构缺失/异常规范错误、纯虚未实现、覆盖签名/返回型/异常规范错误、`override` 未生效、`CXX14_DETAIL_OVERRIDE/FINAL` 在 C++14 被清空或破坏 C++98/严格档、用户 `final` 类型触发库头硬错误、C++98/严格档回归；**P1** = C++98 可近似但本轮未做；**B** = C++98/平台载体/实现定义边界，不写 A；**P2** = 测试/契约/文档；**C** = 明确不提供。
- 基线环境：Ubuntu 26.04.1 LTS x86_64；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2 (1ubuntu1)`；严格档统一 `-O2 -Wall -Wextra -Werror -pedantic-errors`（C++14 TU 用 `-std=c++14`，附加 `-Wsuggest-override`；C++98 unit 用 `-std=c++98`）。GCC 6.4 仅作仓库源码对照（`third_party/gcc-6.4/`），未实机运行。
- T0/T1 依赖（lead 已完成 task-161/162，本任务只读引用，不改共享平台头）：`override_spec.hpp` 经 `platform.hpp:51` 聚合，move 目录不直接 include、不使用 T0 宏；`run_negative_tests.py` 支持 `NEG-STD: c++14`（本任务新增负向使用）。
- 1.1.6 基线事实（未改，摘录）：`tag<T>` 类 `:434`（构造 `:447/:461/:475`、`get()` `:470`、`mutable _M_ptr` `:479`），`tag<void>` 占位 `:488`（私有默认构造 `:491`），`rvalue<T>` `:498`（`public :500` / `private :656`，`make_rvalue` `:698/:705`），`move_traits_base` `:400`/`move_traits` `:423`，`is_tag` `:688`/`is_rvalue` `:691`；`move` 11 载（`:733/:755/:765/:774/:784/:787/:790/:793` 等），`move_if_noexcept` `:876/:884`，`fwd` `:907/:913/:919`，`forward` `:925/:931/:937`，`swap` `:1197/:1208`，`exchange` `:1227/:1327`；`move.hpp` 仅直接 include `noexcept_spec.hpp`（`:11`）与 `platform.hpp`（`:52`），`override_spec.hpp` 仅经 `platform.hpp` 间接聚合；`swap`/`exchange` C++14 非 constexpr、`exchange` 实现含赋值/地址比较与 tag 分支（1.1.6 已审，1.1.7 不重开）。

## 2. 审计：公开多态类 / 内部类 / override / final / 虚析构 / 访问控制 / 异常规范

### 2.1 方法与原始证据

1. `grep -rnE '\b(virtual|override|final)\b' include/cxx14/move/` → **0 行**（含注释；即无虚函数、虚析构、`override`/`final` 关键字，也无 `virtual` 继承）。
2. `grep -rn 'CXX14_DETAIL_OVERRIDE\|CXX14_DETAIL_FINAL\|CXX14_DETAIL_IS_FINAL' include/cxx14/move/` → **0 行**（T0 宏在 move 无站点）。
3. `grep -n 'override_spec' include/cxx14/detail/platform/platform.hpp` → `:51`（T0 由平台聚合头统一引入）；move 目录无直接 include。
4. GCC 6.4 源码对照：`third_party/gcc-6.4/include/c++/6/bits/move.h` 与 `utility` 中 `virtual|override|final` **0 处**（与 std 的 move 族无多态类一致）；`third_party/gcc-6.4/include/c++/6/type_traits:716` 为 `integral_constant<bool, __is_final(_Tp)>`；本库 `include/cxx14/type_traits/type_traits.hpp:32`/`:5657` 明确 `is_final` 为 C 类不提供。
5. 公开类型盘点：`move_traits_base` `:400`、`move_traits` `:423`、`tag<T>` `:434`、`tag<void>` `:488`、`rvalue<T>` `:498`、`is_tag` `:688`、`is_rvalue` `:691`；自由函数见 §1 行号；公开面 **0 个** `class`/`struct` 带虚函数或虚析构，**0 个** `virtual` 基类，**0 个** `final` 类。
6. 继承关系：全目录唯一公开继承为 `class rvalue : public tag<T>`（`:498`，公开、非虚、非 final）；`rvalue` 用于 `tag<T>` 转换与 `is_tag<rvalue<T>>` 判定（`move_detail::is_tag_impl<rvalue<T>>` `:112`），无多态意图。无模板派生用户类型、无空基类/EBO 包装。
7. 访问控制（`grep -n 'private:\|protected:\|public:'`）：`tag<T>` 私有 typedef 段 `:436`、公开构造/`get()` `:442-470`、`protected:` `:472`（存储构造 `:475` + `mutable _M_ptr` `:479`）；`tag<void>` `private:` 默认构造 `:490-492`（占位不可构造，供 functional `bind<void>` 的 SFINAE 淘汰，见 1.1.6 注释与 functional 模块）；`rvalue<T>` `public:` `:500`、`private:` `:656`；`move_detail` 内部类型段 `:188/:190`。无 public 数据成员泄漏。
8. 异常规范：`move`/`move_if_noexcept`/`fwd`/`forward` 与 `tag` 构造均按 `CXX14_DETAIL_NOEXCEPT` 展开（`:447/:461/:475`、`:733/:755/:765/:774/:784/:787/:790/:793`、`:876/:884`、`:907/:913/:919`、`:925/:931/:937`）；`tag`/`rvalue` 无用户析构，隐式析构不抛（成员为标量指针/`bool`/对齐存储；C++11+ 隐式 noexcept）；`tag<void>` 私有构造有意不标（`:486` 注释）；`swap`/`exchange` 的异常规范属 1.1.6 已审范围（非虚、非异常类层次），1.1.7 不重开。
9. 严格档 `-Wsuggest-override` 探针：对 5 个 move cxx14 TU + `xintegration_move_chain_test.cpp` 以 g++/clang++ 严格档（`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override`）编译，**全部 rc=0、0 告警**（见 §4.4/§7）。
10. 头文件冒烟：`#include <cxx14/move/move.hpp>` 最小消费者（`tag<int>`/`tag<S>`/`move`/`rvalue<S>`）在 g++/clang++ × C++98/C++11/C++14/C++17 严格档 **8/8 rc=0、0 告警**。

### 2.2 逐项结论

| # | 审计项 | 证据/行号 | 结论 |
|---|---|---|---|
| 1 | 公开多态类（6 个候选：functional/error/concurrency） | `grep` 0 行；公开类型盘点 §2.1.5 | **不适用**：move 0 个多态类 |
| 2 | 公开虚函数/虚析构/纯虚 | `grep` 0 行 | **不适用**：0 站点 |
| 3 | `virtual`/`override`/`final` 关键字/记号 | `grep` 0 行（含注释） | **不适用**：0 站点 |
| 4 | `override` 覆盖位点（24 声明点/37 告警清单） | move 0 站点；`-Wsuggest-override` 0 告警 | **不适用** |
| 5 | 用户 `final` 类型与库头交互 | 无模板派生用户类型；新 TU `FinalCarrier final` 经 `tag`/`rvalue`/`move`/`swap`/`exchange` 正常（`move_cxx14_virtual_final_test.cpp:402`） | **通过** |
| 6 | 内部类 `final` 候选（6 个在 smart_ptr/future） | move 无内部类派生用户类型；无 final 候选 | **不适用** |
| 7 | EBO/空基类/`__empty_not_final` 类 P0 | 无空基类模板、无 EBO 包装（`tag` 持 `_M_ptr`、`rvalue` 持对齐存储） | **不适用** |
| 8 | 继承关系 | 唯一公开继承 `rvalue<T> : public tag<T>` `:498`（公开、非虚、非 final） | **合规**（既有载体设计） |
| 9 | 访问控制 | `tag` 私有 typedef `:436`、protected 存储构造 `:475` + `mutable _M_ptr` `:479`；`tag<void>` 私有构造 `:491`；`rvalue` private `:656` | **合规**；`tag<void>` 不可构造由负向 #15 锁定 |
| 10 | 异常规范 | 公开入口 `CXX14_DETAIL_NOEXCEPT`（§2.1.8）；`tag<void>` 私有构造不标 `:486` | **合规**；无虚析构/异常类层次 |
| 11 | `CXX14_DETAIL_OVERRIDE/FINAL/IS_FINAL` 落点 | move 0 引用；`platform.hpp:51` 聚合 | **无站点**，不破坏 C++98 |
| 12 | `-Wsuggest-override` | 5 cxx14 + integration（两编译器）0 告警 | **通过** |
| 13 | C++98 严格档兼容 | 8/8 冒烟；unit 12 主 TU + 1 辅助 TU / 113 TEST PASS（§7） | **合规** |
| 14 | 1.1.6 B-1 载体边界是否误报 | `tag`/`rvalue` 非字面类型、`mutable`、`addressof` 非 constexpr（1.1.6 报告 B-1）；1.1.7 无新触发 | **保持 B 边界，不报回归** |

## 3. P0 判定与修复

- **P0 = 0**；**P1 = 0**；**库文件修复 0 行**（`git diff HEAD -- include/cxx14/move/` 为空）。理由：
  1. 结构性无站点：`virtual`/`override`/`final` 记号 0 处、公开多态类 0 个、虚析构 0 个、`override` 覆盖 0 处、模板派生/EBO 0 处；不存在需要补 `virtual`/`override`/`final`/虚析构的声明点。
  2. T0 宏在 move 0 引用：不存在“C++14 被清空/破坏 C++98”的暴露面；`override_spec.hpp` 仅经 `platform.hpp` 聚合，C++98/11/14/17 冒烟与 unit 严格档均通过。
  3. 用户 `final` 类型交互：库不派生用户类型、不把用户类型当基类；`tag`/`rvalue` 仅持有/取址/窃取，`FinalCarrier final` 场景正常（新 TU `:402`）。
  4. 1.1.6 B-1 保持：`move` 非平凡左值返回 `tag<T>`、`fwd`/`forward` 的 tag/rvalue 入口、`tag`/`rvalue` 载体链、`mutable _M_ptr`/`_M_live` 与非 constexpr `addressof` 均为 1.1.6 已登记的 C++98 载体边界，非本轮回归；未把它们误报为 P0 或强行改写。
- 无 P0 修复项，因此无库头 diff、无基线红→绿探针（与 tuple/functional 不同；move 的“红”仅表现为 `-Wsuggest-override` 若存在虚覆盖缺口，而实际 0 告警）。

## 4. 测试变更

### 4.1 新增 `tests/cxx14/move/move_cxx14_virtual_final_test.cpp`（429 行 / 3 TEST / 64 条 `static_assert` / 92 条 `EXPECT_*`/`ASSERT_*`）

- 依赖：`<cxx14/move/move.hpp>`、gtest、`<cstddef>`/`<type_traits>`/`<utility>`；无 `#if`/平台宏/配置宏/内部名/`using namespace`（铁面规则；`test_purity --module move` 16 FAIL 0）。
- 编译期证据（`static_assert` 64 行，含 `:45` 的 C++14 模式自检 `sum_to_seven()` 与 63 条真断言）：
  - 公开类别 `tag<int>`/`tag<void>`/`rvalue<int>`/`move_traits<int>`/`is_tag<int>`/`is_rvalue<int>`：`!is_polymorphic`、`!has_virtual_destructor`、`!is_abstract`、`!is_final`、`is_nothrow_destructible`（非多态/无虚析构/非 final 的结构性证据）；
  - 继承：`rvalue<int>` 公开继承 `tag<int>`（`is_base_of`、`is_convertible<rvalue<int>*, tag<int>*>`、`!is_convertible<tag<int>*, rvalue<int>*>`）、`is_tag<rvalue<int>>`；
  - 访问控制：`tag<void>` 不可默认构造（`!is_default_constructible`）、`tag<int>` 仅接受非 const 左值（`!is_constructible<tag<int>, int&&>` 等）；`tag<const int>`/`tag<Animal>` 的 cv/上行转换；
  - 异常规范：`move_traits<int>::nothrow_move == 0`、`move_traits<Tracked>::nothrow_move == 1`。
- 运行期证据：
  - `:237 TEST(MoveCxx14VirtualFinal, PublicTypesAreNonPolymorphicLikeStdOracle)`：载体/函数与 std oracle 行为对拍（`move`/`move_if_noexcept`/`swap`/`exchange`、`tag.get()` 引用可写、`tag<const int>`、Animal/Dog 上行、数组 move、`rvalue` 构造/转基类/release/empty/`new int` 接管、Tracked 载体）；
  - `:284 TEST(MoveCxx14VirtualFinal, PublicTypesRemainDerivableAndAccessible)`：`rvalue` 公开继承 `tag` 与上行、`tag<void>` 不可构造、`tag<int>` explicit 边界、`tag<Derived>→tag<Base>`、`is_tag`/`is_rvalue`；
  - `:402 TEST(MoveCxx14VirtualFinal, UserOverrideAndFinalWorkAfterInclude)`：include 后用户 `UserBase`/`UserFinal final`/`UserOther`/`FinalCarrier final` 的 `override`/`final`/虚析构/虚派发/基类指针 delete/`swap`/`rvalue`/`tag` 全部正常。
- 统计：`static_assert` 64 行（1 自检 + 63 真断言）；`EXPECT_EQ` 47、`EXPECT_FALSE` 30、`EXPECT_TRUE` 13、`ASSERT_EQ` 1、`ASSERT_TRUE` 1（合计 92）；3 TEST；0 跳过/放宽/条件编译。

### 4.2 新增负向 3 条（`tests/negative/move/`，均 `NEG-STD: c++14`）

| 文件 | 行数 | 形态 | `NEG-EXPECT`（跨编译器） | 诊断 |
|---|---|---|---|---|
| `neg_move_tag_not_polymorphic.cpp` | 22 | `dynamic_cast<void*>(&t)`，`t` 为 `tag<int>` | `not polymorphic` | g++ `cannot 'dynamic_cast' ... (source type is not polymorphic)`；clang++ `'cxx14::tag<int>' is not polymorphic` |
| `neg_move_rvalue_not_polymorphic.cpp` | 22 | `dynamic_cast<void*>(&r)`，`r` 为 `rvalue<int>` | `not polymorphic` | g++ 同形；clang++ `'cxx14::rvalue<int>' is not polymorphic` |
| `neg_move_tag_void_ctor_private.cpp` | 20 | `tag<void> t;` | `is private within this context\|calling a private constructor` | g++ `‘cxx14::tag<void>::tag()’ is private within this context`；clang++ `calling a private constructor of class 'cxx14::tag<void>'` |

- 三条均不引用 `_Sp_*`/内部名；`dynamic_cast` 非多态错误（`[expr.dynamic.cast]`）与私有构造诊断直接锁定“载体无虚函数/无虚析构/不可构造”，不依赖实现定义行为。
- `tests/negative/move/` 合计 **15 条**（既有 12 条保持默认 C++98 口径，未删/未弱化 + 新增 3 条 C++14）。

### 4.3 既有测试重跑（未改动，仅回归证据）

- `tests/cxx14/move/` 4 个既有 TU / 15 TEST：g++/clang++ 严格档直接编译运行全 PASS（a_review 2、constexpr 5、noexcept 7、std_swap 1）；
- `tests/unit/move/` 12 主 TU + 1 辅助 TU / 113 TEST：独立 CMake 构建并 `ctest` 全 PASS；
- `tests/integration/xintegration_move_chain_test.cpp` 1 TU / 2 TEST：g++/clang++ 严格档 PASS；
- 负向既有 12 条：`run_negative_tests.py --module move` 全 PASS（两编译器）。

### 4.4 探针与原始输出（`/tmp/cxx14-117-worker5`，不入库）

- 严格档编译（新 TU，两编译器）：`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override -Iinclude -isystem third_party/googletest/include -c ...` → rc=0、0 告警；链接独立 gtest 库运行 → `[  PASSED  ] 3 tests.`（两编译器）。
- 负向诊断原始输出：`/tmp/cxx14-117-worker5/mv_strict/` 探针（与 §4.2 表一致）；g++/clang++ 均在 `move.hpp:491`（`tag<void>::tag()`）与 `move.hpp:434`/`:498` 相关源类型处报错，`NEG-LINE` 定位用例内 `main` 语句。
- 头文件冒烟（正确消费者）：g++/clang++ × C++98/C++11/C++14/C++17 严格档 8/8 rc=0、0 告警。

## 5. B 类边界与 C 类（登记，不改）

| 编号 | 类别 | 内容 | 依据 | 处理 |
|---|---|---|---|---|
| B1 | B | C++98/C++11 档无 `override`/`final` 关键字（T0 宏空展开）；本库只承诺 C++14 档语义 | `override_spec.hpp`；范围 §4.2/§4.5 | 登记；move 0 引用 T0 宏，无影响 |
| B2 | B | move 载体 `tag<T>`/`rvalue<T>` 为 C++98 兼容载体：非字面类型（`mutable _M_ptr` `:479`、`_M_live`、`addressof` 非 constexpr），1.1.6 B-1 已登记 | 1.1.6 报告 §4/§5；`move.hpp:479/:678` | 保持；不误报为 1.1.7 回归 |
| B3 | B | `rvalue<T> : public tag<T>` 公开非虚继承（`is_tag<rvalue<T>>` 与 tag→rvalue 转换依赖）；`tag<void>` 私有默认构造占位不可构造（functional `bind<void>` SFINAE 依赖） | `move.hpp:498/:488-492`；1.1.6 注释 | 保持；非多态、非 final；负向 #15 锁定 `tag<void>` 不可构造 |
| B4 | B | 非多态 `dynamic_cast` 与私有构造诊断措辞随编译器 | §4.2 两编译器原始诊断 | 负向 `NEG-EXPECT` 用 `not polymorphic` / `is private within this context\|calling a private constructor` 跨编译器匹配 |
| B5 | B | GCC<4.7 无 `__is_final`，T0 回退为 0；move 不引用 `CXX14_DETAIL_IS_FINAL` | `override_spec.hpp`；GCC 6.4 `type_traits:716` | 登记；move 无 final 判定需求 |
| C1 | C | `is_final` 公开类型特征不提供（`__is_final`/`CXX14_DETAIL_IS_FINAL` 仅内部入口） | `type_traits.hpp:32/:5657`；范围 §4.4/§4.5；task-133 决策 (c) | 明确不提供；move 0 引用 |
| C2 | C | `override`/`final` 关键字在 C++98/C++11 档不提供（T0 宏空展开） | `override_spec.hpp`；范围 §4.2 | 明确不提供；move 0 站点 |

## 6. P1 / P2 与文档交接

- **P1**：无。
- **P2-1（已做）**：新增 C++14 正例 TU（`move_cxx14_virtual_final_test.cpp`）与 3 条 C++14 负向，补齐“move 公开面无多态/无虚析构/无 final、`tag<void>` 不可构造、用户 final 类型交互正常”的可执行证据。
- **P2-2（已做）**：`docs/test-contract/move.md` 同步（+21/−5，214→230 行）：§0 测试目录/契约维护/完成状态计数（cxx14 5 TU / 18 TEST、负向 15 条、integration 1 TU / 2 TEST）；§3 标题 12→15 条、运行行 15/15、追加负向 #13–#15 与表后注；文末追加 `## 11. 1.1.7 virtual/override/final 属性审查（task-178，worker-5）`；§1 契约行/CONTRACT 标记/§7 历史清单未改；契约对账 `check_contract_refs --module move` 5/5 PASS（133 标记/17 文件/30 A-B 行）。
- 1.1.6 报告 `docs/验证/1.1.6/move.md` 保持历史原样（未改）；本报告为 1.1.7 唯一新增文档。
- 交接：move 无库头改动、无共享平台改动；后续如调整 `tag`/`rvalue` 载体或 `tag<void>` 占位，需同步 functional（`bind<void>` SFINAE）与契约 #25–#28。

## 7. 验证与证据（真实执行）

| 验证 | 命令/方式 | 结果 |
|---|---|---|
| 新 TU 严格档编译（两编译器） | `g++/clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override -Iinclude -isystem third_party/googletest/include tests/cxx14/move/move_cxx14_virtual_final_test.cpp <libgtest117.a> -lpthread` | rc=0，0 告警，两编译器均 `[  PASSED  ] 3 tests.` |
| move 相关 cxx14 + integration 严格档（两编译器） | 同上对 5 个 cxx14 TU + `xintegration_move_chain_test.cpp` 逐文件编译并运行 | 编译 12/12 rc=0、0 告警；运行 6/6 二进制 PASS（2+5+7+1+3+2 = **20 TEST**） |
| 独立 CMake 构建 | `cmake -S . -B /tmp/cxx14-117-worker5/cmake -DBUILD_TESTING=ON -DCXX14_BUILD_TESTS=ON -DCXX14_ENABLE_INFRA_TESTS=OFF -DCMAKE_CXX_COMPILER=g++`；`cmake --build ... -j4 --target <18 个 move 目标>` | configure rc=0；构建 rc=0、0 error（18 目标：5 cxx14 + 12 unit + 1 integration） |
| 独立 CMake 测试 | `ctest --test-dir /tmp/cxx14-117-worker5/cmake -R 'cxx14_test_(cxx14_move_\|unit_move_\|integration_xintegration_move_chain)' --output-on-failure` | **18/18 PASS**，rc=0（18 目标 / **133 TEST**：cxx14 18 + unit 113 + integration 2） |
| 负向（g++） | `python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 4 --module move --gate` | rc=0，**15 项 FAIL 0** |
| 负向（clang++） | 同上 `--cxx clang++` | rc=0，**15 项 FAIL 0** |
| 头文件冒烟 | g++/clang++ × C++98/C++11/C++14/C++17 严格档编译最小消费者 | 8/8 rc=0、0 告警 |
| 测试纯净度 | `python3 tools/test_purity.py --repo . --module move --gate` | 16 项 FAIL 0 |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module move` | 5 项 FAIL 0（133 标记/17 文件） |
| 测试包含粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（1305 条 cxx14 include，0 违规） |
| 版权头 | `python3 tools/check_license_headers.py --repo .` | bad=0（1016 文件） |
| 平台/布局门禁 | `python3 tools/platform_guard.py --repo .`；`python3 tools/check_layout.py --repo .` | 10 项 FAIL 0；布局合规 PASS |
| diff 检查 | `git diff --check`；`git diff HEAD --stat -- include/cxx14/move/` | rc=0；库头 diff 为空 |

- 未执行/边界：GCC 6.4 仅源码对照未实机运行；MSVC/三机六机未运行；全量 `build-1.1.6`/全量 `ctest` 未重跑（独立构建只构建 move 相关 18 目标）；`-Wsuggest-override` 仅作报告探针（未进全局 flags）；`coverage_report.py` 未运行（1.1.7 不要求）。

## 8. 跨模块、风险与交接

- **工作树**：本任务基线 `ver117/integration @ e282d19b` + T0/T1（lead task-161/162）+ 其他 worker 并行未提交改动；本人写域仅 move 相关 5 个文件（3 负向 + 1 cxx14 测试 + 契约）+ 1 报告，未触碰共享平台/根文档/CMake/tools/version。工作树结束时含其他模块未提交改动（非本人）。
- **T0/T1 依赖**：`override_spec.hpp` 与 `NEG-STD: c++14` 已由 lead 落盘；本任务只读引用；`override_spec.hpp` 的 `CXX14_DETAIL_IS_FINAL` 在 move 0 引用。
- **任务描述中的 `unique_ptr` 归属**：`unique_ptr`/`shared_ptr` 等智能指针在 `include/cxx14/smart_ptr/`，属 smart_ptr 模块写域（1.1.7 由 smart_ptr 任务审查）；move 模块自身不含智能指针类，本报告未越界审计/修改 smart_ptr 头。
- **跨模块依赖**：`tag<void>` 私有默认构造为 functional `bind<void>` SFINAE 依赖（1.1.6 注释 `:486`；负向 #15 锁定其不可构造）；若 functional 调整 `bind<void>` 淘汰机制，需同步复核本负向。`rvalue<T> : public tag<T>` 为公开继承设计，`is_tag` 特化依赖；无 EBO 空基类，tuple 的 `__empty_not_final` 类 P0 不适用于 move。
- **1.1.6 语义保持**：库头 0 改动，1.1.6 的 constexpr/auto/返回类型与异常规范结论原样有效；B-1 载体边界保持登记、未误报回归；`swap`/`exchange` 非 constexpr/异常规范属 1.1.6 已审，1.1.7 不重开。
- **残余风险**：①未在 GCC 6.4 实机/三机六机/MSVC 验证，仅 g++ 15.2.0 + clang++ 22.1.2；②负向正则依赖两编译器诊断措辞（已用双编译器验证；新编译器可能需扩正则）；③`-Wsuggest-override` 为探针非门禁；④`tag<void>` 私有构造与 `rvalue` 公开继承为既有设计边界，若未来重构需重新审计访问控制/继承面。
- **交接 lead**：move 无共享文件改动；契约计数已对齐；报告与测试已落盘。如需统一收口，可将本报告 §5 B1–B5/C1–C2 纳入 1.1.7 总表。

## 9. 结论

move 模块 1.1.7 审查结论：**P0 = 0（结构性无站点）、P1 = 0、P2 = 2（已闭环）、B 类 5 项、C 类 2 项**；库文件 0 改动；新增 1 个 C++14 正例 TU（3 TEST / 64 `static_assert` / 92 断言）与 3 条 C++14 负向；独立构建 move 相关 18 目标 / 133 TEST、负向 15/15（两编译器）、`-Wsuggest-override` 0 告警、门禁全 PASS。move 的 `virtual`/`override`/`final` 面为“无站点”结构性合规，1.1.6 的 constexpr/载体 B-1 边界保持不回归；无阻塞项移交 lead。
