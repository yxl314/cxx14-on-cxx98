# utility 模块 1.1.7 审查报告（virtual/override/final）

- 模块：utility（公开聚合头 `include/cxx14/utility/utility.hpp`；`include/cxx14/utility/index_sequence.hpp`；`pair` 实体在 `detail/container/pair.hpp`，公开入口为 `<cxx14/utility/utility.hpp>`）
- 任务：`task-180`（owner worker-1，1.1.7 审查线程池；本 worker 顺序 task-166 type_traits → task-176 cstdint → task-180 utility）
- 分支 / 基线提交：`ver117/integration` @ `e282d19b5fba33c2fce4a8ba4a09daaf740e40f1`（只读基线；未 commit / 未切分支 / 未建 worktree）
- 审查日期：2026-12-21 起，2026-12-22 收尾
- 工作树基线：`git status --short` 显示 1.1.7 启动后 T0/T1（`override_spec.hpp`、`platform.hpp`、`run_negative_tests.py`）与其它 worker 模块已有并发改动；本任务仅新增/修改下列写域文件，库实现头 **0 改动**：
  - `tests/cxx14/utility/utility_cxx14_virtual_final_test.cpp`（新增，559 行，5 TEST / 104 处 `static_assert` 文本（103 可执行断言 + 1 处注释）/ 95 EXPECT-ASSERT / 14 `CONTRACT` 标记）
  - `tests/negative/utility/neg_cxx14_*.cpp`（新增 6 条，`NEG-STD: c++14`）
  - `docs/test-contract/utility.md`（同步 §0/§1/§3/§8 + 新增 §12；199 → 280 行）
  - `docs/验证/1.1.7/utility.md`（新增，本报告）
- 独立构建/验证目录：`/tmp/cxx14-117-worker1`（未使用共享 `build-1.1.6`；gtest 1.8.1 以 `-isystem third_party/googletest/include -isystem third_party/googletest` 引入，避免严格档被 gtest C++98 头告警污染；严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors -g`）

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | utility 无 `virtual`/`override`/`final` 关键字、无用户声明析构、无公开多态类、无 `__is_final`/`CXX14_DETAIL_IS_FINAL` 使用；库实现头 0 改动 |
| **P1 / P1-B** | **0** | 无多态类/虚析构/覆盖/异常规范新增；无新增 B 边界 |
| **P2** | **2（本轮已闭环）** | ① 用户 final 类型与 `pair`/序列/tuple 互操作及非多态编译期边界：新增 1 正向 TU + 6 条 `NEG-STD: c++14` 负向；② 契约 §0/§1/§3/§8/§12 与本报告同步 |
| **B 类边界** | **0 新增** | 1.1.6 既有 B 边界（K1–K5 及 #13/#19/#21/#22/#25/#26/#28/#29/#30/#32–#39）全部保持；本轮不新增、不升级 |
| **C 类（明确不提供）** | **0 变更** | `is_final` 维持 C 类不提供（lead 已确认；type_traits C25 登记）；utility 不新增公开 `is_final`、不伪装 `false_type`；piecewise 构造 C 类（#23）、rel_ops D 类（#40）不变 |

- **P0 判定依据**：范围 §4.2 utility 行明确 `无 virtual/override/final 代码；pair 实体 detail/container/pair.hpp:563 无继承用户类型`；逐文件 grep 与继承边枚举均证实（§2.2）。唯一与 final 相关的真实风险面是「用户 final 类型作为 `pair`/序列/tuple 元素时的互操作」——本库 `pair` 无 EBO 基类继承用户类型（`detail/container/pair.hpp:563` 无基类），`tuple` 的 final 空元素 EBO 修复（task-172，`tuple.hpp:884`）不改 pair 互操作；新 TU 实测 `pair<final_value, final_poly>` 与 `tuple<final_poly, final_value>` 正常构造/`get`/比较，`pair` 自身仍非多态（§2.2/§4.1）。
- **范围对照**：6 个公开多态类（error/functional/concurrency）与 6 个内部 final 候选（smart_ptr/future）均不在 utility；`-Wsuggest-override` utility-only TU **0 条**（§7 第 7 行）。
- **验证概览**：新 TU 5/5 PASS（g++ 严格档 ctest + g++/clang++ 直编译）；负向 18/18 PASS（g++ 与 clang++）；`ctest -R utility` **20/20 PASS**（unit 12 + cxx14 4 + regression 3 + integration 1）；header-only 10/10；purity 16/16、契约 5/5（39 行/172 标记/18 文件）、includes/license/platform 门禁 PASS、`git diff --check`（utility 写域）rc=0。

## 1. 范围、口径与基线

- 依据：`接口属性审查范围.md` §4（属性族 `virtual`/`override`/`final` 及适用项；§4.2 模块映射表 utility 行；§4.4 内部类 final 候选；§4.5 共享任务拆分）、`docs/1.1.7计划书.md` utility 行（`契约/门禁/审计；报告；确认 pair 与 tuple 的 final 互操作不回归（pair 非多态） | N/A | 0.25`）、`docs/铁面测试规范.md`、`tests/cxx14/README.md`、`docs/验证/1.1.6/utility.md`。
- 审查口径（沿 brief）：**P0** = 公开多态类虚析构缺失/异常规范错误、纯虚未实现、覆盖签名/返回型/异常规范错误、`override` 未生效、`CXX14_DETAIL_OVERRIDE/FINAL` 在 C++14 被清空或破坏 C++98/严格档构建、用户 final 触发库头硬错误、C++98/严格档回归；**P1** = C++98 可近似但本轮未做；**B** = C++98/平台载体边界，不写 A；**P2** = 测试/契约/文档；**C** = 明确不提供。
- 基线环境：宿主 `g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0` 与 `clang++ 22.1.2`；严格档统一 `-O2 -Wall -Wextra -Werror -pedantic-errors`（cxx14 用 `-std=c++14`，unit/regression 用 `-std=c++98`）。GCC 6.4 仅仓库源码对照（`third_party/gcc-6.4/include/c++/6/utility` 等），未实机。
- T0/T1 依赖（lead 已完成，task-161/162，本任务只读引用、不修改）：
  - `include/cxx14/detail/platform/compiler/override_spec.hpp`：`CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL`（仅 C++14+ 展开为 `override`/`final`；C++98/C++11 为空，B-8 宏口径）与 `CXX14_DETAIL_IS_FINAL(_Tp)`（GCC<4.7 回退 0，否则 `__is_final(_Tp)`）。
  - `tools/run_negative_tests.py`：支持 `NEG-STD: c++14`（`STD_RE`，缺省 `c++98`），自动对拍 `-std=c++14`。
- 写域：`include/cxx14/utility/**`、`tests/cxx14/utility/**`、`tests/negative/utility/**`、`docs/test-contract/utility.md`、`docs/验证/1.1.7/utility.md`；`pair` 实体 `detail/container/pair.hpp` 属跨模块共享面，本轮只读、0 改动。
- 1.1.6 已发布语义保持：1.1.6 的 42 处 `CXX14_DETAIL_CONSTEXPR` 与 1.1.5 noexcept 契约未动；`utility.hpp`（319 行）与 `index_sequence.hpp`（201 行）行数不变。

## 2. 审计：公开类 / 内部类 / override / final / 虚析构 / 继承边

### 2.1 方法与证据

1. 关键字全量扫描：`grep -rnE "virtual|override|final|__is_final|CXX14_DETAIL_IS_FINAL" include/cxx14/utility/ include/cxx14/detail/container/pair.hpp` → **0 行**（实现头无任何虚函数、`override`/`final` 关键字、`__is_final` 入口或 T0 宏引用）。
2. 公开类与继承边枚举（`struct/class` 声明 + `: public/private/protected` + 默认 `struct` 公开继承）：
   - `include/cxx14/utility/utility.hpp:80` `tuple_size<pair<_Tp1, _Tp2> > : public integral_constant< ::std::size_t, 2>`（契约 #15；公开继承边，非多态 trait）。
   - `include/cxx14/utility/index_sequence.hpp:164` `index_sequence<_TL> : integer_sequence< ::std::size_t, _TL>`（契约 #34；公开继承边，非多态接口）。
   - `include/cxx14/utility/index_sequence.hpp:125-126` `tuple_size<detail::_Index_range<_Tp, _Offset, _Num> > : integral_constant< ::std::size_t, _Num>`（契约 #38；detail 编码扩展）。
   - `include/cxx14/utility/index_sequence.hpp:88` `_Seq_negative : integral_constant<bool, ...>`；`include/cxx14/detail/container/pair.hpp:530-550` 的 `__pair_tag_ctor_elem`/`__pair_tag_ctor_ok` 等 trait 辅助结构继承 `integral_constant`/`true_type`/`false_type`（非多态 trait、非公开接口、无虚函数）。
   - `include/cxx14/detail/container/pair.hpp:563` `struct pair` **无基类**、无虚函数、无用户声明析构；`make_pair`（`:765`）、比较六件套（`:775-811`）、`get` 族为自由函数或非虚成员；`pair::swap` 非虚；`piecewise_construct_t`（`include/cxx14/utility/utility.hpp:69-72`）空标签、无虚函数、非 final；`piecewise_construct` 常量对象（`:73-74`）。
   - `include/cxx14/utility/index_sequence.hpp:141` `integer_sequence` 无基类、无虚函数；`:181` `index_sequence_for` 无基类。
3. 用户 final 类型互操作：新 TU 实测 `pair<final_value, final_poly>`/`pair<final_value, final_value>`/`pair<final_value, int>` 的构造/拷贝/移动/赋值/`swap`/`cx::swap`/`exchange`/比较/`get<I>`/`get<T>`/`std::pair` 互操作；`tuple_size`/`tuple_element`；`make_integer_sequence<int,3>`/`make_index_sequence<3>`/`index_sequence_for<typelist<final...>>`/`seq_at`；`pair<final_value, final_poly>` ↔ `tuple<final_poly, final_value>` 互操作（§4.1）。
4. `-Wsuggest-override`：utility-only TU（含 `pair`/序列/final 夹具与用户派生 `override`）在 g++/clang++ `-std=c++14` 严格档 + `-Wsuggest-override` 下 **0 条告警**（§7 第 7 行）。
5. 内部 final 候选（范围 §4.4）：utility **0 个**；不涉及 smart_ptr/future 内部类 final 标定。

### 2.2 逐项结论

| # | 审计项 | utility 现状 | 结论 |
|---|---|---|---|
| 1 | 公开多态类虚析构/异常规范 | 0 个公开多态类（`pair`/序列/`tuple_size`/`piecewise_construct_t` 均无虚函数） | 无 P0（不适用） |
| 2 | 公开类 `override` 补标 | 0 个虚函数/0 处 `override` | 无 P1（不适用） |
| 3 | 内部类 `final` 标定 | 0 个内部 final 候选 | 无写域冲突/无跨模块依赖 |
| 4 | `pair` 是否多态/是否 final | 非多态、无虚析构、非 final、无基类继承用户类型（`pair.hpp:563`）；final 多态元素作元素不使 `pair` 多态 | 无 P0；负向 `neg_cxx14_pair_polymorphic_with_final_element.cpp` 锁定 |
| 5 | 用户 final 类型作 `pair`/序列/tuple 元素 | `pair<final_value, final_poly>` 全操作正常；`tuple_size`/`index_sequence` 正常；与 `tuple` final 元素互操作正常 | 无 P0；新 TU 锁定 |
| 6 | 公开继承边 | 仅 `index_sequence→integer_sequence`、`tuple_size<pair>`/`tuple_size<_Index_range>`→`integral_constant`（非多态、无虚析构；用户可派生/特化语义不变） | 无 P0；新 TU 以 `is_base_of`/`is_convertible` 锁定 |
| 7 | `CXX14_DETAIL_OVERRIDE/FINAL/IS_FINAL` | utility 头 0 使用（grep 0 行）；T0 宏变化不影响本模块 | 依赖 T0，无需共享改动 |
| 8 | `-Wsuggest-override` | utility-only TU 0 条；无伞头内 utility 来源告警 | 0 告警，无跨模块登记 |
| 9 | `is_final` 类型特征 | 不提供公开 `is_final`（C 类，lead 确认）；头内 0 引用 `__is_final` | C 类明确不提供，P2=0 |
| 10 | C++98/C++11 载体 | utility 头 0 使用 T0 宏；header-only `{c++98,c++11,c++14,c++17,c++20}` 10/10 PASS；C++98 既有 unit 68 TEST 保持 PASS | 无回归；B 类 0 新增 |
| 11 | 1.1.6 语义保持 | 319/201 行实现头 0 改动；42 处 `CXX14_DETAIL_CONSTEXPR` 与既有 B 边界（K1–K5）未动；既有 cxx14 11 TEST、unit 68 TEST、regression 3 TU 全 PASS | 无回归 |

## 3. P0 审计结论（0 项，无修复）

- 本轮 utility **未发现 P0 项**，库实现头 **0 改动**（`include/cxx14/utility/**`、`include/cxx14/detail/container/pair.hpp` 均未修改；`git status --short` 中无这两处路径）。
- 原因：utility 的公开面是值语义 `pair`、空标签 `piecewise_construct_t`、类型级序列编码 `integer_sequence`/`index_sequence` 与 `tuple_size`/`tuple_element` 特化，全部非多态、无虚函数/虚析构、无 `override` 站点、无内部 final 候选；`pair` 的 EBO 语义（若存在）不经由继承用户类型实现，故用户 final 类型不触发库头硬错误（与 tuple 的 `_Head_base` 场景不同）。
- 范围 §4.1 的 P0 候选面（tuple EBO、hashtable EBO、`allocate_shared`、`throw_with_nested`、6 个公开多态类、6 个内部 final 候选）均不在 utility 写域；由各自 worker/lead 处理（§8）。
- 因无 P0，本报告无「修复前红→修复后绿」对照；测试证据为新增正向/负向 + 既有回归（§4/§7）。

## 4. 测试变更

### 4.1 新增 `tests/cxx14/utility/utility_cxx14_virtual_final_test.cpp`（559 行，5 TEST / 104 处 `static_assert` 文本（103 可执行断言 + 1 处注释）/ 14 `CONTRACT` 标记）

- 夹具：`poly_base`（虚析构 + `virtual int id() const`）、`mid_poly : poly_base`（`id() const override`）、`final_poly final : poly_base`（`id() const override`）、`final_value final { int value; explicit final_value(int) }`、`final_empty final {}`；`derived_pair : pair<int,long>`（虚析构 + `virtual int kind() const` + `int extra`）、`final_derived_pair final : derived_pair`（`kind() const override` + `tag()`）、`derived_pwc`/`derived_int_seq`/`derived_index_seq`/`derived_ts_pair`（派生自公开非 final 类）。
- 被测类型与 std 对拍：`pair<int,long>`、`pair<final_value,final_poly>`、`pair<final_value,final_value>`、`pair<final_value,int>`、`piecewise_construct_t`、`make_integer_sequence<int,3>::type`/`integer_sequence`、`make_index_sequence<3>::type`/`index_sequence`、`tuple_size<pair>`、`index_sequence_for<typelist<final...>>`、`tuple<final_poly,final_value>`。
- 5 个 TEST：
  1. `TEST(UtilityCxx14VirtualFinal, NonPolymorphicNonFinalTraitsMatchStd)`：`is_polymorphic`/`has_virtual_destructor`/`is_abstract`/`is_final`/`is_empty`/`is_standard_layout` 与 std 逐值对拍；`!is_final<pair>` 等实现选择断言。
  2. `TEST(UtilityCxx14VirtualFinal, PairWithFinalTypesInterop)`：final 元素 `pair` 构造、拷贝/移动、赋值、`swap`/`cx::swap`/`exchange`、比较、`get<I>`/`get<T>`、`std::pair` 互操作。
  3. `TEST(UtilityCxx14VirtualFinal, PairAndTupleFinalInterop)`：`pair<final_value,final_poly>` ↔ `tuple<final_poly,final_value>` 互操作与 `tuple_size`/`tuple_element`。
  4. `TEST(UtilityCxx14VirtualFinal, PiecewiseTagAndFinalSequences)`：`piecewise_construct_t`/`piecewise_construct`；`make_integer_sequence`/`integer_sequence`/`make_index_sequence`/`index_sequence`/`index_sequence_for`/`seq_at`；final 类型编码。
  5. `TEST(UtilityCxx14VirtualFinal, DerivationAndOverrideFinalSemantics)`：`derived_pair`/`final_derived_pair` 的 `override`/`final` 语言语义；`pair` 仍非多态。
- 断言口径：`is_standard_layout`/`is_empty`/`is_final` 与宿主 std 对拍；不写宿主实现定义字节数；`pair` 自身 `!is_polymorphic`/`!has_virtual_destructor`/`!is_abstract`/`!is_final` 为实现选择断言（与 GCC 6.4 对齐）；`final_value_pair` 的 standard-layout 与 std 对拍；不引用 `CXX14_DETAIL_*`/`cxx14::detail::` 内部名（purity/includes 门禁 PASS）。
- 14 条 `CONTRACT` 标记：`utility:1`（×2）、`22`、`32`、`34`（×2）、`13`、`21`、`41`、`15`、`16`、`33`、`35`、`36`（位于各 TEST 前，成组覆盖 12 个契约行）。
- 严格档 g++ 15.2 与 clang++ 22.1.2 均 0 告警编译、5/5 PASS。

### 4.2 新增 6 条负向（`tests/negative/utility/`，全部 `NEG-STD: c++14`、`NEG-EXPECT` 措辞无关）

| # | 用例文件 | 契约点 | NEG-EXPECT | 期望 |
|---|---|---|---|---|
| 13 | `neg_cxx14_pair_override_not_virtual.cpp` | `override` 只能标虚函数；`pair` 无虚函数（A 类非多态契约） | `marked .override.\|does not override\|did not override\|override specifier\|only virtual member functions can be marked` | 编译失败（C++14 档） |
| 14 | `neg_cxx14_pair_polymorphic_with_final_element.cpp` | `pair` 非多态——final 多态元素不使 `pair` 多态（`dynamic_cast` 源类型须多态） | `not polymorphic` | 编译失败（C++14 档） |
| 15 | `neg_cxx14_piecewise_construct_tag_polymorphic.cpp` | `piecewise_construct_t` 非多态 | `not polymorphic` | 编译失败（C++14 档） |
| 16 | `neg_cxx14_integer_sequence_polymorphic.cpp` | `integer_sequence` 非多态 | `not polymorphic` | 编译失败（C++14 档） |
| 17 | `neg_cxx14_index_sequence_polymorphic.cpp` | `index_sequence` 非多态 | `not polymorphic` | 编译失败（C++14 档） |
| 18 | `neg_cxx14_tuple_size_pair_polymorphic.cpp` | `tuple_size<pair>` 非多态 | `not polymorphic` | 编译失败（C++14 档） |

- 全部不引用内部名；不绑定编译器/驱动文案（wording-agnostic 守卫通过）；`NEG-LINE` 精确指向出错语句行（`override` 函数行 / `dynamic_cast` 行）；g++/clang++ 均 PASS。
- 旧 12 条负向未弱化/未删；`run_negative_tests.py` 对 `NEG-STD: c++14` 自动以 `-std=c++14 -c -o /dev/null -I include` 对拍。

### 4.3 既有测试

- `tests/cxx14/utility/`：既有 3 TU / 11 TEST（constexpr 4 + noexcept 6 + trait_parity 1）+ 新 TU 5 TEST = **4 TU / 16 TEST**；`ctest -R utility` 全 PASS。
- `tests/unit/utility/`：12 TU / 68 TEST（`-std=c++98` 严格档构建）全 PASS。
- `tests/regression/utility/`：3 TU（`hunt_example_n1_pair_swap`、`hunt_r1_c8_01`、`hunt_r1_c8_03`）全 PASS。
- `tests/integration/xintegration_utility_traits_variadic_test`：1 项 PASS。
- 未删/未弱化/未跳过任何既有测试；既有测试文件 0 改动。

## 5. B 类边界与 C 类

- **B 类 0 新增**：1.1.6 已登记的 B 边界（K1–K5 与 #13/#19/#21/#22/#25/#26/#28/#29/#30/#32–#39）保持不变，本轮不触碰 `move`/`type_traits` 载体与 `pair` 实现。
- **C 类 0 变更**：`is_final` 明确不提供（lead 确认；type_traits 契约 C25）；utility 不新增公开 `is_final`、不伪装 `false_type`；负向用 `dynamic_cast` 非多态语义而非 `is_final`，避免依赖不提供的特征。piecewise 构造 C 类（#23）与 rel_ops D 类（#40）不变。
- **C++98/C++11 档**：utility 头 0 使用 `CXX14_DETAIL_OVERRIDE/FINAL/IS_FINAL`（grep 0 行），T0 宏变化不影响本模块；header-only 10/10 PASS；C++98 无 `final`/`override` 关键字，1.1.7 正向/负向用例均为 C++14 档（`tests/cxx14` 与 `NEG-STD: c++14`）；C++98 既有 unit 68 TEST 保持 PASS。
- **`pair` 与 `tuple` final 互操作**：`pair` 非多态、无基类继承用户类型；`pair<final_value, final_poly>` 自身非多态且非 final；`tuple` 侧 EBO 修复（`tuple.hpp:884`）与 `pair` 的 `tuple_size`/`tuple_element`/`get` 无冲突；新 TU 以公开互操作锁定不回归。

## 6. P1/P2

- P1/P1-B：0（无公开多态类、无 override 缺口、无 P1 降级项）。
- P2：2 项均闭环——① 正向 5 TEST / 104 断言 + 负向 6 条（`NEG-STD: c++14`）；② 契约 §0/§1/§3/§8/§12 与本报告同步。`docs/验证/1.1.6/utility.md`、`docs/验证/1.1.5/utility.md` 为历史快照不回改。
- 跨模块 T0 事项：无（`platform_guard.py` 当前 10 项 FAIL 0；`-Wsuggest-override` utility-only 0 条）。

## 7. 验证命令与真实结果

环境：`/home/wpx/桌面/tmp/cxx14-111-base`（`ver117/integration`），独立目录 `/tmp/cxx14-117-worker1`；g++ 15.2.0 / clang++ 22.1.2；gtest 1.8.1 源编译（`-isystem`）；严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors`（cxx14 用 `-std=c++14`，unit/regression 用 `-std=c++98`）。

| # | 命令/探针 | 结果 |
|---|---|---|
| 1 | `cmake -S . -B /tmp/cxx14-117-worker1 -G Ninja -DCMAKE_BUILD_TYPE= -DCMAKE_CXX_FLAGS="-O2 -Wall -Wextra -Werror -pedantic-errors -g"` | rc=0（1.7s configure；纳入新增 TU 与负向目录） |
| 2 | `ninja` 构建 utility 相关 20 目标（unit 12 + cxx14 4 + regression 3 + integration 1） | 全编译 0 告警 rc=0 |
| 3 | `ctest -R "utility" --output-on-failure`（严格档构建目录） | **20/20 PASS**（`cxx14_module_utility` 19 项 + integration 1 项；4 个 cxx14 TU 全 PASS，含新 TU 5/5） |
| 4 | 新 TU 直编译 g++/clang++ `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests` + gtest | 两编译器 0 告警 rc=0；运行 **5/5 PASS**（各 5 tests） |
| 5 | 负向：`python3 tools/run_negative_tests.py --repo . --cxx g++ --module utility --jobs 2`；同 `--cxx clang++` | 两编译器均 **18 项 PASS、FAIL 0**（12 既有 + 6 新 `NEG-STD: c++14`） |
| 6 | header-only：仅 `#include <cxx14/utility/utility.hpp>` × g++/clang++ × `{c++98,c++11,c++14,c++17,c++20}` 严格档 | **10/10 PASS** |
| 7 | `-Wsuggest-override` 探针（utility-only TU 含 final/override 夹具，g++/clang++ `-std=c++14`；另加 `-Werror`） | **0 条告警**；`-Werror` rc=0（两编译器） |
| 8 | 门禁：`python3 tools/test_purity.py --module utility`；`check_test_includes.py --repo .`；`check_license_headers.py --repo .`；`check_contract_refs.py --repo . --module utility`；`platform_guard.py --repo .`；`git diff --check`（utility 写域） | purity **16/16 PASS**；includes PASS（1305 条 cxx14 include，0 细粒度/detail）；license bad=0（total=1016）；契约 **5/5 PASS**（39 条 A/B 行、172 标记/18 文件）；platform **10 项 FAIL 0**；diff --check rc=0 |
| 9 | 审计扫描：`grep -rnE "virtual|override|final|__is_final|CXX14_DETAIL_IS_FINAL" include/cxx14/utility/ include/cxx14/detail/container/pair.hpp`；继承边枚举 | **0 行**；继承边仅 §2.1 所列非多态 trait/接口 |
| 10 | 写域 diff：`git status --short` / `git diff --stat` | 库实现头 **0 改动**；新增 `utility_cxx14_virtual_final_test.cpp` 559 行 + 6 负向；`docs/test-contract/utility.md` 199→280 行；`docs/验证/1.1.7/utility.md` 新增 |

未执行/未覆盖：GCC 6.4 实机（仅源码对照）、MSVC/多机矩阵、`-m32`、全量 `build-1.1.7`/ctest（由集成统一执行）、覆盖率门禁（本任务不改实现，覆盖率口径沿用 1.1.6；`coverage_report.py` 未在本轮重跑）。

## 8. 跨模块登记（需 lead 处理/知晓）

1. **无共享文件改动**：未改 `detail/platform/**`、`cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、根文档（README/CHANGELOG）、`tools/**`；未 commit / 未切分支 / 未建 worktree。
2. **与 tuple 的互操作**：`tuple` 1.1.7 EBO 修复（task-172）在 `include/cxx14/tuple/tuple.hpp:884`（`!CXX14_DETAIL_IS_FINAL(_Tp)`）；本模块只读引用，不改 tuple 写域；新 TU 以公开 `pair`/`tuple` 互操作锁定不回归。
3. **与 container 的写域**：`pair` 实体在 `include/cxx14/detail/container/pair.hpp`（1.1.6 起 utility 公开语义；范围 §5 列 utility 拥有 pair 语义）；本轮 0 改动，无冲突。
4. **`is_final` C 类**：维持不提供（lead 确认；type_traits C25 登记）；utility 不新增公开 `is_final`，T0 `CXX14_DETAIL_IS_FINAL` 在 utility 头 0 使用（无 dead_macro 贡献）。
5. **`-Wsuggest-override`**：utility-only TU 0 条；无 utility 来源告警需登记。
6. **其它模块 P0 候选**（tuple EBO 已由 task-172 修复；hashtable EBO、`allocate_shared`、`throw_with_nested`、6 公开多态类、6 内部 final 候选）不在 utility 写域，由各自 worker/lead 处理。

## 9. 结论与残余风险

- **结论**：utility 1.1.7 审查完成：P0 = 0、P1/P1-B = 0、B 类 0 新增、C 类 0 变更、P2 2 项闭环；库实现头 0 改动；新增正向 TU（5 TEST / 104 静态断言 / 14 契约标记）与 6 条 `NEG-STD: c++14` 负向；`ctest -R utility` 20/20、负向 18/18（双编译器）、header-only 10/10、门禁全 PASS；契约 §12 与本报告已同步；未 commit、未切分支、未越界改共享文件。
- **残余风险**：（a）`pair` 非多态/非 final 为库实现选择（与 GCC 6.4 对齐），非 C++ 标准强制；测试以 `!is_polymorphic` 等实现选择断言 + `-Wsuggest-override`/负向锁定，若未来库引入虚函数需同步契约；（b）GCC 6.4/MSVC 未实机；（c）全量 `build-1.1.7`/ctest 由集成执行；（d）`is_final` 不提供（C 类）沿用既有决定；（e）`-m32`/多机矩阵未在本轮执行。
