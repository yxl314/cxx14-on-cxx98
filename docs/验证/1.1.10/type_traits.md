# type_traits 模块 1.1.10 审查报告（类型 / 成员 / 模板属性）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.10（类型 / 成员 / 模板属性：`static`/`constexpr` 数据成员、变量模板、平凡/标准布局/聚合/字面类型、类级 `final`、模板参数与默认实参、SFINAE/偏特化/显式实例化边界） |
| 模块 | type_traits（公开头 1 个 `include/cxx14/type_traits/type_traits.hpp`，5736→**5744** 行；**库改动 1 处 +18/−9**：BUG-TT-018 P0 修复；新增 C++14 正向 3 TU/9 TEST、C++98 正向 1 TU/5 TEST、`NEG-STD: c++14` 负向 1 条；更新契约 `docs/test-contract/type_traits.md`（126→128 行）；新增本报告；共享平台头只读未改） |
| 任务 | `task-240`（1.1.10 模块队列；owner `w118b-4`） |
| 分支 / 基线提交 | `ver1110/integration` @ `c64f4bf7`（含暂停快照 `02d60606`，工作树干净；BUG-TT-018 修复与 5 个测试文件已随快照落盘，本轮核对后继续补齐 C++98 单元/负向/契约/报告；只读基线，未 commit / 未切分支 / 未 push / 未 ssh） |
| 审查日期 | 2026-12-23（暂停前初稿）– 2026-12-24（复工完成验证） |
| 结论 | **P0 = 1**（已修复：BUG-TT-018，GCC 5+ `-std=c++11/14` 档 0 元平凡构造内建被误归保守近似致 3 夹具假阴性；残余 C++98 近似登记 B40）；**P1 = 0**；**P2 = 2**（①新增 C++14 正向 3 TU/9 TEST、C++98 正向 1 TU/5 TEST、`NEG-STD: c++14` 负向 1 条；②契约 §0/§1/§3/§6/§7/§8/§10/§15 与报告同步）；**B 类新增 1 项**：§7 #26 / §8 #9（B40：C++98 档 0 元平凡构造内建保守近似）；**C 类新增 1 项**：C29（`is_aggregate` C++14 不提供）；D 行不变（D6） |
| 测试 | 新增 `tests/cxx14/type_traits/type_traits_cxx14_trivially_default_parity_test.cpp`（278 行 / 5 TEST / 22 `static_assert` + 42 `EXPECT_*` / 27 个 `// CONTRACT:` 标记）、`type_traits_cxx14_instantiation_test.cpp`（156 行 / 4 TEST / 6 `static_assert` + 40 `EXPECT_*` / 13 标记）+ `_tu2.cpp`（92 行，2-TU 辅助）、helper `support_property_fixtures.hpp`（105 行，12 夹具）+ `support_property_templates.hpp`（85 行，0–8 元默认实参/偏特化模板）；新增 `tests/unit/type_traits/trivially_default_parity_test.cpp`（210 行 / 5 TEST / 34 `static_check` + 32 `EXPECT_*` / 16 标记）；新增 `tests/negative/type_traits/neg_cxx14_is_aggregate_not_provided.cpp`（16 行，C29，`NEG-STD: c++14`）；`tests/cxx14/type_traits/` 17→19 主 TU（+2 个 2-TU 辅助 TU）/ 59→68 TEST；`tests/unit/type_traits/` 15+2→16+2 TU / 101→106 TEST；`tests/negative/type_traits/` 57→58 条；契约 126→128 行（A 53 / B 40 / C 29 / D 6） |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）：严格档 C++14 3 TU 链接运行 **9/9 PASS**（两编译器）；C++98 unit **5/5 PASS**（两编译器）；负向 **58/58 PASS**（两编译器）；探针 `probe_tt110` 修复前 6 失配 → 修复后 **1174 项 0 失配**（两编译器）；C++98 档探针 5 夹具矩阵记录于 §2.1；独立 Ninja 构建 + `ctest -R type_traits` **37/37 PASS**；`test_purity` 16 项 0 FAIL；`check_contract_refs` 5 项 PASS（93 A/B 行、261 标记/27 文件）；`check_test_includes` 1545 条 cxx14 include（3 条 FAIL 均属 algorithm 模块，非本模块）；`check_license_headers` bad=0（total=1236）；`platform_guard` 10 项 FAIL 0；`layer_guard` PASS（162 头/0 违规）；`git diff --check` rc=0 |
| 文件清单 | 工作树改动/新增：修改 `tests/cxx14/type_traits/support_property_templates.hpp`、`type_traits_cxx14_instantiation_test.cpp`、`type_traits_cxx14_instantiation_test_tu2.cpp`、`type_traits_cxx14_trivially_default_parity_test.cpp`、`docs/test-contract/type_traits.md`；新增 `tests/unit/type_traits/trivially_default_parity_test.cpp`、`tests/negative/type_traits/neg_cxx14_is_aggregate_not_provided.cpp`、本报告；`include/cxx14/type_traits/type_traits.hpp` 修复（+18/−9）与 `support_property_fixtures.hpp` 已随暂停快照 `02d60606` 落盘；**未改** `include/cxx14/detail/**`（含 `detail/platform/**`）、`tests/CMakeLists.txt`、`tests/regression/type_traits/**`、`docs/test-contract/cxx14.md`、其它模块写域、根文档、tools、version |
| 独立构建/验证目录 | `/home/wpx/桌面/tmp/cxx14-1110b4/`（`probe_tt110.cpp` 属性族 oracle 差分探针；`probe_cxx98.cpp` C++98 夹具探针；`probe_builtin.cpp` 内建行为探针；`libgtest*.a` 自建 gtest 1.8.1 静态库；`tt/build/` 独立 CMake/Ninja 构建目录；`targets.txt` 37 个 type_traits 目标；未使用其它 worker 构建目录） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **1**（已修复） | BUG-TT-018：`trivial_default_ctor_impl` 与 `trivial_construct_impl_0` 的 0 元分档条件未区分标准模式 → GCC 5+（含 GCC 15.2）`-std=c++11/14` 档类/联合一律回退 `__is_trivial`，`DefAssign`/`TrivDefaultOnly`/`OnlyAssign` 三类夹具的 `is_trivially_constructible<T>` / `is_trivially_default_constructible<T>` 相对宿主 std 假阴性（探针 1174 项 6 失配）；两处 `#if` 条件补 `\|\| CXX14_TT_CXX11`（+18/−9，5736→5744 行）；修复后探针 1174/1174 一致（g++/clang++） |
| **P1 / P1-B** | **0**（新增 B40 边界 1 项） | 无新增 P1 缺陷；C++98 档 0 元内建保守近似（GCC 5+ `-std=c++98` 类/联合回退 `__is_trivial`）作为既有设计边界登记 B40（§5） |
| **P2** | **2** | ①新增 C++14 正向 3 TU/9 TEST、C++98 正向 1 TU/5 TEST、`NEG-STD: c++14` 负向 1 条（C29）；②契约 §0/§1/§3/§6/§7/§8/§10/§15 与本报告同步 |
| **B 类边界** | 1 项新增（§7 #26、§8 #9） | B40：C++98 档 0 元平凡构造内建保守近似；Clang `-std=c++98` 含 const 非类成员类判真保留登记 |
| **C 类（明确不提供）** | 1 项新增 | C29：`is_aggregate<T>::value`（C++17）—— C++14 参照无此 trait，不提供（`__is_aggregate` 仅平台内建） |
| **D 类** | 不变 | 6 行；本轮无新增 D 项 |

## 1. 范围、口径与基线

- **依据**：`接口属性审查范围.md` §7（1.1.10 专章：类型/成员/模板属性、审计内容、P 级定义与共享基建约束）；`docs/1.1.10计划书.md`；`docs/铁面测试规范.md` R1–R16；`tests/cxx14/README.md`；`docs/test-contract/type_traits.md`（1.1.9 基线 126 行）。
- **C++14 参照基准**：`third_party/gcc-6.4/`（`include/c++/6/type_traits`、`include/c++/6/bits/`）为唯一实现定义基准；宿主 `std`（libstdc++ 15.2 / libc++ 22）仅作 C++14 标准强制可观察语义补充（C++14 标准模式对拍）。C++98 档语义以 `-std=c++98` 可拼写面 + 标准强制可观察值为准，不把旧工具链近似当标准。
- **写域**：`include/cxx14/type_traits/**`、`tests/{cxx14,unit,negative}/type_traits/**`、`docs/test-contract/type_traits.md`、`docs/验证/1.1.10/type_traits.md`；共享平台头 `include/cxx14/detail/platform/**`（`attributes.hpp`、`type_traits_language.hpp`、`type_traits_probe.hpp`、`traits.hpp` 等）**只读未改**，未新增平台宏、未改其它模块写域/根文件/CMake/tools。
- **P 级定义（§7.3）**：P0 = 公开类型的 C++14 强制可观察属性错误（trivial / standard-layout / aggregate / literal 判定与标准/GCC 6.4 不符）；P1/B = C++98 无法精确表达的类型/成员/模板属性（`= default` 平凡性、`final`、`void_t`/`is_aggregate` 等 C++11/14/17 设施）；P2 = 测试/契约/报告缺口。
- **铁面约束**：测试不按平台/编译器/标准宏分支、无 `#if` 条件编译、无 detail include（R14）、std 仅在 `tests/cxx14/` 作 C++14 对拍 oracle（R10–R12）、每 TEST 有断言（R6）、每负向恰 1 条 `NEG-EXPECT`+`NEG-LINE`（R7）；负向文件头 `NEG-STD: c++14`。

## 2. 审计：类型 / 成员 / 模板属性与 C++14 规范对照

### 2.1 方法与原始证据（全部本机真实执行）

- **静态面扫描**（`include/cxx14/type_traits/type_traits.hpp`，5744 行）：
  - 变量模板 `_v`：**0**（`grep` 仅命中内部模板形参 `__v` 与注释，无公开 `_v` 变量模板）；`_t` 别名模板 `using .*_t =`：**0**；`is_aggregate`：**0**。
  - `is_final`：仅注释出现（`:33`、`:5692`）；`is_pod`/`is_literal_type`：仅注释与内部实现用内建 `__is_pod`（`:3421`、`:4380`、`:4420` 用于 `is_trivial`/`is_standard_layout` 等，非公开 trait）。
  - 公开静态数据成员实体：`integral_constant<T,V>::value` 类外定义 `:158`（类 `:128`）、`aligned_union<...>::alignment_value` 类外定义 `:5682`（类 `:5646`）；内部探针 `value` 类外定义沿用 1.1.9（`is_pointer_formable:223`、`pointer_converts_to_voidp:704`、`is_function_size_probe:1571`、`copy_construct_probe:2303`、`constructible_ref_probe:2375`、`constructible1_direct_init_expr_impl:2459` 等）；公开面 2-TU ODR 由既有 `odr_link_test` 锁定（34/34 ctest 中 4 TEST 通过，无回归）。
  - 0 元平凡构造分档（`:3536-3577` `trivial_default_ctor_impl`；`:4620-4632` `trivial_construct_impl_0`）：标准模式条件 `defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE) && (!defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE_0ARG_UNSAFE) || CXX14_TT_CXX11)`；`CXX14_TT_CXX11` 由 `type_traits_language.hpp` 在 `__cplusplus >= 201103L`（MSVC 参考 `_MSVC_LANG`）定义为 1；`_0ARG_UNSAFE` 仅在 GNU 分支定义（`type_traits_probe.hpp`，GCC 5+）。
- **GCC 6.4 基准对照**：`third_party/gcc-6.4/include/c++/6/type_traits:1358-1368`：`is_trivially_constructible`（0 元）直接经 `__is_trivially_constructible(_Tp)`，`is_trivially_default_constructible<T>` 即该 0 元形态；无 C++98 回退近似。→ 1.1.10 前本库在 GCC 标准模式仍走 `__is_trivial` 回退，与基准不符。
- **宿主 std 与内建探针**（`/home/wpx/桌面/tmp/cxx14-1110b4/probe_tt110.cpp`；g++ 15.2.0 / clang++ 22.1.2，`-std=c++14 -O2`，1174 项检查 = 夹具 × trait 对拍）：
  - 修复前：`checks=1174 mismatches=6`（`DefAssign`/`TrivDefaultOnly`/`OnlyAssign` 各 2 项：`is_trivially_default_constructible`/`is_trivially_constructible` cxx14=0 vs std=1；其余 0 失配）。
  - 修复后：g++ `checks=1174 mismatches=0`；clang++ `checks=1174 mismatches=0`（clang 对探针内 `StdLayoutMix`/`AggWithPrivate` 的私有未用成员给 `-Wunused-private-field` 提示，仅探针夹具、非测试 TU；测试 TU 严格档 0 告警）。
  - 内建行为探针（`probe_builtin.cpp`/`probe_std.cpp`，修复前记录）：GCC 15 C++14 对 `DefAssign`/`TrivDefaultOnly`/`OnlyAssign`：`__is_trivial=0`、`__is_trivially_constructible(T)=1`、`__has_trivial_constructor=1`、`__is_trivially_copyable=0`；GCC 6.4 的 `std` 与本库修复后取值一致。
- **C++98 档探针**（`/home/wpx/桌面/tmp/cxx14-1110b4/probe_cxx98.cpp`，`-std=c++98 -O2`，5 夹具 × 7 项）：

| 夹具 | g++ C++98（tdc/tc/triv/tcc/tca/tcb） | clang++ C++98（tdc/tc/triv/tcc/tca/tcb） | 说明 |
|---|---|---|---|
| `ImplicitTriv` | 1/1/1/1/1/1 | 1/1/1/1/1/1 | 全档一致 |
| `UserDtorOnly` | 0/0/0/0/1/0 | 0/0/0/0/1/0 | 用户析构 → 非平凡构造（与 C++14 宿主 std 一致） |
| `UserCopyCtorOnly` | 0/0/0/0/1/0 | 0/0/0/0/1/0 | 用户拷贝构造抑制隐式默认构造 |
| `UserCopyAssignOnly` | **0/0**/0/1/0/0 | **1/1**/0/1/0/0 | 0 元内建边界：GCC C++98 保守判 0（B40 假阴性），Clang C++98 判 1（标准值） |
| `UserCopyCtorAndAssign` | 0/0/0/0/0/0 | 0/0/0/0/0/0 | 一致 |

  → C++98 单元只断言全档稳定值与 `tdc == tc` 形式一致，不硬编码 GCC 保守近似值；精确值由 C++14 标准模式对拍承担。
- **夹具与对拍矩阵**：`support_property_fixtures.hpp` 12 夹具（`ImplicitTriv`/`DefaultedDefault`/`Aggregate2`/`DefaultedDefaultWithUserCopy`/`DefaultedDefaultWithUserCopyAssign`/`ImplicitDefaultWithUserCopyAssign`/`UserCopyCtorOnly`/`DeletedDefault`/`UserDtorOnly`/`DefaultedDefaultAndUserDtor`/`FinalTriv`/`FinalPoly`）；`TT110_PARITY_13` 宏对每夹具 13 项 trait 做 `STRICT_VALUE_EQ`（`is_trivially_default_constructible`/`is_trivially_constructible`/trivially copy/move constructible/assignable/trivially destructible/`is_trivial`/`is_trivially_copyable`/`is_standard_layout`/`is_default_constructible`/`is_constructible`/`is_destructible`），共 **156 项编译期对拍**；另有 22 条标准强制值 `static_assert`（含 BUG-TT-018 回归核心）。
- **模板参数/默认实参/偏特化/SFINAE 证据**：`support_property_templates.hpp` 定义 0–8 元默认实参模板 `tt110_da3`/`tt110_da4`/`tt110_da8`（含函数模板默认实参）与偏特化选择模板 `tt110_ps`（`<int,long>=0`、`<int,int>=1`、`<int*,long>=2`、`<const int,long>=3`、`<const int,int>=3`、`<int*,int>=2`、`<int,int*>=0`）及类外静态成员定义；`type_traits_cxx14_instantiation_test.cpp` + `_tu2.cpp` 以显式实例化定义 / `extern template` 声明 / 跨 TU 探针（`tt110_tu2_implicit_trait_value()`）验证 ODR 与默认实参/偏特化跨 TU 一致。

### 2.2 逐项结论（按 §7.2 A–E 与 C++14 规范清单）

| 项 | C++14 规范/基准 | 结论 | 证据 |
|---|---|---|---|
| 静态/constexpr 数据成员 | [meta.help] `integral_constant::value`；[meta.trans.other] `aligned_union::alignment_value`；[basic.def.odr] 类外定义 | **通过**（无新增缺口；BUG-TT-018 修复后标准模式值精确） | `:158`/`:5682` 类外定义；`odr_link_test` 4 TEST；`type_traits_cxx14_instantiation_test` 显式实例化/跨 TU ODR |
| 变量模板 `_v` | C++17 `[meta]`；C++14 无 | **不提供（C27，不变）** | `grep` 0 公开 `_v`；`neg_is_same_v_not_provided.cpp` |
| 平凡/平凡构造族 | [meta.unary.prop] `is_trivial`/`is_trivially_constructible`/`is_trivially_default_constructible` | **P0 BUG-TT-018 已修复**；C++98 档保守近似登记 B40 | 探针 1174/1174；parity 5 TEST/156 对拍；C++98 unit 5 TEST |
| 标准布局/可平凡拷贝 | [meta.unary.prop] `is_standard_layout`、`is_trivially_copyable` | **通过**（12 夹具对拍一致；`FinalTriv`/`FinalPoly` 覆盖 final 类型） | parity `TT110_PARITY_13`；`static_assert` 绝对断言 |
| 聚合/字面/POD 判定 | C++14 无 `is_aggregate`；`is_pod`/`is_literal_type` 为 C++11 废弃形式（1.1.10 维持不提供） | **C29 新增登记**（`is_aggregate` 不提供）；D01/D02 不变 | `grep is_aggregate` 0；`neg_cxx14_is_aggregate_not_provided.cpp`（C29）；`neg_is_pod_not_provided.cpp`/`neg_is_literal_type_not_provided.cpp` |
| 类级 `final` | [class] `final` 说明符（C++11）；公开 `is_final` 为 C++14 内建但 1.1.6 已裁决不提供（C25） | **通过/维持**（`is_final` 不提供；final 用户类型作 trait 实参正常） | `is_final` 仅注释；`FinalTriv`/`FinalPoly` 对拍与 `FinalUserTypesAndInstantiatedTraits`；`neg_is_final_not_provided.cpp` |
| 模板参数与默认实参 | [temp.param] 默认模板实参/默认函数实参 | **通过**（0–8 元定长 + 默认实参跨 TU 一致） | `tt110_da3/da4/da8`；`DefaultArgumentsAcrossTus` |
| SFINAE / 偏特化 / 显式实例化 | [temp.class.spec]/[temp.explicit]/[temp.special] | **通过**（偏特化选择、`extern template` + 显式实例化定义跨 TU 链接与 ODR 一致） | `PartialSpecializationSelection`、`ExplicitInstantiationAndCrossTuOdr`；`support_property_templates.hpp` |
| 对齐/属性/TLS（1.1.8 复核不回退） | 1.1.8 §13 | **未回归**（原有 `align_attr_tls`/`virtual_final`/`class_matrix` 测试仍全绿） | ctest 37/37；`type_traits_cxx14_align_attr_tls_test` 等 19 个 cxx14 TU |

## 3. P0 判定与修复

### 3.1 判定 = 1（BUG-TT-018）

- **现象**：GCC 15.2.0 `-std=c++14` 下，`cxx14::is_trivially_default_constructible<T>` 与 `cxx14::is_trivially_constructible<T>` 对「隐式/显式 defaulted 平凡默认构造 + 用户自定义拷贝赋值或拷贝构造/析构」类判 `false`，而 C++14 标准（[meta.unary.prop]/[class.ctor]）与宿主 `std::`、GCC 6.4 `std` 均判 `true`。探针 1174 项中 6 项失配（`DefAssign`/`TrivDefaultOnly`/`OnlyAssign` × 2 trait）。
- **根因**：0 元内建分档把「GCC 5+ 且 `_0ARG_UNSAFE`」整体归入保守分支，未区分 `-std=c++11/14` 标准模式；实际 `_0ARG_UNSAFE` 问题只在 `-std=c++98` 档（GCC 5–9 对不可默认构造类硬错误、GCC 10–13 把 const/引用成员类判真），标准模式下 `__is_trivially_constructible(T)` 安全精确（GCC 6.4 即如此）。
- **定级依据**：§7.3 P0 定义「公开类型的 C++14 强制可观察属性错误」——`is_trivially_default_constructible`/`is_trivially_constructible` 的 C++14 标准强制值与库值不符，且触发面为全部 `-std=c++11/14` 下的 GCC 5+（含本机 GCC 15.2）→ **P0**。

### 3.2 修复

- 文件：`include/cxx14/type_traits/type_traits.hpp`（+18/−9，5736→5744 行；未改平台头/公开面/其它值）。
- 改动 1（`trivial_default_ctor_impl`，`:3536-3542`）：`#if` 条件 `defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE) && (!defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE_0ARG_UNSAFE) || CXX14_TT_CXX11)`；`-std=c++11/14` 走 `integral_constant<bool, __is_trivially_constructible(T)>`（GCC 6.4 `type_traits:1358-1368` 同形）；C++98 保守分支不动（`：3543-3566`，`__is_trivial`）。
- 改动 2（`trivial_construct_impl_0`，`:4620-4632`，条件 `:4622-4624`）：同一条件；标准模式走 `__is_trivially_constructible(T)`（`:4625`），否则回落 `trivial_default_ctor_impl<T>`（`:4629`）。
- 注释同步：`:3523-3535` 与 `:4627-4628` 写明三档与 B40/BUG-TT-018 依据。
- 验证：修复后 `probe_tt110` g++/clang++ 均 `checks=1174 mismatches=0`；C++98 档探针行为不变（`probe_cxx98` 表见 §2.1）；新增 parity/instantiation/unit 测试与既有 37 个 ctest 全绿。

## 4. 新增测试

- **C++14 正向（`-std=c++14`；C++14 标准模式；`tests/cxx14/type_traits/`）**：
  - `type_traits_cxx14_trivially_default_parity_test.cpp`（278 行）：5 TEST——`FixturesMatchHostStd`（12 夹具 × 13 trait = 156 项 `STRICT_VALUE_EQ` 对拍）、`StandardForcedValuesForDefaultedFixtures`、`ZeroArgConstructibleFormsAgree`、`SfinaeDispatchUsesTriviallyDefaultConstructible`（`enable_if` 分派 + `is_trivially_constructible<T, T&>`）、`TypeMembersAndFinalUserTypes`；27 个 `CONTRACT` 标记（B02/B05/B08/B11/B14/B17/B20/B23/B25/B26/B27/B28/B29/B40、A26/A29/A30/A31）。
  - `type_traits_cxx14_instantiation_test.cpp`（156 行）+ `_tu2.cpp`（92 行，2-TU 辅助，由 CMake 自动链接）：4 TEST——`ExplicitInstantiationAndCrossTuOdr`、`DefaultArgumentsAcrossTus`、`PartialSpecializationSelection`、`FinalUserTypesAndInstantiatedTraits`；13 标记。
  - helper：`support_property_fixtures.hpp`（12 夹具）、`support_property_templates.hpp`（0–8 元默认实参/偏特化模板 + 类外静态成员定义）。
- **C++98 正向（`tests/unit/type_traits/trivially_default_parity_test.cpp`，210 行）**：5 TEST——`PlainFixturesAreTrivial`、`ImplicitTrivialDefaultWithUserAssign`、`UserCopyCtorSuppressesImplicitDefault`、`UserDtorMakesCopyableNonTrivial`、`ZeroArgFormsAgreeAndTypeMembers`；34 条 `static_check` + 32 条 `EXPECT_*`；16 个 `CONTRACT` 标记（B02/B05/B08/B23/B25/B26/B40）；只断言全档稳定值与 `tdc == tc` 形式一致，不硬编码 GCC/Clang 分支近似值。
- **C++14 负向**：`tests/negative/type_traits/neg_cxx14_is_aggregate_not_provided.cpp`（C29，`NEG-STD: c++14`，`NEG-EXPECT: is not a member|no member named`）；g++ 报 `'is_aggregate' is not a member of 'cxx14'`、clang++ 报 `no member named 'is_aggregate' in namespace 'cxx14'`，均命中。
- **用例有效性**：parity 的 156 项对拍在修复前会因 3 夹具 × 2 trait = 6 项失败（探针实证）；修复后全绿；C29 负向在 C++17 trait 若误入公开面时会失败（`is_aggregate` 为 C++17 设施，C++14 参照无）。

## 5. B 类边界登记（P1/B；B40）与 C 类登记（C29）

- **B40（§1 B40 / §7 #26 / §8 #9）**：C++98 档 0 元平凡构造内建保守近似。
  - 背景：GCC 5–9 的 `__is_trivially_constructible(T)` 0 元在 `-std=c++98` 档对不可默认构造类会硬错误、GCC 10–13 把 const/引用成员类判真；故仅 C++98 档类/联合回退 `__is_trivial`，代价是「隐式平凡默认构造 + 用户自定义拷贝赋值」类假阴性（GCC C++98 判 false，标准/Clang/宿主 std 判 true）。
  - 现状：标准模式（C++11/14）已精确（BUG-TT-018 修复）；C++98 近似保留并登记；C++98 探针实证见 §2.1 表；Clang `-std=c++98`（0 元安全内建）含 const 非类成员类返回真（既有登记，未构造实例用例）。
  - 测试处理：C++14 标准模式由 parity 对拍承担精确值；C++98 unit 只断言全档稳定值/形式一致；不按编译器宏分支。
- **C29（§1 C29）**：`is_aggregate<T>::value`（C++17 [meta.unary.prop]）—— C++14 参照无此 trait，公开面**不提供**；`__is_aggregate` 仅平台内建可用。证据：`neg_cxx14_is_aggregate_not_provided.cpp`（`NEG-STD: c++14`）；`grep is_aggregate` 0。
- **既有边界不回退**：B39（1.1.9 内部探针 `value` 类外定义）保持；B37/B38（1.1.8 标准属性/TLS）保持；C25 `is_final` 维持不提供。

## 6. P2 与文档交接

- **P2 = 2**：①新增测试（C++14 3 TU/9 TEST、C++98 1 TU/5 TEST、C29 负向 1 条）；②契约 `docs/test-contract/type_traits.md` 同步（§0 概览/计数/测试目录/契约维护/完成状态；§1 表头计数与行前缀、B40 行、C29 行；§3 57→58 条与 #58 行；§6 核对清单计数与 1.1.10 项；§7 #26；§8 #9；§10 BUG-TT-018；新增 §15 1.1.10 复核）与本报告。
- **契约对账**：`python3 tools/check_contract_refs.py --repo . --module type_traits` → 5 项 PASS；A/B 行 93 条（A53+B40）、契约标记 261 个/27 文件、无幽灵标记（C29 为 C 行，无标记要求，按 §3 负向清单登记）。
- **索引**：`docs/验证/1.1.10/README.md` 的模块行（type_traits/task-240）由 T1/lead 维护，本 worker 未改；请 lead/T1 按本报告更新状态与 P0 列。

## 7. 验证命令与结果（真实执行，2026-12-24）

| 项 | 命令（工作目录 `/home/wpx/桌面/tmp/cxx14-1110b4` 或仓库根） | 结果 |
|---|---|---|
| 修复后探针（g++） | `g++ -std=c++14 -O2 -Wall -Wextra -I../cxx14-111-base/include probe_tt110.cpp -o pt_g && ./pt_g` | `checks=1174 mismatches=0` |
| 修复后探针（clang++） | `clang++ -std=c++14 -O2 -w -I../cxx14-111-base/include probe_tt110.cpp -o pt_c && ./pt_c` | `checks=1174 mismatches=0`（严格告警仅探针夹具 `-Wunused-private-field`） |
| C++98 探针（两编译器） | `g++/clang++ -std=c++98 -O2 -w -I../cxx14-111-base/include probe_cxx98.cpp` | 5 夹具矩阵见 §2.1 |
| C++14 严格档编译运行（g++ 15.2.0） | `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include` 编译 3 TU + `-L. -lgtest_main -lgtest` 链接 | 0 告警；运行 **9/9 PASS**（parity 5 + instantiation 4） |
| C++14 严格档编译运行（clang++ 22.1.2） | 同上，编译器换 `clang++` | 0 告警；运行 **9/9 PASS** |
| C++98 单元严格档（g++ / clang++） | `g++/clang++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include trivially_default_parity_test.cpp` + gtest 链接运行 | 两编译器 0 告警；**5/5 PASS** |
| 负向（g++） | `python3 tools/run_negative_tests.py --repo . --module type_traits --cxx g++` | **58/58 PASS**（含新增 C29；FAIL 0） |
| 负向（clang++） | `python3 tools/run_negative_tests.py --repo . --module type_traits --cxx clang++` | **58/58 PASS** |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module type_traits` | 5 项 PASS；A/B 行 93 条；标记 261 个/27 文件；幽灵 0 |
| 纯净度门禁 | `python3 tools/test_purity.py --repo . --module type_traits --gate` | 16 项 0 FAIL（R1–R16 计数全 0）；扫描 37 gtest TU/4 辅助 TU/58 负向/6 helper 头，合计 105 文件 |
| 测试包含粒度 | `python3 tools/check_test_includes.py --repo .` | 检查 1545 条 cxx14 include；**3 条 FAIL 均属 `tests/cxx14/algorithm/**`、`tests/unit/algorithm/**`（其它 worker 写域），本模块 0 FAIL** |
| 许可头 | `python3 tools/check_license_headers.py --repo .` | `total=1236 derived=68 self=1168 bad=0` |
| 平台/层守卫 | `python3 tools/platform_guard.py --repo . --gate`；`python3 tools/layer_guard.py --repo . --gate` | platform_guard 10 项 FAIL 0；layer_guard PASS（头文件 162，include 边 654，违规 0，悬空 0） |
| 空白/符号检查 | `git diff --check` | rc=0 |
| 独立 CMake/Ninja 构建 + ctest | `cmake -S ../cxx14-111-base -B tt/build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON && ninja -C tt/build -j2 <37 个 type_traits 目标> && ctest -R type_traits --output-on-failure -j2` | 构建 84 步成功；**37/37 PASS**（unit 16 + cxx14 19 + regression 2），耗时 0.13 s |

### 未执行声明

- **未执行**：MSVC/Win32 实机、GCC 6.4 实机、GCC 4.4.7/5.4/9.5 实机、macOS 双编译器；`-m32` 探针本轮未做（1.1.8/1.1.9 已做过对齐/ODR `-m32`）；全量库构建与其它模块 ctest；`-fno-exceptions`/`-fno-rtti` 组合；`coverage_report.py` 覆盖率门禁（本轮未做覆盖率构建）；三机 8 配置（按计划留待打 tag 前 `docs/验证/1.1.10-three-machine.md`）。
- 上述未执行项不得视为已通过；本报告结论仅基于本机 g++ 15.2.0 / clang++ 22.1.2 实测。

## 8. 跨模块风险、遗留与未执行事项

- **跨模块观察（只读，不属本模块写域，报 lead / 对应 owner）**：
  1. `python3 tools/check_test_includes.py --repo .` 报 3 条 FAIL，均为 algorithm 模块新测试直连 `cxx14/algorithm/numeric.hpp`（非伞头/模块聚合头）：`tests/cxx14/algorithm/algorithm_cxx14_template_instantiation_test.cpp:24`、`..._tu2.cpp:17`、`tests/unit/algorithm/type_member_test.cpp:29`（2026-12-24 实测，系其它 worker 未完成改动）。
  2. `git status` 显示其它模块（algorithm/concurrency/container/smart_ptr 等）有未提交/未跟踪改动，本模块未触碰；共享平台头 `detail/platform/**` 未改。
  3. `docs/验证/1.1.10/README.md` 索引与 `docs/test-contract/cxx14.md` 共享计数由 T1/umbrella-version（task-257/task-236）维护，本轮未改；本报告 §0 的模块增量（type_traits：+1 TU/+5 TEST unit，+3 TU/+9 TEST cxx14，+1 负向，契约 126→128 行 A53/B40/C29/D6，报告 1 份）供其同步。
- **遗留/待跟进**：
  - MSVC `-std:c++14` 下 `CXX14_TT_CXX11` 经 `_MSVC_LANG` 生效路径未实机；GCC 6.4 实机未跑（仅源码对照 `type_traits:1358-1368`）。
  - GCC 4.4–4.9 经典集（`CXX14_TT_CLASSIC`，`__has_trivial_constructor` 假阳性路径）未实机，沿用既有登记。
  - C++98 档 GCC 保守近似（B40）属既有设计边界；若后续为 GCC `-std=c++98` 引入安全 0 元探针可升级为精确路径并按 §15 更新 B40。
  - Clang `-std=c++98` 含 const 非类成员类 `is_trivially_default_constructible` 判真形态仅源码/探针记录，未构造专门测试（C++98 单元按稳定值口径）。
  - `coverage_report.py --gate` 未跑；`-m32` 未跑。

## 9. 结论

- **P0 = 1（BUG-TT-018，已修复）**：GCC 5+ `-std=c++11/14` 档 0 元平凡构造内建被误归保守近似，导致 `is_trivially_default_constructible`/`is_trivially_constructible` 在 3 类夹具上相对 C++14 标准/GCC 6.4/宿主 std 假阴性；两处 `#if` 条件补 `|| CXX14_TT_CXX11` 后探针 1174/1174 一致，公开面/平台头/其它值未改。
- **P1 = 0**；新增 **B40** 边界（C++98 档 0 元内建保守近似）与 **C29**（`is_aggregate` C++14 不提供）。
- **P2 = 2**：C++14 正向 3 TU/9 TEST、C++98 正向 1 TU/5 TEST、C29 负向 1 条；契约 126→128 行（A 53 / B 40 / C 29 / D 6）、§7 #26、§8 #9、§10 BUG-TT-018、§15 与本报告同步。
- **测试与门禁**：严格档两编译器（C++14 9/9、C++98 5/5）、负向 58/58（两编译器）、`test_purity` 16 项 0 FAIL、`check_contract_refs` 5 项 PASS、独立 ctest 37/37、license bad=0、platform_guard/layer_guard PASS、`git diff --check` rc=0。
- **未执行声明**：见 §7；MSVC/Win32、GCC 6.4、旧 GCC、macOS、`-m32`、全量构建、覆盖率与三机配置未实机，结论以本机实测为限。
