# tuple 模块 1.1.7 审查报告（virtual/override/final）

- 模块：tuple（公开聚合头 `include/cxx14/tuple/tuple.hpp`：`tuple`、`_Head_base`/`_Tuple_impl`、`get`、`make_tuple`/`tie`/`forward_as_tuple`/`tuple_cat`、比较六件套、`ignore`、`piecewise_construct`、pair 互操作）
- 任务：`task-172`（owner worker-5，1.1.7 审查线程池；顺序 task-172 tuple → task-169 functional → task-178 move）
- 分支 / 基线提交：`ver117/integration` @ `e282d19b5fba33c2fce4a8ba4a09daaf740e40f1`（只读基线；未 commit / 未切分支 / 未建 worktree）
- 审查日期：2026-12-21
- 工作树基线：`git status --short` 显示 1.1.7 启动后 T0/T1（`override_spec.hpp`、`platform.hpp`、`run_negative_tests.py`）与其它 worker 模块已有并发改动；本任务仅改/新增下列 5 个文件：
  - `include/cxx14/tuple/tuple.hpp`（+5 / −2；4437 → 4440 行）
  - `tests/cxx14/tuple/tuple_cxx14_final_test.cpp`（新增，282 行，4 TEST / 13 `static_assert`）
  - `tests/negative/tuple/neg_final_class_inheritance_rejected.cpp`（新增，16 行，`NEG-STD: c++14`）
  - `docs/test-contract/tuple.md`（同步 §0/§1/§3/§6/§7/§8 + 新增 §12；275 → 306 行）
  - `docs/验证/1.1.7/tuple.md`（新增，本报告）
- 独立构建/验证目录：`/tmp/cxx14-117-worker5`（未使用共享 `build-1.1.6`；gtest 1.8.1 以 `-isystem third_party/googletest/include -isystem third_party/googletest` 引入，避免严格档被 gtest C++98 头告警污染；对象 `gtest-all.o`/`gtest_main.o`）。

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **1**：`__empty_not_final` 未识别 final 空元素，`_Head_base<Idx,T,true>` 直接继承用户 final 空类 → 库头硬错误 | 已修复：`tuple.hpp:7` include T0 `override_spec.hpp`；`tuple.hpp:884` 增 `!CXX14_DETAIL_IS_FINAL(_Tp) &&`；final 空元素按成员存储（不 EBO），非 final EBO 不变；红→绿证据见 §3 |
| **P1 / P1-B** | **0** | 无 C++98 可近似未做项；无 B 级降级处理 |
| **P2** | **0** | 文档/测试同步随本任务完成（契约 §12 + 本报告 + 负向/正向用例）；`docs/验证/1.1.6/tuple.md` 为历史快照不回改 |
| **B 类边界** | **1 新增（B-2/K9）** | C++98 无 `final` 关键字：`CXX14_DETAIL_IS_FINAL` GCC<4.7 回退 0、现代 GCC/Clang C++98 模式对普通空类恒 0，行为与 1.1.6 一致；C++11 档 `CXX14_DETAIL_FINAL` 空（B-8），`__is_final` 可用（§5） |
| **C 类（明确不提供）** | 1 | `is_final` 维持 C 类不提供（lead 已确认）；由 T0 `CXX14_DETAIL_IS_FINAL` 内部入口供 EBO/类型特征使用；tuple 无公开 `is_final` 接口、无公开多态类、无 override 站点、无内部 final 候选 |

- **P0 判定依据**：用户写 `struct FEmpty final {};`（C++14 语言语义，标准 [class.derived]/1）作 `tuple<FEmpty, int>` 元素时，库内部 EBO 基类 `_Head_base<0, FEmpty, true> : public FEmpty` 触发“不能从 final 类派生”硬错误——用户无法使用符合标准的 tuple 组合；修复前探针（`/tmp/cxx14-117-worker5/probe_p0_before.cpp`，含旧头快照 `/tmp/cxx14-117-worker5/before/include`）在严格档实测：g++ `tuple.hpp:1025:8: error: cannot derive from 'final' base 'FEmpty' in derived type 'cxx14::_Head_base<0, FEmpty, true>'`，clang++ `tuple.hpp:1025:47: error: base 'FEmpty' is marked 'final'`。
- **范围对照**：`接口属性审查范围.md` §4.2 tuple 项（`tuple.hpp:867-881/1025`）P0 候选命中；6 个公开多态类（functional/error/concurrency）与 6 个内部 final 候选（smart_ptr/future）均不在 tuple；`-Wsuggest-override` tuple 0 条。
- **验证概览**：新 TU 4/4 PASS（g++ 与 clang++ 严格档）；负向 22/22 PASS（g++ 与 clang++，含新 `NEG-STD: c++14` 文件）；既有 unit 13 TU/88 TEST、cxx14 7 TU/28 TEST、regression 4 TU/15 TEST 直跑全 PASS（g++/clang++ 严格档）；header-only 10/10；purity 16/16、契约 5/5（97 标记/13 文件）、test_includes/license 门禁 PASS、`git diff --check`（tuple 写域）rc=0；`platform_guard.py` 10/10 PASS（FAIL 0；1.1.7 收尾复核：`CXX14_DETAIL_FINAL` 已由 smart_ptr/future 使用，§8 历史登记）。

## 1. 范围、口径与基线

- 依据：`接口属性审查范围.md` §4（属性族 `virtual`/`override`/`final` 及适用项；§4.2 模块映射表 tuple 行）、§4.4 内部类 final 候选、§4.5 共享任务拆分；`docs/1.1.7计划书.md` §1（`tuple` 任务行）、§3（T0/T1 前置）、§5（报告模板）、§6（验收/严格档/负向/C++14 对拍/不写宿主 std 实现定义差异）；`docs/铁面测试规范.md`；`tests/cxx14/README.md`。
- 审查口径（沿 brief）：**P0** = 公开多态类虚析构缺失/异常规范错误、纯虚未实现、覆盖签名/返回型/异常规范错误、`override` 未生效、`CXX14_DETAIL_OVERRIDE/FINAL` 在 C++14 被清空或破坏 C++98/严格档构建、用户 final 触发库头硬错误（tuple EBO 等）、C++98/严格档回归；**P1** = C++98 可近似但本轮未做；**B** = C++98/平台载体边界，不写 A；**P2** = 测试/契约/文档；**C** = 明确不提供。
- 基线环境：宿主 `g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0` 与 `clang++ 22.1.2`；严格档统一 `-O2 -Wall -Wextra -Werror -pedantic-errors`（C++98 unit/regression 用 `-std=c++98`，cxx14 用 `-std=c++14`）。GCC 6.4 仅仓库源码 `third_party/gcc-6.4/include/c++/6/tuple`（及 `bits/stl_pair.h`/`bits/utility.h`）对照，未实机。
- T0/T1 依赖（lead 已完成，task-161/162，本任务只读引用）：
  - `include/cxx14/detail/platform/compiler/override_spec.hpp`：`CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL`（仅 C++14+ 展开为 `override`/`final`；C++98/C++11 为空，B-8 宏口径）与 `CXX14_DETAIL_IS_FINAL(_Tp)`（GCC<4.7 回退 0，否则 `__is_final(_Tp)`）；由 `include/cxx14/detail/platform/platform.hpp:51` include。
  - `tools/run_negative_tests.py`：支持 `NEG-STD: c++14`（`STD_RE`，缺省 `c++98`），自动对拍 `-std=c++14`。
- 1.1.6 已发布语义保持：`make_tuple` 的 `__make_tuple_forward`/`ignore` LWG 2773/292 处 `CXX14_DETAIL_CONSTEXPR`/`piecewise_construct` 常量对象全部未动；本次 `tuple.hpp` 净改动仅 +3 行（include、注释、`__empty_not_final` 条件）。

## 2. 审计：公开多态类 / 内部类 / override / final / 虚析构

### 2.1 方法与证据

1. 头文件全量 grep：`grep -nE 'virtual|override|final' include/cxx14/tuple/tuple.hpp` → **0 行**（1.1.7 修复前后均 0；`final` 仅出现在 C++14 用户类型语义与注释，不出现关键字站点）。tuple 内部类（`_Tuple_impl`、`_Head_base`、`_Tuple_alloc`、`__tuple_compare`、`_Swallow_assign`、`__make_tuple_forward` 等）全部为非多态值类型，无虚函数、无虚析构、无继承体系。
2. 公开类清单（头文件 `class`/`struct` 公开面）：`tuple`（值类型，无 `virtual` 成员）、`tuple<>`、`tuple_size`/`tuple_element`/`tuple_element<I, tuple<...>>`、`piecewise_construct_t`（空标签）、`_Swallow_assign`（实现细节）。**0 个公开多态类** → 无“公开多态类虚析构缺失/异常规范”P0 面。
3. 内部 final 候选（范围 §4.4）：仅 smart_ptr `_Sp_ebo_helper`/`_Sp_counted_base_impl`/`_Sp_counted_deleter`（3）与 future `__future_base::_State_baseV2`/`_Task_state_base`/`_Async_state_commonV2`/`_Deferred_state`/`_Task_state`（5）；**tuple 0 个**（`_Head_base`/`_Tuple_impl` 为公开模板实现件，不标 final，用户可特化/派生既有语义由 A 类契约保持）。
4. `-Wsuggest-override`：tuple-only TU（仅 `#include <cxx14/tuple/tuple.hpp>`，含 C++14 final 探针）0 条；umbrella 伞头 0 条（1.1.7 收尾实测；收尾前 9 条均非 tuple，§8 历史登记）。
5. final 类型作为 **tuple 元素**（用户侧 final 类）是范围 §4.2 tuple 行点名的 P0 面，已修复并覆盖正向/负向（§3/§4）。

### 2.2 逐项结论

| # | 审计项 | tuple 现状 | 结论 |
|---|---|---|---|
| 1 | 公开多态类虚析构/异常规范 | 0 个公开多态类 | 无 P0（不适用） |
| 2 | 公开类 `override` 补标 | 0 个虚函数/0 处 override | 无 P1（不适用） |
| 3 | 内部类 `final` 标定 | 0 个内部 final 候选 | 无写域冲突/无跨模块依赖 |
| 4 | 用户 final 空类作 tuple 元素（EBO） | 修复前库头硬错误（P0）；修复后不 EBO、可构造/拷贝/比较/`get`/`make_tuple` | **P0-1 已修复** |
| 5 | `CXX14_DETAIL_IS_FINAL` 入口 | tuple 为使用方之一（`tuple.hpp:884`）；不新增平台宏 | 依赖 T0，无需共享改动 |
| 6 | `-Wsuggest-override` | tuple 0 条；伞头 0 条（1.1.7 收尾实测；收尾前 9 条属 functional/concurrency） | 已闭环（§8 历史登记） |
| 7 | `is_final` 类型特征 | 不提供公开 `is_final`（C 类，lead 确认）；T0 `CXX14_DETAIL_IS_FINAL` 内部可用 | C 类明确不提供，P2=0 |
| 8 | C++98 载体 | `final` 关键字 C++98 非法；`CXX14_DETAIL_IS_FINAL` 回退 0；非 final 空类 EBO 与 1.1.6 相同 | B-2/K9 登记（§5） |
| 9 | C++11 档 | `CXX14_DETAIL_FINAL` 空（B-8 宏口径）；`__is_final` 可用（探针验证） | 无回归；B-8 既有 |
| 10 | 1.1.6 语义保持 | 292 `constexpr`/`make_tuple`/`ignore`/`piecewise` 未动；既有测试全绿 | 无回归 |

## 3. P0 修复：final 空元素 EBO 守卫

### 3.1 现象与根因

- 用户代码（符合 C++14）：
  ```cpp
  struct FEmpty final {};
  cxx14::tuple<FEmpty, int> t{};   // 修复前：库头编译错误
  ```
- 根因：`tuple.hpp:881-887` 的 `__empty_not_final<_Tp>` 只判 `is_class && !const && !volatile && __is_empty_non_tuple`，未排除 `final` 类；`_Head_base<_Idx, _Tp, true>`（`tuple.hpp:1025`）对空元素启用 EBO 时 `: public _Head` 直接继承 `_Tp`，final 类不可作基类 → 库头实例化失败（硬错误，用户无法通过标准写法组合 tuple）。
- 同类风险面（范围 §4.1 P0 第 5 条）：hashtable EBO、allocate_shared、throw_with_nested；本轮 tuple 写域内修复，其它模块由其 worker/lead 处理（§8 登记）。

### 3.2 修复内容（`include/cxx14/tuple/tuple.hpp`）

1. `tuple.hpp:7`：`#include <cxx14/detail/platform/compiler/override_spec.hpp>`（T0 入口，不复制 `__is_final` 判定；`platform.hpp` 先于 tuple 的 include 链在 header-only TU 亦可用——实测）。
2. `tuple.hpp:866` 注释更新：EBO 仅对非 final 空类启用。
3. `tuple.hpp:881-887`：
   ```cpp
   struct __empty_not_final
       : integral_constant<bool, is_class<_Tp>::value && !is_const<_Tp>::value &&
                       !is_volatile<_Tp>::value &&
                       !CXX14_DETAIL_IS_FINAL(_Tp) &&
                       __is_empty_non_tuple<_Tp>::value>
   {};
   ```
   - C++11+：`__is_final(_Tp)` 为真则 false → `_Head_base` 走成员存储（不继承）；非 final 空类保持 EBO。
   - C++98：`CXX14_DETAIL_IS_FINAL` 回退 0（无 `final` 语义，行为与 1.1.6 相同）。
   - 不改 `_Head_base`/`_Tuple_impl` 结构（8 个元数特化经 `__empty_not_final<_T0>::value` 自动生效），不新增公开接口，不改 `tuple` 布局契约的非 final 形态。
4. 未改：`functional`/`future`/`memory` 与任何共享平台头/工具/CMake/根文档/版本号；未 commit。

### 3.3 语义验证

- 修复后探针（`/tmp/cxx14-117-worker5/probe_final.cpp`、`probe_tuple_final_more.cpp`）在 g++/clang++ `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors` 下编译+运行 rc=0：
  - `sizeof(tuple<FinalEmpty, int>) > sizeof(int)`；`sizeof(tuple<int, FEmpty>) > sizeof(int)`；`sizeof(tuple<FinalEmpty>) > 1`（非 final 空类对照 `sizeof(tuple<Empty,int>) == sizeof(int)`、`sizeof(tuple<Empty>) == 1`）；
  - 与宿主 `std::tuple` 对拍一致：`sizeof(std::tuple<FEmpty,int>) == 8`、`<int,FEmpty> == 8`、`<FEmpty> == 1`、`<Empty,int> == 4`（仅作探针观测，不写进跨平台测试/契约的字节断言）；
  - `tuple<FEmpty, FEmpty>`、`tuple<FinalEmpty, int>` 的默认/拷贝/移动/转换构造，`get`/`tie`/`make_tuple`/`forward_as_tuple`/`tuple_cat`，比较六件套，final 多态类（虚析构 + override）作元素与引用元素均正常；`get<0>` 返回类型 `FinalEmpty&`/`const FinalEmpty&`；`make_tuple(FinalEmpty{}, 1)` 返回 `tuple<FinalEmpty, int>`。
- 语义保持：1.1.6 `tuple_cxx14_constexpr_test` 5 TEST 全 PASS；LWG 2773 的 `ignore` 非 noexcept 断言不变；`make_tuple` 常量求值/`tuple_cat`/比较等既有测试全 PASS。
- 未引入宿主 std 实现定义差异断言；布局测试只用可移植形态（`>`/`==` 相对关系与可构造性）。

## 4. 测试变更

### 4.1 新增 `tests/cxx14/tuple/tuple_cxx14_final_test.cpp`（282 行，4 TEST / 13 `static_assert`）

- `TEST(TupleCxx14Final, FinalEmptyElementsDisableEbo)`：`final_empty_a`/`final_empty_b`（`final` 空类）、`final_empty_tuple : cx::tuple<>`（final 派生自 tuple）、非 final `empty_ok`；静态布局断言（可移植形态）+ 与 `std::tuple` 行为对拍（元素值/`get`/`tuple_size`/构造）。
- `TEST(TupleCxx14Final, FinalElementPositionsCopyAndAssign)`：final 空元素在首/中/尾的默认构造、逐元素构造、拷贝/移动构造与赋值、转换构造、`tuple<>`→final 派生类不 EBO；与 std 对拍值。
- `TEST(TupleCxx14Final, FinalElementComparisonAndFactory)`：`make_tuple`/`forward_as_tuple`/`tie`/`tuple_cat`/比较六件套 + `get<by-type>`；`make_tuple` 推导类型 static_assert。
- `TEST(TupleCxx14Final, FinalPolymorphicAndReferenceElement)`：final 多态类（非 final 基类虚析构 + `override`，避免 `-Wunnecessary-virtual-specifier`）作元素、final 引用元素 `tuple<FinalPoly&, int>`、`get` 引用绑定与多态调用。
- 仅 `#include <cxx14/tuple/tuple.hpp>` + 宿主 `std::tuple` 对拍 + `<type_traits>`/`<utility>`；不引用 `CXX14_DETAIL_*`/`cxx14::detail::` 内部名（purity/includes 门禁 PASS）；`// CONTRACT: tuple:<row>` 标记 9 处（覆盖 row 22/3/10/11/21/14/18/15 等，契约对账 PASS）。
- 严格档 g++ 15.2 与 clang++ 22.1.2 均 0 告警编译，4/4 PASS（`tuple_cxx14_final_test.cpp` 曾因 clang `-Wunused-function`/`-Wunnecessary-virtual-specifier` 调整实现；最终无告警）。

### 4.2 新增 `tests/negative/tuple/neg_final_class_inheritance_rejected.cpp`（16 行，`NEG-STD: c++14`）

- 内容：版权头 + A 类约束说明 + `// NEG-STD: c++14` + `// NEG-EXPECT: cannot derive from .final.|is marked .final.` + `#include <cxx14/tuple/tuple.hpp>` + `struct tuple_neg_final_base final {};` + `struct tuple_neg_final_derived : tuple_neg_final_base {}; // NEG-LINE: final 类不可作基类`。
- 与 tuple P0 同源的 C++14 final 语言语义负向（不引用内部名）；`run_negative_tests.py --cxx g++/clang++ --module tuple` 均 **22 项 PASS、FAIL 0**（`[std=c++14]` 档；`--selftest` 10/10 PASS）。
- 旧 21 条负向未弱化/未删；`NEG-STD` 机制为 T1（lead）已落地，本任务仅登记用例。

### 4.3 既有测试

- `tests/unit/tuple/` 13 TU / 88 TEST（`-std=c++98` 严格档）：g++ 与 clang++ 均 13/13 运行 PASS。
- `tests/cxx14/tuple/` 7 TU / 28 TEST（`-std=c++14` 严格档）：g++ 与 clang++ 均 7/7 运行 PASS（含 1.1.6 constexpr 5 TEST 与 1.1.7 final 4 TEST）。
- `tests/regression/tuple/` 4 TU / 15 TEST（`-std=c++98`）：g++ 与 clang++ 均 4/4 运行 PASS。
- 未删/未弱化/未跳过任何既有测试。

## 5. B 类边界（B-2/K9）与 C 类

- **B-2/K9（新登记）**：C++14 下 final 空元素不参与 EBO——这是避免库头硬错误的必要且标准允许行为（GCC 6.4 `__empty_not_final` 同样排除）；C++98 无 `final` 关键字，`__is_final` 对普通空类在 GCC/Clang 的 C++98 模式恒 0，GCC<4.7 回退 0，行为与 1.1.6 一致；C++11 档 `__is_final` 可用但 `CXX14_DETAIL_FINAL` 空（B-8 宏口径，T0）。教训：不写“final 空元素 EBO”或具体字节数断言；不把宿主 std 字节数当跨平台基准（`std::tuple` 对拍只作探针观测，测试只断可移植形态）。
- 1.1.6 B-1（非平凡可复制类实参经 `tag`/move 载体不可常量求值）保持未变，与 `move` 模块同源；本轮未触碰 `move.hpp`/`tuple` 常量求值路径。`tuple` 1.1.6 的 `make_tuple`/`ignore`/LWG 2773 语义全部保持。
- C 类：`is_final` 明确不提供（不新增公开 `is_final` 接口/不伪装 `false_type`）；T0 `CXX14_DETAIL_IS_FINAL` 为内部实现入口，仅 `tuple.hpp:884` 使用（`grep -c CXX14_DETAIL_IS_FINAL tuple.hpp` = 2：注释 + 条件）。`platform_guard.py` 10/10 PASS（1.1.7 收尾实测；`CXX14_DETAIL_FINAL` 已由 smart_ptr/future 使用，`CXX14_DETAIL_IS_FINAL` 已被 tuple/exception/hashtable 使用）。
- 其它 B 边界：无新增（C++98 无 final、C++11 宏口径、GCC<4.7 回退、>8 元 tuple、allocator-extended、`tuple` 布局/异常规范等 1.1.6 既有边界不变）。

## 6. P1/P2

- P1/P1-B：0（tuple 无公开多态类、无 override 缺口、无 P1 降级项）。
- P2：0 未闭环——本任务已完成契约 §12（含 K9/负向 22 条/测试计数/头部行数；`-Wsuggest-override` 伞头 0 条、platform_guard 10/10 已于 1.1.7 收尾复核）、本报告与正向/负向测试；`docs/验证/1.1.6/tuple.md` 行号引用为历史快照不回改；`docs/验证/1.1.5/tuple.md` 同。
- 跨模块 T0 事项已于 1.1.7 收尾闭环：`platform_guard.py` 10/10 PASS（`CXX14_DETAIL_FINAL` 已由 smart_ptr/future 使用）与伞头 `-Wsuggest-override` 0 条（§8 历史登记）。

## 7. 验证命令与真实结果

环境：`/home/wpx/桌面/tmp/cxx14-111-base`（`ver117/integration` @ e282d19b），独立目录 `/tmp/cxx14-117-worker5`；g++ 15.2.0 / clang++ 22.1.2；gtest 1.8.1 源编译（`-isystem`）。

| # | 命令/探针 | 结果 |
|---|---|---|
| 1 | P0 修复前基线：`probe_p0_before.cpp`（旧 `tuple.hpp` 快照 `/tmp/cxx14-117-worker5/before/include`）× g++/clang++ `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors` | 失败（预期）：g++ `tuple.hpp:1025:8: error: cannot derive from 'final' base 'FEmpty' ...`；clang++ `tuple.hpp:1025:47: error: base 'FEmpty' is marked 'final'` |
| 2 | 修复后探针：`probe_final.cpp`、`probe_tuple_final_more.cpp`、`probe_sizes.cpp`、`probe_std_final.cpp`、`probe/isfinal_entry.cpp` × g++/clang++ 严格档（C++14；`isfinal_entry` 另跑 C++98/C++11） | 编译 rc=0，运行 rc=0；布局/类型/比较/`get`/`make_tuple` 断言全过；`std::tuple` 对拍一致；`CXX14_DETAIL_IS_FINAL` 入口探针在 C++98/11/14 与两编译器下均符合预期（final→1、非 final→0、`__empty_not_final` 取反） |
| 3 | 新 TU：`tuple_cxx14_final_test.cpp` × g++/clang++ `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors` + gtest | 编译 0 告警 rc=0；运行 **4/4 PASS**（两编译器） |
| 4 | 负向：`python3 tools/run_negative_tests.py --repo . --cxx g++ --module tuple`；同 `--cxx clang++` | 均 rc=0；**22 项 PASS、FAIL 0**；`--selftest` 10/10 PASS |
| 5 | 既有单测：unit 13 TU/88 TEST（`-std=c++98` 严格档）、regression 4 TU/15 TEST（`-std=c++98` 严格档）、cxx14 7 TU/28 TEST（`-std=c++14` 严格档）× g++/clang++ | 全编译 0 告警、全运行 PASS（88/88、15/15、28/28） |
| 6 | header-only：仅 `#include <cxx14/tuple/tuple.hpp>` × g++/clang++ × `{c++98,c++11,c++14,c++17,c++20}` 严格档 | 10/10 编译 rc=0 |
| 7 | `-Wsuggest-override` 计数（g++ 15.2 `-std=c++14` 严格档 + `-Wsuggest-override`，不 `-Werror`）：tuple-only TU；umbrella TU `#include <cxx14/cxx14.hpp>`；tuple-only + `-Wsuggest-override -Werror` | tuple-only **0 条**；umbrella **0 条**（1.1.7 收尾实测；收尾前 9 条均非 tuple，已由 functional/concurrency 修复）；tuple-only `-Werror` rc=0 |
| 8 | 门禁：`test_purity.py --module tuple`；`check_test_includes.py --repo .`；`check_license_headers.py --repo .`；`check_contract_refs.py --repo . --module tuple`；`git diff --check -- include/cxx14/tuple/tuple.hpp docs/test-contract/tuple.md` | purity **16/16 PASS**；includes PASS（1235 条 include/0 细粒度）；license bad=0；契约 **5/5 PASS**（39 条 A/B 行、97 标记/13 文件）；diff --check rc=0 |
| 9 | `platform_guard.py --repo .` | **10/10 PASS（FAIL 0；1.1.7 收尾实测）**；历史：收尾前 `R7 dead_macro`（`CXX14_DETAIL_FINAL` 零引用）2 FAIL，已由 smart_ptr/future 内部 final 标定闭环；tuple 不越界改 |
| 10 | `git diff --stat`（本任务写域） | `tuple.hpp` +5/−2（4440 行）；`docs/test-contract/tuple.md` +53/−13（306 行）；新 `tuple_cxx14_final_test.cpp` 282 行；新负向 16 行；本报告新增 |

未执行/未覆盖：GCC 6.4 实机（仅源码对照）、MSVC/多机矩阵、`-m32`、全量 ctest（由集成统一执行）、全量 `build-1.1.6`/`build-1.1.7`；`probe_final.cpp` 的字节数为宿主观测非测试断言。

## 8. 跨模块登记（需 lead 处理/知晓）

1. **T0 `platform_guard.py`（1.1.7 收尾已闭环）**：worker 阶段 `R7 dead_macro` 报 `CXX14_DETAIL_FINAL` 零引用；收尾时 smart_ptr/future 内部类 final 已落盘（`shared_ptr_base.hpp`、`future.hpp` 使用），`platform_guard.py --repo .` 实测 **10/10 PASS（FAIL 0）**。`CXX14_DETAIL_OVERRIDE` 已被 `error/exception.hpp`、`system_error.hpp` 使用，`CXX14_DETAIL_IS_FINAL` 已被 tuple/exception/hashtable 使用。tuple 无引用点、不标 final，保持 B-8 宏口径。
2. **`-Wsuggest-override` 伞头（1.1.7 收尾已闭环）**：worker 阶段 9 条（`functional/function.hpp:105`；`concurrency/future.hpp:143/145/192/884/2158`；`concurrency/mutex.hpp:1218` ×3），均由 functional/concurrency 在收尾前修复；收尾实测 umbrella TU **0 条**；`-Wsuggest-override` 仅 C++14 严格档报告探针，不进全局 flags。
3. **范围 §4.4 内部 final 6 候选**（smart_ptr `_Sp_ebo_helper`/`_Sp_counted_base_impl`/`_Sp_counted_deleter`、future `__future_base` 5 类）：由对应模块 worker 落盘（`_Sp_ebo_helper` EBO 变化记为 B 边界）；负向/公开测试不引用内部名，证据用公开行为/编译告警/报告审计（lead 确认）。
4. **`is_final` C 类明确不提供**（lead 确认）；T0 `CXX14_DETAIL_IS_FINAL` 为内部入口，公开 `is_final` 不新增。
5. 其它模块 P0 候选（范围 §4.1 第 5 条 hashtable EBO、`allocate_shared`、`throw_with_nested`）不在 tuple 写域，由各自 worker/lead 处理；本轮仅 tuple EBO 修复。
6. 工作树非 tuple 变更：`git diff --check` 全仓检查发现 `include/cxx14/smart_ptr/shared_ptr_base.hpp:289` 行尾空白（其它 worker 在途）；本任务仅对 tuple 写域 `git diff --check` rc=0，未越界修改。

## 9. 结论与残余风险

- **结论**：tuple 1.1.7 的 P0（final 空元素 EBO 库头硬错误）已修复，正向/负向/既有回归全部本机实测通过；tuple 无公开多态类/override/内部 final 工作，`is_final` 维持 C 类；B-2/K9 已登记进契约；契约 §12 与本报告已同步；未 commit、未切分支、未越界改共享文件。
- **残余风险**：（a）`CXX14_DETAIL_IS_FINAL` 依赖 T0 `override_spec.hpp`；若将来 GCC<4.7/C++98 回退路径被用于带 final 属性的类，仅“不 EBO”而非“禁 final 语法”，语义无损（C++98 无 final）；（b）`-Wsuggest-override` 与 `platform_guard` 历史登记已于 1.1.7 收尾闭环（伞头 0 条、10/10 PASS）；（c）GCC 6.4 未实机、全量 ctest/多机由集成执行；（d）1.1.6 B-1 非平凡载体常量求值仍属 `move` 同源边界，未在本轮改动。
