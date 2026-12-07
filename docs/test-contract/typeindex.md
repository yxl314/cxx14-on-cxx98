# 契约文件 · typeindex（测试重写 task-61）

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `typeindex`（聚合头 `#include <cxx14/typeindex/typeindex.hpp>`） |
| 公开头文件 | `include/cxx14/typeindex/typeindex.hpp`（1 个，119 行；无 `detail/` 子目录；不计伞头） |
| 标准依据 | C++14 **[type.index]**（`type_index` 类成员）、**[type.index.hash]**（`hash<type_index>` 返回 `index.hash_code()`）、**[type.info]**（`type_info` 的 `==`/`before`/`name`/`hash_code` 宿主语义） |
| 兼容性分类来源 | `docs/cxx14兼容说明.md` §6（`type_index` = A；内部链接类型跨 TU = B 边界；`hash_code` 数值不跨实现承诺）、`docs/cxx14差分-02-STL.md` |
| 测试目录 | `tests/unit/typeindex/`（5 个 gtest TU：原 3 个 + task-43 新增 `typeindex_fno_rtti_test` / `typeindex_mixed_std_test` 两个跨 TU 回归；`oracle/` 双标准/跨 TU 资产：28 项 oracle 用例、2 个参考侧 TU）、`tests/negative/typeindex/`（4 条负向用例） |
| 负责任务 | task-61 / 分支 `feat/test-typeindex`（worktree `wt-test-typeindex`，基线 `feat/test-rewrite`） |
| 完成状态 | **已完成**（2026-12-03，task-43 补充）：契约 23 行（A 16 / B 3 / C 2 / D 2）；gtest **31 TEST / 140 断言**；oracle **28 用例等值**；跨 TU **6 TEST**；**task-43 新增**：`TypeIndexNoRtti`（真实 `-fno-rtti` 跨 TU 行为）**3 TEST**、`TypeIndexMixedStandard`（C++98+C++14 混合标准链接回归，TYPEINDEX-002）**3 TEST**；负向 **4/4 PASS**；覆盖率 **line 24/24 = 100%，branch 2/2 = 100%**（v1.3 arm 并集，0 例外）；mutation **KILLED ×3**；门禁 `test_purity` / `test_scope_matrix`（结构）PASS |

**模块性质**：`typeindex` 是薄封装——`type_index` 只持有 `const std::type_info*`，相等/序委托宿主 `type_info`，`hash_code()` 统一为 `name()` 的 FNV-1a 字节哈希（与 `__cplusplus` 无关的单一实现，BUG-TYPEINDEX-002 修复）。因此本模块的契约面 = **标准成员语义 + 与宿主 type_info 的委托一致性 + 容器键可用性 + 跨 TU 一致性**。

## 1. 接口契约表

> A = 语义等价；B = 有边界近似（边界写明并测试）；C = 标准要求但 C++98 不可诚实模拟（不提供，负向证明）；D = C++11/14 后废弃/非标准扩展（不提供，负向证明）。
> 异常保证：C++14 标准中 `type_index` 成员除 `name()` 外均 `noexcept`；C++98 无 `noexcept` 语法，本库不声明异常规范（**不抛异常的行为等价**，见 #A1–A5 备注）。复杂度：`hash_code()` 在 cxx14 为 O(name 长度)（见 #B2），其余 O(1)。

### 1.1 类 `cxx14::type_index`（A 类主契约）

| # | 接口签名 | 类 | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| A1 | `explicit? type_index(const std::type_info&)`（标准无 explicit） | A | [type.index] 20.13.2 | 用 `typeid` 的 `type_info` 构造；同一 `type_info` 的两个 `type_index` 必须相等 | — | 不抛 | O(1) | `typeindex_test.cpp:TEST(TypeIndex, ConstructFromTypeInfoAndValueSemantics)`；oracle `ti_eq_self_alpha` | `[x]` |
| A2 | 拷贝构造 `type_index(const type_index&)` | A | [type.index] 20.13.2（CopyConstructible） | 拷贝后与原值相等、name/hash 一致 | — | 不抛 | O(1) | 同上 TEST + oracle `ti_eq_self_alpha`/`ti_hash_same_type_same_value` | `[x]` |
| A3 | 拷贝赋值 `operator=` | A | [type.index] 20.13.2（CopyAssignable） | 赋值后值语义（相等/序/哈希）跟随右值 | — | 不抛 | O(1) | 同上 TEST | `[x]` |
| A4 | `bool operator==(const type_index&) const` | A | [type.index] 20.13.2 | 相等 ⇔ 宿主 `type_info::operator==`（同一类型）；等价关系（自反/对称/传递） | — | 不抛 | O(1) | `typeindex_test.cpp:TEST(TypeIndex, EqualityMatchesHostTypeInfo)`（8×8 矩阵）；oracle `ti_eq_*`/`ti_eq_matches_host_typeinfo`；跨 TU `ExternalLinkageIdentityEqualToOtherTU` | `[x]` |
| A5 | `bool operator!=(const type_index&) const` | A | 同上 | `!(lhs == rhs)`；与宿主 `type_info::operator!=` 一致 | — | 不抛 | O(1) | 同 A4（矩阵测试逐项对照 `!=`） | `[x]` |
| A6 | `bool operator<(const type_index&) const` | A | [type.index] 20.13.2 + [type.info] | 委托宿主 `type_info::before`；严格弱序（非自反、三歧、传递、互补） | 顺序本身依宿主 ABI 实现定义；**只要求委托一致 + 序公理**，不硬编码具体顺序 | 不抛 | O(1) | `typeindex_test.cpp:TEST(TypeIndex, StrictWeakOrderingAxioms)` + `TEST(TypeIndex, OrderingDelegatesToHostBefore)`；oracle `ti_lt_*`/`ti_lt_matches_host_before`；跨 TU `OrderingAcrossTUs`（含在 `ExternalLinkageIdentityEqualToOtherTU`/`HashConsistentAcrossTUs`） | `[x]` |
| A7 | `bool operator<=(const type_index&) const` | A | [type.index] 20.13.2 | `!(rhs < lhs)`（与 before 对偶）；等价关系 `(a<=b)==!(b<a)` | — | 不抛 | O(1) | 同上 `StrictWeakOrderingAxioms`；oracle `ti_le_*`/`ti_le_matches_host_before` | `[x]` |
| A8 | `bool operator>(const type_index&) const` | A | [type.index] 20.13.2 | `rhs < lhs`；`(a<b)==(b>a)` | — | 不抛 | O(1) | 同上；oracle `ti_gt_is_reversed_lt` | `[x]` |
| A9 | `bool operator>=(const type_index&) const` | A | [type.index] 20.13.2 | `!(lhs < rhs)`；`(a>=b)==!(a<b)` | — | 不抛 | O(1) | 同上；oracle `ti_ge_is_not_lt` | `[x]` |
| A10 | `std::size_t hash_code() const` | A | [type.index.hash]/[type.index] 20.13.2 | 相等 `type_index` 的 `hash_code()` 必须相同（标准唯一硬性要求）；`hash<type_index>()(x) == x.hash_code()` | **数值不跨实现承诺**：cxx14 为 `name()` 的 FNV-1a 字节哈希，宿主 `std::type_index::hash_code()` 数值不同（B 类边界 B2）；容器只要求同进程内相等类型同值 | 不抛 | **O(name 长度)**（cxx14 实现决定；标准无复杂度要求） | `typeindex_test.cpp:TEST(TypeIndex, HashCodeStableForSameType)` + `HashFunctorReturnsHashCode`；oracle `ti_hash_code_same_type_same_value`/`ti_eq_implies_same_hash`；跨 TU `HashConsistentAcrossTUs` | `[x]` |
| A11 | `const char* name() const` | A | [type.index] 20.13.2 / [type.info] | 返回与宿主 `typeid(T).name()` 相同的字符串（实现定义内容）；同类型稳定、非空 | 具体字符串实现定义，**不断言内容**，只断言非空/稳定/与宿主任一一致 | 不抛 | O(1) | `typeindex_test.cpp:TEST(TypeIndex, NameIsNonEmptyStableAndMatchesHostTypeId)` + `WrapsHostTypeInfoFaithfully`；oracle `ti_name_*`；跨 TU `ExternalLinkageIdentityEqualToOtherTU`（跨 TU name 一致） | `[x]` |

### 1.2 `cxx14::hash<cxx14::type_index>` 特化（A 类）

| # | 接口签名 | 类 | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| A12 | `template<> struct hash<type_index>`：`result_type`=`std::size_t`、`argument_type`=`type_index`、`std::size_t operator()(const type_index&) const` | A | [type.index.hash] 20.13.6 | `operator()(x)` 返回 `x.hash_code()`；同值同 hash；可默认构造/拷贝 | 数值同 A10 不跨实现承诺 | 不抛 | O(name 长度)（同 A10） | `typeindex_test.cpp:TEST(TypeIndex, HashFunctorReturnsHashCode)` + `HashFunctorCopyAndResultTypes` + `HashDistributesForDistinctTypes`；oracle `ti_hash_eq_hash_code`/`ti_hash_same_type_same_value`/`ti_hash_eq_implies_same_hash` | `[x]` |

### 1.3 容器键复合契约（A 类，由 [type.index] 类注释 "can be used as index type in associative containers and unordered associative containers" 推导）

| # | 接口用法 | 类 | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| A13 | 作有序容器键：`set<type_index>`/`map<type_index,V>`/`multiset<type_index>` | A | [type.index] 类注 + [associative] 键要求（严格弱序） | 插入/去重/查找/删除按 `operator<` 正确工作 | — | 容器自身保证 | 容器标准复杂度 | `typeindex_test.cpp:TEST(TypeIndex, UsableAsOrderedContainerKey)`；跨 TU `UnorderedContainerKeySpansTUs`（有序部分） | `[x]` |
| A14 | 作无序容器键：`unordered_set<type_index>`/`unordered_map<type_index,V>` | A | [type.index] 类注 + [unord] 键要求（`hash` + `==`） | 插入/去重/查找/删除；依赖 `hash<type_index>` 与 `operator==` 的一致性 | `hash_code` 数值实现定义不影响本契约（只要求同进程内一致） | 容器自身保证 | 容器标准复杂度 | `typeindex_test.cpp:TEST(TypeIndex, UsableAsUnorderedContainerKey)`；跨 TU `UnorderedContainerKeySpansTUs` | `[x]` |
| A15 | `unordered_*<type_index>` 的 `swap`（成员/ADL/`std::swap`） | A | [container.requirements] + [unord] swap | `swap` 编译可用且内容交换正确（**BUG-TYPEINDEX-001 回归**：修前 hashtable `_M_swap` 未限定 `std::swap` 触发 ADL 二义 -> 编译失败） | — | 不抛（容器 swap 标准保证，分配器条件除外） | O(1) | `typeindex_test.cpp:TEST(TypeIndex, UnorderedContainerSwapWithTypeIndexKeys)` | `[x]` |
| A16 | 与宿主 `std::type_info` 的互操作：由 `typeid` 构造、`name()` 一致、`==`/`<` 委托一致 | A | [type.info] | cxx14::type_index 是 `std::type_info` 的薄封装，跨 TU/跨模块行为与宿主一致 | 见 B1（内部链接类型跨 TU）/B2（hash 数值） | 不抛 | O(1) | 全模块矩阵测试 + oracle `ti_eq_matches_host_typeinfo`/`ti_lt_matches_host_before`/`ti_le_matches_host_before`；跨 TU 6 TEST | `[x]` |

### 1.4 B 类边界（已文档化，不判缺陷；逐条测试/登记）

| # | 契约点 | 类 | 标准条款 | 边界说明（原因） | 测试/登记 |
|---|---|---|---|---|---|
| B1 | 内部链接类型（匿名命名空间）/函数局部类的**跨 TU type_index 身份** | B | [type.info] | 类型身份信息由宿主 ABI 抹掉：GCC/Itanium ≥4.5 会区分（`*` 前缀），Clang+libstdc++ 判等，MSVC 对函数局部类判等，el6 GCC4.4.7 判等——**cxx14 行为与宿主 `std::type_info` 完全一致，库无法修复**（`docs/cxx14兼容说明.md` §6 B 类边界表） | `typeindex_cross_tu_test.cpp:TEST(TypeIndexCrossTU, InternalLinkageBoundaryMatchesHostABI)` + `FunctionLocalClassBoundaryMatchesHostABI`：**动态对拍**宿主 `type_info::operator==` 结果，不硬编码平台期望；单 TU 内可用性另测 |
| B2 | `hash_code()` 的**具体数值** | B | [type.index.hash] | 标准只要求"相等 type_index 值相同"，数值跨实现不承诺；cxx14 统一为 `name()` FNV-1a 字节哈希（BUG-TYPEINDEX-002 修复：与 `__cplusplus` 无关的单一 inline 定义，避免混合标准 TU 的 ODR/两套 hash）。宿主 std 数值不同；测试只对拍关系不变量（相等/稳定/与 `hash<type_index>` 一致），**不比较数值** | oracle 用例表只含关系用例；契约 §2 明确口径；`typeindex_test.cpp:TEST(TypeIndex, HashCodeStableForSameType)` 只断关系 |
| B3 | `-fno-rtti` 下构造 `type_index` | B | [type.index] | 构造需要 `typeid`，行为按宿主分档：**GCC/Clang `-fno-rtti` 对静态/动态 `typeid` 均编译报错**（`cannot use 'typeid' with '-fno-rtti'`）；**MSVC `/GR-` 允许静态 `typeid(T)`**（`typeid(int).name()` 正常，可构造 `type_index`），动态类型 `typeid(*p)` 仍不可用。跨 TU 接收 RTTI TU 产生的 `type_info*` / `type_index` 值、比较/hash/容器键在两类编译器下均正常（`typeindex_fno_rtti_test.cpp` 已固化为真实回归，不再只是登记） | 主 TU 以 `-fno-rtti`（MSVC `/GR-`）编译，RTTI 伴生 TU（`typeindex_fno_rtti_rtti_tu{,2}.cpp`）默认 RTTI 编译后链接；源码内 `#error` 二次固化编译档；`std_deps_guard` S9 仅作头包含 syntax-only 补充，不再作为该边界的主证据 |

### 1.5 C/D 类（标准未提供的扩展/非公开接口；负向用例证明「真的没有」）

| # | 接口 | 类 | 判定依据 | 语义要求 | 测试用例 |
|---|---|---|---|---|---|
| C1 | `type_index::before(const type_index&)` | C | `before()` 是 **type_info** 成员（C++11 起弃用、C++20 移除），`std::type_index` 从未提供该成员 | 正确写法是 `a < b`（`operator<` 已委托 before）；提供成员 before 会与标准面混淆 | `tests/negative/typeindex/neg_before_member_not_provided.cpp`（NEG-EXPECT `no member named .before.`） |
| C2 | `operator<<(std::ostream&, const type_index&)` | C | [type.index] 无流输出运算符；非标准扩展，cxx14 不提供 | 需要输出时取 `name()` 后自行输出 | `tests/negative/typeindex/neg_operator_stream_not_provided.cpp`（NEG-EXPECT `no match for .operator<<` 等） |
| D1 | `type_index::raw_name()` | D | libstdc++ `type_info::raw_name()` 是 GCC 实现扩展，不是公开面/不是 type_index 成员 | 公开接口是 `name()`；不转售实现私有扩展 | `tests/negative/typeindex/neg_raw_name_not_provided.cpp`（NEG-EXPECT `no member named .raw_name.`） |
| D2 | `type_index()` 默认构造 | D | [type.index] 只有 `type_index(const type_info&)`；无默认构造（避免"空 type_index"状态） | 只能由 type_info 构造 | `tests/negative/typeindex/neg_default_constructor_not_provided.cpp`（NEG-EXPECT `no matching function for call` 等） |

## 2. oracle 双标准差分清单

| 组 | 被测契约 | 用例表 | 参考侧（`-std=c++14`） | 被测侧 TU（`-std=c++98`） | 已知差异清单 |
|---|---|---|---|---|---|
| 1 | A4–A12 的相等/序/hash/name 关系不变量 | `oracle/typeindex_oracle_cases.hpp`（`TI_ORACLE_EQUAL_CASES`，**28 项**） | `oracle/typeindex_oracle_stdref.cpp`（只 include `<typeindex>/<typeinfo>/<cstring>` + oracle 资产） | `typeindex_oracle_test.cpp`（include `<cxx14/typeindex/typeindex.hpp>` + 用例表） | **无数值差异对拍项**：按契约只比较关系/稳定性；`hash_code` 数值不同（B2）**不进入**等值表，口径见本节说明 |
| 2 | B1/B3：跨 TU 类型身份（外部链接相等、内部链接由宿主 ABI 决定） | 无共享用例表（动态对拍宿主，见 §1.4） | `oracle/typeindex_cross_tu_stdref.cpp`（第二 TU，导出 `std::type_info*` 与 std 不变量） | `typeindex_cross_tu_test.cpp` | 无（动态对拍，不硬编码平台期望） |

**口径说明（为什么没有 known-diff 表）**：本模块唯一的标准差异是 `hash_code()` **数值**（宿主 vs cxx14 name-hash），标准本就未规定数值，且测试口径明确"不比较数值"，故等值表只包含两侧必然一致的关系不变量（28/28 一致）；`name()` 字符串两侧同为宿主任一实现（`strcmp` 相同）。若将来加入数值对比，必须按 test-spec §3 双向登记。

## 3. 负向测试清单（4 条）

> 运行：`python3 tools/run_negative_tests.py --repo . --module typeindex --cxx g++`
> 结果：**4/4 PASS**（全部编译失败且 error 诊断命中 NEG-EXPECT 措辞无关正则；无 detail include、无编译器文案绑定）。

| # | 契约点 | 用例文件 | NEG-EXPECT（措辞无关正则摘要） | 期望 |
|---|---|---|---|---|
| 1 | C1 `type_index::before` 不提供 | `neg_before_member_not_provided.cpp` | `no member named .before.|has no member named .before.` | 编译失败 |
| 2 | C2 `operator<<` 不提供 | `neg_operator_stream_not_provided.cpp` | `no match for .operator<<|no operator matches|cannot be used with|invalid operands` | 编译失败 |
| 3 | D1 `raw_name()` 不提供 | `neg_raw_name_not_provided.cpp` | `no member named .raw_name.|has no member named .raw_name.` | 编译失败 |
| 4 | D2 默认构造不提供 | `neg_default_constructor_not_provided.cpp` | `no matching function for call|cannot be default-constructed|no default constructor|no matching constructor` | 编译失败 |

## 4. 覆盖率记录（公开接口口径）

| 头文件 | line 覆盖 | branch 覆盖（v1.3 arm 并集，gate） | 原始臂数（未归并） | 例外登记 |
|---|---|---|---|---|
| `cxx14/typeindex/typeindex.hpp` | **24/24 = 100%** | **2/2 = 100%** | `raw_branch_covered/total = 2/2`（本模块非模板头，无实例化重复臂） | **0 条**（无需 `.coverage-exceptions`） |

命令与结果（实际输出摘要；backend=lcov 2.0-1，`~/.local/lcov` 本地解包）：

```bash
cmake -S . -B build-cov -DCXX14_ENABLE_COVERAGE=ON -DCXX14_ENABLE_INFRA_TESTS=OFF
cmake --build build-cov -j2 --target cxx14_test_unit_typeindex_typeindex_test \
  cxx14_test_unit_typeindex_typeindex_oracle_test \
  cxx14_test_unit_typeindex_typeindex_cross_tu_test
ctest --test-dir build-cov -R "typeindex"        # 3/3 PASS
python3 tools/coverage_report.py --repo . --build-dir build-cov --module typeindex --gate
# 结果：
# typeindex      100.0%      24/24     100.0%        2/2
# 覆盖率门禁 PASS：1 个模块 line/branch 均 100%
# JSON：excepted_lines=0, excepted_branches=0, raw_branch_covered=2, raw_branch_total=2
```

- 覆盖率构建强制 `-O0 -g --coverage`（`CMakeLists.txt` 的 `CXX14_ENABLE_COVERAGE=ON`）；**v1.3 模板臂并集口径**对本模块无影响（无模板实例化分支）。
- 分支 2 条来自 `hash_code()` 的 `while (__n[__len] != '\0')` 循环条件（进入/退出两方向，由非空 `name()` 的字节哈希覆盖）。
- 三个 TU 全部参与 .gcda：主 TU（17 TEST）+ oracle 被测 TU（2 TEST）+ 跨 TU（6 TEST）。

## 5. 先红后绿（mutation）证据

> 机制：`tools/test_mutation_smoke.py`（自动备份/还原；基线必须全绿；`MUTATION KILLED` = 测试断言失败）。
> 构建目录：`build-mut`（Debug，`-Wall -Wextra -pedantic`）。**3 条全部为断言级 KILLED**（非 build-fail）。

| # | 契约簇 | 注入位置 | 注入内容 | 结果 | 被哪些测试杀死 |
|---|---|---|---|---|---|
| 1 | A4/A5 相等性 | `include/cxx14/typeindex/typeindex.hpp:48` | `replace: == *__rhs._M_target → != *__rhs._M_target`（operator== 变不等式） | **MUTATION KILLED**（10 个测试 FAIL） | EqualityMatchesHostTypeInfo / StrictWeakOrderingAxioms / 容器键 / 跨 TU 等 |
| 2 | A6–A9 序 | 同文件 `:56` | `replace: return _M_target->before(*__rhs._M_target); → return false;` | **MUTATION KILLED**（4 个测试 FAIL） | StrictWeakOrderingAxioms / OrderingDelegatesToHostBefore / UsableAsOrderedContainerKey / swap 回归 |
| 3 | A10/A12 hash | 同文件 `:92` | `replace: return ::cxx14::container::_Hash_impl::hash(__n, __len); → return ::std::size_t(0);` | **MUTATION KILLED**（跨 TU + 主 TU FAIL） | HashDistributesForDistinctTypes / HashConsistentAcrossTUs |

命令模板（实际执行）：

```bash
python3 tools/test_mutation_smoke.py --repo . --build-dir build-mut --module typeindex \
  --file include/cxx14/typeindex/typeindex.hpp --line 48 --kind replace \
  --old "== *__rhs._M_target" --new "!= *__rhs._M_target"
# baseline: PASS（3 个测试全绿）→ MUTATION KILLED → restore: OK
```

> 备注：另尝试过变异 `hash<type_index>::operator()`（:114 返回 0），因 C++98 digraph `<:`（`static_cast<::std::size_t>` 中的 `<:` 被当作 `[`）导致编译失败（KILLED-BY-BUILD，不计入断言级证据）；上述 3 条均为断言级 KILLED。

## 6. 跨 TU 契约（B1 + TYPEINDEX-002 面）

| # | 契约点 | 实现方式 | 测试 |
|---|---|---|---|
| X1 | 外部链接类型跨 TU：`type_index` 相等、`name()` 一致、序一致 | 第二 TU（`oracle/typeindex_cross_tu_stdref.cpp`，C++14）导出另一 TU 的 `std::type_info*`；被测 TU 用其构造 `type_index` 与本地 `typeid` 比较 | `typeindex_cross_tu_test.cpp`：6 TEST |
| X2 | `hash`/`hash_code` 跨 TU 一致（同类型必须同 hash） | 同上；`hash<type_index>` 对两个 TU 的 type_info 结果相等；跨 TU `unordered_map`/`unordered_set`/`set` 键查找 | 同上 |
| X3 | 内部链接/函数局部类跨 TU 身份（宿主 ABI 决定） | 第二 TU 导出匿名命名空间/函数局部类的 `type_info*`；被测 TU 用**宿主 `type_info::operator==` 结论**动态对拍 cxx14 判等，不硬编码平台 | 同上（InternalLinkage/FunctionLocalClass 两个 TEST） |
| X4 | 与 `exception_ptr` 的依赖面（docs：exception_ptr 依赖 type_index） | 本模块 TU 用宿主异常体系验证"捕获基类后 typeid(对象) 给动态类型"（异常对象真实类型）；`exception_ptr` 的跨模块验证归 `error`/`composite` 模块测试（本模块黑盒面不含 error 模块接口） | `typeindex_test.cpp:TEST(TypeIndex, ExceptionDynamicTypeMatching)` |
| X5 | `-fno-rtti` 消费 TU 的跨 TU 行为（task-43） | 主 TU `-fno-rtti`（MSVC `/GR-`）只消费 `type_info*`：构造/相等/序/hash/name/容器键；同一外部链接类型由**两个不同 RTTI TU** 产出，跨 TU 身份一致，并与宿主 `type_info::operator==` 动态对拍 | `typeindex_fno_rtti_test.cpp`：3 TEST（构造/跨 TU 身份/容器键） |
| X6 | 混合标准 TU 链接（C++98 主 TU + C++14 伴生 TU，TYPEINDEX-002 回归） | 主 TU C++98，伴生 TU（`typeindex_mixed_std_std_tu.cpp`）用 C++14 编译后链接；同类型 hash/相等/name/长 name hash/容器键跨标准一致；伴生 TU 导出版本号证明两侧标准不同（GCC/Clang） | `typeindex_mixed_std_test.cpp`：3 TEST（双标准链接证据/身份 hash/容器键） |

> **TYPEINDEX-002（混合标准 ODR）说明（task-43 更新）**：修复后 `hash_code()` 是与 `__cplusplus` 无关的单一 inline 定义（name 字节哈希）。旧口径"黑盒无法在同一程序中构造混合标准 TU"已不再成立：`tests/unit/typeindex/typeindex_mixed_std_test.cpp` + `typeindex_mixed_std_std_tu.cpp` 用 **C++98 主 TU + C++14 伴生 TU 真实链接**（CMake 自动识别 `<base>_mixed_std_test.cpp` + `<base>_std_tu*.cpp` 约定，编译器无 C++14 模式时明确 SKIP），逐项验证跨标准同类型 hash/相等/name/容器键一致，使该 ODR 回归在仓库内可执行、可门禁。

## 7. 完成核对清单

- [x] 公开头每个公开名字在契约表有行（`type_index` 成员 A1–A11；`hash<type_index>` A12；容器键 A13–A15；`type_info` 委托 A16；B1–B3 边界；C1/C2/D1/D2 负向）→ **无遗漏/无凑数**
- [x] A 类无"近似"措辞；B 类边界可复现（B1 动态对拍宿主、B2 只测关系、B3 真实 `-fno-rtti` 跨 TU 回归）
- [x] C/D 类负向用例 4/4 编译失败且原因正确（`run_negative_tests.py` PASS）
- [x] 所有契约簇有 mutation KILLED 证据（相等性/序/hash 各 1，共 3 条断言级 KILLED）
- [x] 无 detail include / 恒真断言 / 自带 main / 运行时跳过 / 相对 include（`test_purity.py --module typeindex --gate` PASS）
- [x] `coverage_report.py --module typeindex --gate` **PASS**（line 24/24 = 100%，branch 2/2 = 100%，0 例外）
- [x] `ctest -L cxx14_module_typeindex` 5/5 PASS（无 SKIP/DISABLED；task-43 新增 -fno-rtti/混合标准两个跨 TU 回归）
- [x] oracle 双标准差分 28/28 用例两侧一致；跨 TU 6/6 TEST PASS；task-43：`TypeIndexNoRtti` 3/3 + `TypeIndexMixedStandard` 3/3 PASS
- [x] 构建 0 告警（g++ 15.2，`-std=c++98 -Wall -Wextra -pedantic`）
- [x] 黑盒：测试只 include 模块聚合头 + 公开容器聚合头（容器键契约需要）+ oracle/ 本地资产
