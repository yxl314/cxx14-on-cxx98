# utility 模块 1.1.10 审查报告（类型 / 成员 / 模板属性）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.10（类型 / 成员 / 模板属性：类类型属性（平凡性/标准布局/多态/抽象/final/聚合）、元素类型映射、默认构造约束与隐式默认构造判定、`pair`/序列/`piecewise_construct_t` 的类型与成员面；1.1.6–1.1.9 结论沿用不回退） |
| 模块 | utility（公开头 2 个：`include/cxx14/utility/utility.hpp` 330 行、`include/cxx14/utility/index_sequence.hpp` 201 行；`pair` 语义实体 `include/cxx14/detail/container/pair.hpp` 835 行；库实现头改动 1 文件：`pair.hpp` +64/−6；`utility.hpp`/`index_sequence.hpp` 0 改动） |
| 任务 | `task-254`（1.1.10 模块队列；worker w118b-4 完成） |
| 分支 / 基线提交 | `ver1110/integration` @ `c64f4bf7`（工作区含 lead 与其它 worker 未提交改动；只读基线，未 commit / 未切分支 / 未建 worktree） |
| 审查日期 | 2026-12-24 |
| 结论 | **P0 = 1（已修复：BUG-UTILITY-009，`pair()` 默认构造 C++11+ 档无约束 → GCC 6.4 式隐式/显式双约束）**；P1 = 0；P2 = 4（新增 C++14 类型属性/默认构造矩阵测试 1 TU/3 TEST、新增 3 条负向、`pair_test.cpp` K1 残留断言、契约 §15 与本报告）；**B 类边界新增 1 项（B6，B5 派生 `trivially_copyable` 编译器分歧），K1 收窄为 C++98 残留、K5 延伸登记**；1.1.5–1.1.9 结论不回退；负向 23→26；`tests/cxx14/utility/` 6 TU/27 TEST → 7 TU/30 TEST |
| 测试 | 新增 `tests/cxx14/utility/utility_cxx14_type_attr_matrix_test.cpp`（final 收口后 431 行 / 3 TEST / 9 条 `CONTRACT:` 标记）；新增 3 条负向（`neg_cxx14_pair_default_ctor_no_default_element.cpp`、`neg_cxx14_pair_default_ctor_explicit_element_copy_list.cpp`、`neg_cxx98_pair_default_ctor_no_default_element.cpp`）；更新 `neg_utility_thread_local_no_default_ctor.cpp` 注释、`tests/unit/utility/pair_test.cpp:TraitsConstraints`（K1 残留断言）、`tests/unit/utility/support_utility.hpp`；既有 `tests/cxx14/utility/` 6 TU/27 TEST 与 `tests/unit/utility/` 12 TU/68 TEST 全量重跑通过 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64，Linux 7.0.0-31-generic）：新矩阵测试 C++14 严格档 3/3 PASS ×2 编译器；`pair_test.cpp` C++98 严格档 7/7 PASS ×2；`tests/cxx14/utility/` 7 TU/30 TEST 经 ctest 通过；负向 26/26 PASS ×2；契约 5/5 PASS（A/B 39 条、B 边界 6 条、标记 187 个/20 文件）；纯度 16/16；独立 Ninja 构建 + `ctest -R utility` 23/23 PASS；includes 0 违规、license bad=0、platform 10/0、layer 0 违规、install_export 0 违规、`git diff --check` rc=0 |
| 文件清单 | 修改 `include/cxx14/detail/container/pair.hpp`、`tests/unit/utility/pair_test.cpp`、`tests/unit/utility/support_utility.hpp`、`tests/negative/utility/neg_utility_thread_local_no_default_ctor.cpp`、`docs/test-contract/utility.md`；新增矩阵测试、3 条负向、本报告；**未改** `utility.hpp`、`index_sequence.hpp`、`tests/cxx14/utility/` 既有文件、其它模块头/平台头/CMake/tools/version |
| 独立构建/验证目录 | `/home/wpx/桌面/tmp/cxx14-1110b4/`（探针 `utility/probe_pair_def.cpp`、`probe_pair_matrix.cpp`、`probe_imp.cpp`、`probe_tdc.cpp`、`probe_k1_98.cpp`、`probe_tc*.cpp`；严格档对象与二进制 `utility/strict/`；自建 gtest 静态库；`build/` 为独立 Ninja 构建目录） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **1** | **BUG-UTILITY-009**：`pair()` 默认构造在 C++11+ 档原为无约束成员函数，元素不可默认构造/引用元素时仍"声明可用"——g++ 15.2 下 `is_default_constructible<pair<NoDef,int>>` 等合法查询经 `type_traits::construct_probe`（`sizeof(new U)`）**硬错误**，clang++ 22.1 下误判 `is_default_constructible=1`（std/GCC 6.4=0）。已按 GCC 6.4 `stl_pair.h:211-230` + `type_traits:1372-1399` 恢复 C++11+ 档隐式/显式双约束模板（`pair.hpp`），C++14 档 `is_default_constructible<pair<NoDef,int>>`/`pair<int&,int>` 本库=0=std；C++98 档保留无条件 `pair()`（K1 收窄）。 |
| **P1** | **0** | 其余类型/成员/模板属性审计未见既有可观察缺陷：pair 元素形态（可默认/显式默认/隐式默认/聚合/多态/抽象/final/引用/move-only/const 首元素）× 10 项类型属性在 g++/clang++ 下 cxx14==std 全等；`piecewise_construct_t` 与 `integer_sequence` 族属性对拍通过；`__is_aggregate` 下 `index_sequence`（本库派生类）非聚合为 K5 延伸边界（C++14 无标准 aggregate trait，不构成标准违规）。 |
| **P2** | **4** | ① 新增 C++14 矩阵测试（3 TEST / 9 标记）；② 新增 3 条负向并更新 TLS 负向注释；③ `pair_test.cpp` 补 K1 C++98 残留断言 + 修正过期注释、`support_utility.hpp` 注释；④ 契约 §0/§1 #2/§1.5 B6/§3 #24–#26/§7 K1/K5/§8/§15 + 本报告 |
| B 类 | 新增 1 | **B6**：B5（tag 移动载体）派生，`pair<move_only,int>` 的 `is_trivially_copyable` 宿主编译器分歧（clang++=1 / g++=0；std/GCC 6.4=0），不重开 B5；**K1 收窄**为 C++98 残留、**K5 延伸**记录 `index_sequence` 聚合形态差异——登记于契约 §1.5/§7 |
| C / D 类 | 不变 | C1 `piecewise_construct_t` 受限载体、C24–C28（`is_final`/`is_literal_type`/`is_aggregate`/`_t`/`_v` 不提供）、D1 #40 `rel_ops` 不提供沿用；1.1.6–1.1.9 结论与计数不回退 |

## 1. 范围、口径与基线

- **范围**（`接口属性审查范围.md` §7.2 T0-属性 + 1.1.10 计划书 §2）：类型 / 成员 / 模板属性。本模块审计对象：`pair` 类类型属性与元素类型映射（`T1`/`T2`/`first_type`/`second_type`/`first`/`second` 类型面）、`pair` 默认构造的约束与隐式默认构造判定、`pair` 各特殊成员/转换构造/赋值的 trait 面、`piecewise_construct_t` 类型与 `piecewise_construct` 常量、`integer_sequence`/`make_integer_sequence`/`index_sequence`/`make_index_sequence`/`index_sequence_for`/`seq_at` 与 `tuple_size`/`tuple_element` 的成员/类型面、`make_pair` 返回类型与 `get` 类型面、公开 trait 缺失项（C 类）。
- **唯一基准**：`third_party/gcc-6.4/`（`include/c++/6/` 的 `bits/stl_pair.h`、`type_traits`、`bits/utility.h`、`bits/stl_pair.h` 注释行；实现定义项锁 GCC 6.4）；C++14 标准条款为语义准绳；宿主 `std::`（g++ 15.2 / clang++ 22.1）仅作标准强制可观察语义的对照，不替代 GCC 6.4。
- **基线**：分支 `ver1110/integration`，起点 `c64f4bf7`（含 1.1.10 T1 审查专章与其它 worker 部分改动）；1.1.9 utility 复核基线（P0=3、A/B 39 行、B 边界 5 条、负向 23、`tests/cxx14/utility/` 6 TU/27 TEST、`tests/unit/utility/` 12 TU/68 TEST）不回退；`pair` 实体归 utility 语义（范围 §8）。
- **写域**：`include/cxx14/detail/container/pair.hpp`、`tests/cxx14/utility/**`、`tests/negative/utility/**`、`tests/unit/utility/**`、`docs/test-contract/utility.md`、`docs/验证/1.1.10/utility.md`；未改其它模块头、共享平台头、CMake、tools、根文档、version；未 commit / 未切分支 / 未 push / 未 ssh。
- **规则**：`docs/铁面测试规范.md` R1–R16（无平台/编译器/标准宏、无条件编译、无 detail include、无恒真断言、每 TEST 有断言）；负向恰 1 条 `NEG-EXPECT` + 1 处 `NEG-LINE`、`NEG-STD` 标注；报告 9 节 + 头部表。

## 2. 审计：类型 / 成员 / 模板属性

### 2.1 默认构造约束（P0 命中）

**现象**（1.1.9 版本 `pair.hpp` 默认构造为无条件 `pair() : first(), second() {}`）：

- `probe_pair_def.cpp`（g++ 15.2，C++14）：`cxx14::is_default_constructible<pair<NoDef,int>>`、`pair<int&,int>`、`pair<int,int&>`、`pair<int&,int&>` 直接查询全部**硬错误**：`value-initialization of reference type 'int&'`、`no matching function for call to 'ND::ND()'`，错误路径为 `type_traits.hpp:4473 construct_probe`（`sizeof(new U)`）经 `is_default_constructible` → `construct_impl_0_dispatch`（g++ 定义 `CXX14_TT_DEFAULT_CONSTRUCT_PROBE` 时 `__is_constructible(T) && default_construct_probe_dispatch<T>::value`）。即：合法 C++14 类型查询在 GCC 15 宿主上不可用。
- clang++ 22.1：无 0 参默认构造探针，不硬错，但 `cxx14::is_default_constructible<pair<NoDef,int>>=1`、`pair<int&,int>=1`；宿主 `std::is_default_constructible<std::pair<NoDef,int>>=0`。GCC 6.4 `is_default_constructible` 基于 `__is_constructible`，`pair()` 为约束模板 → 参考值 0。
- `pair<NoDef,int>` 默认构造还使 `pair<NoDef,int>` 在 g++ 上无法进入任何需 `is_default_constructible` 判定的 SFINAE 场景（硬错误非 SFINAE）。

**GCC 6.4 参照**：`third_party/gcc-6.4/include/c++/6/bits/stl_pair.h:211-230` 为两条默认构造模板：

```
template<typename _U1 = _T1, typename _U2 = _T2,
         typename enable_if<__and_<__is_implicitly_default_constructible<_U1>,
                                   __is_implicitly_default_constructible<_U2>>::value,
                            bool>::type = true>
constexpr pair() : first(), second() { }
template<typename _U1 = _T1, typename _U2 = _T2,
         typename enable_if<__and_<is_default_constructible<_U1>,
                                   is_default_constructible<_U2>,
                                   __not_<__and_<__is_implicitly_default_constructible<_U1>,
                                                 __is_implicitly_default_constructible<_U2>>>>::value,
                            bool>::type = false>
explicit constexpr pair() : first(), second() { }
```

`__is_implicitly_default_constructible` 在 `type_traits:1372-1399`（`__helper(const _Tp&)` + `__test(const _Tp&, decltype(__helper<const _Tp&>({}))* = 0)`，`__and_<is_default_constructible<_Tp>, __is_implicitly_default_constructible_safe<_Tp>>`）。C++98 分支持续写无约束 `pair()`（`gcc-6.4` 分支同为 C++98 单实现）。

### 2.2 类型属性矩阵（pair 元素形态 / 设施）

- 探针 `probe_pair_matrix.cpp`（14 pair 型 × 15 trait：`is_empty`/`is_standard_layout`/`is_trivial`/`is_trivially_copyable`/`is_polymorphic`/`is_abstract`/`has_virtual_destructor`/`is_destructible`/`is_trivially_destructible`/`is_nothrow_destructible`/`is_default_constructible`/`is_nothrow_default_constructible`/`is_copy_constructible`/`is_copy_assignable`/`is_move_constructible`）：修复后在 g++ 15.2 与 clang++ 22.1 上 cxx14==std 全部相等（0 差异）。
- `probe_imp.cpp`（复刻 GCC 6.4 `__is_implicitly_default_constructible`）10 组 pair 类型 `imp`/`is_default_constructible`/`is_copy_constructible`/`is_copy_assignable` 两编译器全等：`pair<int,int>` 1/1、`pair<ND,int>` 0/0、`pair<ED,int>` 0/1、`pair<ID,int>` 1/1、`pair<DD,int>` 1/1、`pair<int&,int>` 0/0、`pair<int&,int&>` 0/0、`pair<MO,int>` 1/1（CC=0/CA=0）、`pair<const int,int>` 1/1（CA=0）、`pair<ED,ND>` 0/0。
- `probe_tdc.cpp`：`is_trivially_default_constructible`/`is_constructible`/`is_nothrow_default_constructible`/`is_trivially_copy_constructible`/`is_move_constructible` 对 `pair<int,int>`、`pair<ND,int>`、`pair<ED,int>`、`pair<DD,int>`、`pair<int&,int>`、`piecewise_construct_t`、`index_sequence` 全部 cxx14==std（两编译器；`pair` TDC=0，`piecewise_construct_t` C++14 档 TDC=1）。
- 设施类型：`piecewise_construct_t` 10 项属性对拍通过（1.1.9 已 `= default` 显式默认构造）；`integer_sequence<int,0,1,2>`/`make_integer_sequence<int,3>`/`index_sequence<...>`/`make_index_sequence<3>`/`seq_at` 非 aggregate 属性（empty/standard_layout/trivial/trivially_copyable/destructible）与 std 对拍通过；`_Index_range` 为空聚合；`integer_sequence` 以 `_Index_range` 为序列编码形参（非派生），其 10 项属性与 std `integer_sequence` 对拍通过；`index_sequence` 派生自 `integer_sequence`（K5 延伸：非聚合）。

### 2.3 公开 trait 缺失项（C 类，保持）

- 本库不提供 `is_final`、`is_literal_type`、`is_aggregate`、`is_pod`、`_t`/`_v` 别名（`type_traits.hpp:32-33` 归属 C 类；C24 `is_final`、C25/C26/C27 `_t`/`_v`、C28 `void_t`）；1.1.10 矩阵测试只用公开 trait，不消费 `__is_*` 内建（仅探针用）。
- `pair` 的 aggregate 性：本库 `pair` 有用户声明构造，`__is_aggregate=0`（std 0），`pair` 非 final（B 段落 1.1.7 不回退）。
- `index_sequence` 聚合延伸（K5）：`cxx14::index_sequence` 为派生类（`__is_aggregate`=0），std alias 为聚合=1；C++14 无标准 aggregate trait，故不列缺陷；契约 §7 K5 已登记延伸。

### 2.4 无新增属性 / 对齐 / TLS 消费点

- 1.1.8 审计结论保持：公开头与 `pair` 实体无 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 消费点、无对齐指示符、无内部 TLS 载体（`piecewise_construct` 为命名空间级 `const`）；本轮 `pair.hpp` 新增代码仅模板/`static const bool`/`typedef`，未引入属性、TLS、对齐或公开 API。
- 标准属性/对齐/TLS 行为继续由 1.1.8 测试锁定（`utility_cxx14_attr_align_tls_test.cpp` 5 TEST / 3 标记 B1–B3），本轮未改。

## 3. P0 判定与修复

| 项 | 内容 |
|---|---|
| 编号 | **BUG-UTILITY-009**（1.1.10 P0-1） |
| 位置 | `include/cxx14/detail/container/pair.hpp:622-641`（默认构造块）与 `:570-602`（新增约束辅助） |
| 缺陷 | C++11+ 档 `pair()` 无元素默认构造/隐式默认构造约束：g++ 15.2 上 `is_default_constructible<pair<NoDef,int>>` 等触发 `type_traits::construct_probe` 硬错误；clang++ 上误判为 `true`；元素默认构造为 `explicit` 时 `pair<ED,int> p = {};` 被错误接受（GCC 6.4/std 拒绝 copy-list-init） |
| 修复 | C++11+ 档恢复 GCC 6.4 双约束模板：非 explicit 版要求两元素均 `__pair_implicitly_default_constructible`（`is_default_constructible && ` 探针 `{}` 可行性，复刻 `__is_implicitly_default_constructible`）；explicit 版要求两元素均可默认构造且至少一个非隐式；均不满足时 `pair()` 不参与重载。`#if CXX14_TT_CXX11` 分支，C++98 档保留无条件 `pair()`（K1） |
| 验证 | 修复后：C++14 档 `is_default_constructible<pair<NoDef,int>>`/`pair<int&,int>` 本库=0=std（静态断言与运行期）；`pair<ED,int> p = {};` 被负向用例锁定拒绝；`pair<ED,int> p;` 与 `pair<DD,int> p;` 仍可用（矩阵运行期）；`pair<int,int>` 等既有行为不变；header 三标准档编译通过；负向 `neg_cxx14_pair_default_ctor_no_default_element.cpp`/`neg_cxx14_pair_default_ctor_explicit_element_copy_list.cpp` 编译失败 PASS |
| 影响面 | 仅 `pair` C++11+ 默认构造声明面；`tests/cxx14/utility/` 既有 6 TU 与 `tests/unit/utility/` 12 TU 全部重跑通过；无跨模块破坏 |

**实现要点**（`pair.hpp`）：

- 辅助 `__pair_implicit_default_probe<_Tp>`（`:570-601`）：`__helper(const _U1&)` 无定义 + `__test(const _U1&, decltype(__helper<const _U1&>({}))* = 0)`，SFINAE 判定 `const _Tp&` 能否绑定 `{}`；`__pair_implicitly_default_constructible<_Tp>` 组合 `is_default_constructible` 与探针。
- 默认构造（`:622-641`）：`#if CXX14_TT_CXX11` 两条 `template <typename _U1 = _T1, typename _U2 = _T2, typename enable_if<..., bool>::type = true/false>` 模板，非 explicit 版 `CXX14_DETAIL_CONSTEXPR pair() : first(), second() {}`，explicit 版 `explicit CXX14_DETAIL_CONSTEXPR pair()`；`#else` 保留原无条件 `pair()`。
- 头注释同步（`:42-46`）说明 C++98 边界 K1 与 C++11+ 双约束。

## 4. 测试变更

### 4.1 新增 C++14 矩阵测试

`tests/cxx14/utility/utility_cxx14_type_attr_matrix_test.cpp`（final 收口后 431 行，3 TEST，9 条 `// CONTRACT: utility:<行>` 标记：1、2、22、32、34、35、37、B5、B6）：

- `UtilityTypeAttrMatrix.PairDefaultCtorConstraintParity`（BUG-UTILITY-009 回归）：15 组 pair 型 `default_ctor_parity<C,S>`（is_default_constructible/is_nothrow_default_constructible/is_constructible/is_copy_constructible/is_copy_assignable）与 std 对拍（final 收口：`is_nothrow_default_constructible` 固定 GCC 6.4 值 `false`，不再与宿主 std 对拍，见 §8）；复刻 GCC 6.4 隐式默认构造探针 `implicit_default_probe<T>` 对拍；运行期默认初始化（`pair<int,int>`、`pair<explicit_default_element,int>`、`pair<defaulted_default_element,int>`、`pair<implicit_default_element,int>`）、引用绑定（`pair<int&,int>`）、copy-list-init 拒绝（`pair<explicit_default_element,int> = {}` 为负向）。
- `UtilityTypeAttrMatrix.TypeAttributeParityMatrix`：`type_attr_parity<C,S>` 10 项（is_empty/is_standard_layout/is_trivial/is_trivially_copyable/is_polymorphic/is_abstract/has_virtual_destructor/is_destructible/is_trivially_destructible/is_nothrow_destructible）；pair 15 型 + 元素夹具 + 设施类型（`piecewise_construct_t`、`make_integer_sequence`、`integer_sequence`、`make_index_sequence`、`index_sequence`、`tuple_size`、`tuple_element`、`seq_at`、`decltype(make_pair)`）；运行时读取 `integer_sequence::size`、`tuple_size`、`seq_at::value`。
- `UtilityTypeAttrMatrix.BoundaryMoveOnlyTagCarrier`：B5（`pair<move_only,int>` 不可移动构造、tag 移动可用）与 B6（std pair 非 trivially copyable；本库 tc 值与元素夹具 parity 只断言与 std 一致项，不固化 clang/gcc 分歧值）。
- 夹具仅本地匿名 namespace 定义，只 include 公开聚合头 `cxx14/utility/utility.hpp`、`cxx14/type_traits/type_traits.hpp`、gtest 与标准头；无 detail include / 条件编译 / 平台宏。

### 4.2 负向 +3（23→26）

| 文件 | NEG-STD | 契约点 / 期望 |
|---|---|---|
| `neg_cxx14_pair_default_ctor_no_default_element.cpp` | c++14 | BUG-UTILITY-009 回归：`pair<no_default,int> p;` 编译失败（`no matching function\|no matching constructor\|no default constructor\|use of deleted function`） |
| `neg_cxx14_pair_default_ctor_explicit_element_copy_list.cpp` | c++14 | `pair<explicit_default,int> p = {};` copy-list-init 被 explicit 默认构造拒绝（`explicit constructor\|explicit in copy-initialization\|converting to`） |
| `neg_cxx98_pair_default_ctor_no_default_element.cpp` | c++98 | K1 残留：C++98 档 `pair()` 无条件声明，`pair<no_default,int> p;` 编译失败（诊断落在 `pair.hpp` 元素初始化处） |

- 更新 `tests/negative/utility/neg_utility_thread_local_no_default_ctor.cpp` 说明注释（C++14 档已约束化，C++98 档 K1 残留）；用例行为与 NEG-EXPECT 不变。
- 负向清单 §3 增 #24–#26；`tests/cxx14/utility/` 6 TU/27 TEST → **7 TU/30 TEST**；`tests/unit/utility/` 12 TU/68 TEST 不变；负向 23 → **26**。

### 4.3 单元测试（C++98 档）

- `tests/unit/utility/pair_test.cpp:TraitsConstraints` 增 K1 C++98 残留断言：`is_default_constructible<pair<no_default,int>>` 本库=1、`pair<int&,int>` 本库=1（std=0，C++98 无法表达约束）；修正过期注释指向新矩阵测试。
- `tests/unit/utility/support_utility.hpp:250` 注释更新（K1 残留边界、1.1.10 起 C++14 档已约束化）。

## 5. B 类边界与 C 类

| # | 契约点 | 类 | 说明 | 测试/登记 |
|---|---|---|---|---|
| B6（新增） | B5 派生：`pair<move_only,int>` 的 `is_trivially_copyable` 编译器分歧 | B | 因 B5 无真实 `pair(pair&&)`，本库 pair 仅有被删除的拷贝构造与 tag 移动模板；clang++ 22.1 判 `tc=1`、g++ 15.2 判 `tc=0`（std 与 GCC 6.4 参考值均 0）。C++14 无"合格特殊成员"字面与 GCC 实现口径分歧；不重开 B5，不固化本库 tc 值 | `utility_cxx14_type_attr_matrix_test.cpp:BoundaryMoveOnlyTagCarrier`；契约 §1.5、§15 |
| K1（收窄） | `is_default_constructible<pair<NoDef,int>>` | B（C++98 残留） | C++14 档已对齐 std=0；C++98 档本库=1（std=0），原因同前 | `pair_test.cpp:TraitsConstraints`（C++98=1）；矩阵测试（C++14 与 std=0 对拍）；负向 2 条（c++14/c++98） |
| K5（延伸） | `index_sequence` 聚合形态 | B（延伸记录） | `cppreference`/C++14 无 aggregate trait；探针 `__is_aggregate` 下本库 `index_sequence`=0（派生）、std alias=1；不构成标准违规 | 矩阵测试非 aggregate 属性对拍；契约 §7 K5 |
| C/D（保持） | C1、C24–C28、D1 | C/D | 1.1.9 结论不回退 | 契约 §1/§7 |

**1.1.5–1.1.9 边界不回退**：B1–B3（1.1.8：标准属性零消费、自然对齐/over-aligned 堆分配、TLS 缺口）、B4（C++98 声明面载体）、B5（`pair` tag 移动模型）均保持；`pair` 移动、C++98 声明面、`piecewise_construct` 链接等均未改动。

## 6. P1/P2 与文档交接

- **P1 = 0**：其余审计项无既有缺陷；`__is_aggregate`/`is_final`/`is_literal_type` 属 C 类或 K 类登记，不新增公开 trait（范围 §7.3 真实性红线：不伪造可选设施）。
- **P2 = 4**（已全部完成）：矩阵测试、3 条负向、单元测试 K1 断言与注释修正、契约 + 本报告；`docs/test-contract/utility.md` 更新 §0/§1 #2/§1.5/§3/§7 K1+K5/§8/§15；契约计数 A/B 39 条、B 边界 6 条、逻辑 47 行、标记 187 个/20 文件；`docs/验证/1.1.10/README.md` 索引行（utility：待处理）**未改**（属 T1/lead 索引维护范围，已在回报中提示）。
- `docs/1.1.10计划书.md`、`接口属性审查范围.md`、根文档 `docs/测试规范.md`、`docs/验证/1.1.10/README.md` 均未改。

## 7. 验证与证据

> 环境：g++ 15.2.0、clang++ 22.1.2；Ubuntu 26.04.1 LTS x86_64；Linux 7.0.0-31-generic；日期 2026-12-24。命令均真实执行，输出摘要如下。

| # | 命令/项 | 真实结果 |
|---|---|---|
| 1 | `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -isystem third_party/googletest/include -c tests/cxx14/utility/utility_cxx14_type_attr_matrix_test.cpp`（及 clang++ 同档；链接自建 `libgtest.a`/`libgtest_main.a` 运行） | 两编译器编译 0 告警；运行 **3/3 TEST PASS**（`PairDefaultCtorConstraintParity`、`TypeAttributeParityMatrix`、`BoundaryMoveOnlyTagCarrier`） |
| 2 | `g++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include tests/unit/utility/pair_test.cpp`（及 clang++ 同档） | 两编译器编译 0 告警；运行 **7/7 TEST PASS** |
| 3 | `python3 tools/run_negative_tests.py --repo . --module utility --cxx g++`；`--cxx clang++` | 各 **26 项 PASS、FAIL 0**（A 0、C 0、B 0；含新增 3 条与更新注释后的 TLS 负向） |
| 4 | `python3 tools/check_contract_refs.py --repo . --module utility` | **5 项 PASS、FAIL 0**；契约 1 个、A/B 39 条、B 边界 6 条、标记 187 个/20 文件 |
| 5 | `python3 tools/test_purity.py --repo . --module utility --gate` | **16 项 PASS、FAIL 0**；规则计数 R1–R16 全 0 |
| 6 | `python3 tools/check_test_includes.py --repo .`；`check_license_headers.py --repo .`；`platform_guard.py --repo .`；`layer_guard.py --repo .`；`install_export_guard.py --repo .` | includes PASS（1638 条 cxx14 include、21 允许头、0 detail）；license `total=1314 derived=68 self=1246 bad=0`；platform 10/0；layer PASS（162 头、违规 0、悬空 0）；install_export 41 项 0 违规 |
| 7 | 独立 Ninja 构建 `/home/wpx/桌面/tmp/cxx14-1110b4/build`（`cmake .` 重配置后 `ninja -j2` 23 个 utility 测试目标）+ `ctest -R utility --output-on-failure` | 构建 20 步 0 告警；**23/23 PASS**（unit 12 + cxx14 7 + regression 3 + integration 1；耗时 0.17s） |
| 8 | `git diff --check`；写域 diff 复核 | rc=0；`pair.hpp` +64/−6、`pair_test.cpp` +11/−1、`support_utility.hpp` +1/−1、`neg_utility_thread_local_no_default_ctor.cpp` +6/−6、`docs/test-contract/utility.md` +19/−14；新增矩阵测试 429 行、负向 3 文件、本报告；无越界 |
| 9 | 探针（`/home/wpx/桌面/tmp/cxx14-1110b4/utility/`） | `probe_pair_def.cpp`（缺陷复现）、`probe_pair_matrix.cpp`（14 型×15 trait 对拍 0 差异）、`probe_imp.cpp`（10 组隐式默认构造对拍全等）、`probe_tdc.cpp`（TDC/构造/赋值 trait 全等）、`probe_k1_98.cpp`（C++98 残留）、`probe_tc3.cpp`（B6 形状分析）均在 g++/clang++ 实际运行并记录 |

## 8. 跨模块风险交接

- **写域内**：`include/cxx14/detail/container/pair.hpp`（`pair` 语义实体归 utility）；`tests/cxx14/utility/utility_cxx14_type_attr_matrix_test.cpp`；`tests/negative/utility/` 3 新 + 1 注释；`tests/unit/utility/pair_test.cpp`、`support_utility.hpp`；`docs/test-contract/utility.md`；`docs/验证/1.1.10/utility.md`。未改共享平台头（`detail/platform/**`）、根文档、CMake、tools、version。
- **与 container**：`pair` 实体位于 `include/cxx14/detail/container/pair.hpp`；本轮仅改 C++11+ 默认构造，未触碰其它 pair 语义与 container 其它实现。1.1.10 期间其它 worker 并发改动 `atomic`/`mutex`/`functional`/`iterator`/`move`/`tuple` 等模块头（工作区未提交），本报告结果基于 2026-12-24 14:40 的最终实测。
- **与 type_traits**：复用 `is_default_constructible`/`declval`/`integral_constant`/`enable_if`/`true_type`/`false_type`；修复后 `pair()` 约束模板在 g++ 上不再触发 `construct_probe` 硬错误，与 type_traits 1.1.10 修复互不干扰（矩阵测试 `pair<...>` 全部可编译运行）。
- **与 tuple**：`utility.hpp` 聚合 `tuple` 互操作（`get`/`tuple_size`/`tuple_element`）未改动；tuple worker 并发改 `tuple.hpp`，utility 测试未受影响。
- **遗留风险**：(a) B5/B6：`pair(pair&&) = default` 未恢复（1.1.5 B-2 既定），`pair<move_only,int>` 的 `is_trivially_copyable` 随宿主编译器分歧；若未来恢复真实移动构造需同步更新 B5/B6 与矩阵测试；(b) K1 C++98 残留（`pair<NoDef,int>`/`pair<int&,int>` 本库=1）；(c) 默认构造约束化后，任何依赖"无元素默认构造也可声明 pair 默认构造"的非标准用法会转为编译失败，符合 C++14 标准；(d) `docs/验证/1.1.10/README.md` 索引行未更新（交 T1/lead）；(e) 全量构建/3 机 ctest 由 lead 统一执行，期间并发编辑可能造成瞬时波动。
- **final 收口修订（宿主 std 实现定义 oracle 去化，`cc508d85`）**：三机预验证发现矩阵测试曾将 `pair()` 的 `is_nothrow_default_constructible` 与宿主 `std::pair` 对拍；该属性在 C++11+ 是否 `noexcept` 为实现细节——GCC 6.4 `stl_pair.h:214-230` 的 `pair()` 无 `noexcept`（本库 `CXX14_DETAIL_CONSTEXPR pair()` 亦无 noexcept），libstdc++ 15 `pair()` 因 `noexcept(is_nothrow_default_constructible<_T1>::value && ...)` 而为真、libc++ 亦为真，宿主间不一致导致 AppleClang 构建失败。修订：`default_ctor_parity` 对 `is_nothrow_default_constructible` 改为固定断言 GCC 6.4 值 `false`（`pair<int,int>` 等默认构造非 noexcept），删除与该属性的 std 对拍；其余 4 项（is_default_constructible/is_constructible/is_copy_constructible/is_copy_assignable）与隐式默认构造探针等标准强制对拍保留。库头 0 改动，测试计数不变（3 TEST，431 行）；本机 g++/clang++ 严格档复验 3/3 TEST PASS；三机结果见 `docs/验证/1.1.10-three-machine.md`（final8 归档 `89f822584dd4dc1616360a40fd9de040`，源码 `cc508d85`，最终三机报告）。

## 9. 未执行声明

GCC 6.4 实机（仅 `third_party/gcc-6.4/` 源码对照）、MSVC/其它平台矩阵、本模块 `-m32` 探针、`-fsanitize=address/undefined` 矩阵、覆盖率门禁（本轮未改公开头非模板逻辑，沿用既有覆盖率口径）均**未在本机执行**；全量 3 机 ctest 与全量集成构建由 lead 统一执行并记录于 `docs/验证/1.1.10-three-machine.md`（final8 归档 `89f822584dd4dc1616360a40fd9de040`，源码 `cc508d85`，最终三机报告），本报告不重复记录三机结果；集成/发布口径由 lead 统一验证。
