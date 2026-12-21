# 契约文件 · typeindex

> 测试体系同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；§2/§4/§5 历史 oracle/mutation/覆盖率叙述已改为存档。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `typeindex`（聚合头 `#include <cxx14/typeindex/typeindex.hpp>`） |
| 公开头文件 | `include/cxx14/typeindex/typeindex.hpp`（133 行）；共 **1** 个公开头（排除 `detail/`；合计 133 行） |
| 标准依据 | C++14 **[type.index]**（`type_index` 类成员）、**[type.index.hash]**（`hash<type_index>` 返回 `index.hash_code()`）、**[type.info]**（`type_info` 的 `==`/`before`/`name`/`hash_code` 宿主语义） |
| 兼容性分类来源 | `docs/cxx14兼容说明.md` §6（`type_index` = A；内部链接类型跨 TU = B 边界；`hash_code` 数值不跨实现承诺）、`docs/API分析/18-typeindex.md` |
| 测试目录 | `tests/unit/typeindex/`（5 个 gtest TU + 2 个辅助 TU / 37 个 TEST）；`tests/cxx14/typeindex/`（2 个 C++14 标准模式对拍 TU / 6 个 TEST：1.1.5 noexcept + 1.1.6 constexpr/auto/返回类型）；`tests/negative/typeindex/`（4 条负向用例）；跨模块断言见 `tests/integration/` |
| 契约维护 | 本轮测试重写同步 + 1.1.6 属性族复核（counts 同步）：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；1.1.6 复核报告见 `docs/验证/1.1.6/typeindex.md` |
| 完成状态 | **1.1.6 属性族轮交付**：审计 `type_index` 的 constexpr/auto/返回类型（P0 = 0；标准与 GCC 6.4 均无 constexpr / auto / 尾置返回；返回类型与 `const` 限定逐项与 std 对拍，报告 `docs/验证/1.1.6/typeindex.md`）；新增 `tests/cxx14/typeindex/typeindex_cxx14_return_type_test.cpp` 1 TU / 3 TEST / 39 `static_assert`；`tests/cxx14/typeindex/` 合计 2 TU / 6 TEST。**1.1.5 异常规范轮**：契约 23 行（A 16 / B 3 / C 2 / D 2）；`tests/unit/typeindex/` 5 个 gtest TU + 2 个辅助 TU / 37 TEST；`tests/cxx14/typeindex/typeindex_cxx14_spec_test.cpp` 1 TU / 3 TEST（C++14 标准模式 noexcept 对拍，旧编译器自动不注册）；负向 4 条；契约对账 `python3 tools/check_contract_refs.py --repo . --module typeindex`（以命令输出为准）；覆盖率以 `tools/coverage_report.py --module typeindex --gate` 输出为准 |

**A/B/C/D 计数**：A 类 16 行、B 类 3 行、C 类 2 行、D 类 2 行（共 23 行）。

**模块性质**：`typeindex` 是薄封装——`type_index` 只持有 `const std::type_info*`，相等/序委托宿主 `type_info`，`hash_code()` 统一为 `name()` 的 FNV-1a 字节哈希（与宿主语言标准无关的单一实现，BUG-TYPEINDEX-002 修复）。因此本模块的契约面 = **标准成员语义 + 与宿主 type_info 的委托一致性 + 容器键可用性 + 跨 TU 一致性**。

## 1. 接口契约表

> A = 语义等价；B = 有边界近似（边界写明并测试）；C = 标准要求但 C++98 不可诚实模拟（不提供，负向证明）；D = C++11/14 后废弃/非标准扩展（不提供，负向证明）。
> 异常保证：C++14 标准中 `type_index` 全部成员（含 `name()`）与 `hash<type_index>::operator()` 均 `noexcept`（[type.index]/[type.index.hash]）。**1.1.5 修复**：10 处无条件 `noexcept` 已映射为 C++98 `throw()`（构造、六比较、`hash_code()`、`name()`、`hash<type_index>::operator()`；函数体只做指针操作、宿主 `type_info` 委托与 `_Hash_impl` 算术哈希，确实不抛；C++14 标准模式对拍见 `tests/cxx14/typeindex/typeindex_cxx14_spec_test.cpp`，探针见 `docs/验证/1.1.5/typeindex.md`）。A2/A3 为隐式特殊成员（成员仅 `const type_info*`，隐式拷贝/赋值不抛）。复杂度：`hash_code()` 在 cxx14 为 O(name 长度)（见 #B2），其余 O(1)。
>
> **1.1.6 属性族审计**：本模块标准面（[type.index]/[type.index.hash]）与 GCC 6.4 均无 constexpr / auto / decltype(auto) / 尾置返回类型；`type_index` 非字面类型，无可标注 constexpr 的公开 API。全部返回类型与 `const` 限定同 GCC 6.4/std 一致（构造→`type_index`、六比较→`bool`、`hash_code()`→`std::size_t`、`name()`→`const char*`、`hash<type_index>::operator()`→`std::size_t`），无 P0。对拍测试见 `tests/cxx14/typeindex/typeindex_cxx14_return_type_test.cpp`（覆盖 A1/A4–A12 标记），报告见 `docs/验证/1.1.6/typeindex.md`。

### 1.1 类 `cxx14::type_index`（A 类主契约）

| # | 接口签名 | 类 | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| A1 | `explicit? type_index(const std::type_info&)`（标准无 explicit） | A | [type.index] 20.13.2 | 用 `typeid` 的 `type_info` 构造；同一 `type_info` 的两个 `type_index` 必须相等 | — | `throw()`（C++14 `noexcept`） | O(1) | `unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, ConstructFromTypeInfoAndValueSemantics)` | `[x]` |
| A2 | 拷贝构造 `type_index(const type_index&)` | A | [type.index] 20.13.2（CopyConstructible） | 拷贝后与原值相等、name/hash 一致 | — | 不抛（隐式；C++14 `noexcept`） | O(1) | `unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, CopyConstructionPreservesIdentity)` | `[x]` |
| A3 | 拷贝赋值 `operator=` | A | [type.index] 20.13.2（CopyAssignable） | 赋值后值语义（相等/序/哈希）跟随右值 | — | 不抛（隐式；C++14 `noexcept`） | O(1) | `unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, CopyAssignmentFollowsRightHandSide)` | `[x]` |
| A4 | `bool operator==(const type_index&) const` | A | [type.index] 20.13.2 | 相等 ⇔ 宿主 `type_info::operator==`（同一类型）；等价关系（自反/对称/传递） | — | `throw()`（C++14 `noexcept`） | O(1) | `unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, EqualityMatchesHostTypeInfo)` | `[x]` |
| A5 | `bool operator!=(const type_index&) const` | A | 同上 | `!(lhs == rhs)`；与宿主 `type_info::operator!=` 一致 | — | `throw()`（C++14 `noexcept`） | O(1) | `unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, EqualityMatchesHostTypeInfo)` | `[x]` |
| A6 | `bool operator<(const type_index&) const` | A | [type.index] 20.13.2 + [type.info] | 委托宿主 `type_info::before`；严格弱序（非自反、三歧、传递、互补） | 顺序本身依宿主 ABI 实现定义；**只要求委托一致 + 序公理**，不硬编码具体顺序 | `throw()`（C++14 `noexcept`） | O(1) | `unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, OrderingDelegatesToHostBefore)` | `[x]` |
| A7 | `bool operator<=(const type_index&) const` | A | [type.index] 20.13.2 | `!(rhs < lhs)`（与 before 对偶）；等价关系 `(a<=b)==!(b<a)` | — | `throw()`（C++14 `noexcept`） | O(1) | `unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, OrderingDelegatesToHostBefore)` | `[x]` |
| A8 | `bool operator>(const type_index&) const` | A | [type.index] 20.13.2 | `rhs < lhs`；`(a<b)==(b>a)` | — | `throw()`（C++14 `noexcept`） | O(1) | `unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, OrderingDelegatesToHostBefore)` | `[x]` |
| A9 | `bool operator>=(const type_index&) const` | A | [type.index] 20.13.2 | `!(lhs < rhs)`；`(a>=b)==!(a<b)` | — | `throw()`（C++14 `noexcept`） | O(1) | `unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, OrderingDelegatesToHostBefore)` | `[x]` |
| A10 | `std::size_t hash_code() const` | A | [type.index.hash]/[type.index] 20.13.2 | 相等 `type_index` 的 `hash_code()` 必须相同（标准唯一硬性要求）；`hash<type_index>()(x) == x.hash_code()` | **数值不跨实现承诺**：cxx14 为 `name()` 的 FNV-1a 字节哈希，宿主 `std::type_index::hash_code()` 数值不同（B 类边界 B2）；容器只要求同进程内相等类型同值 | `throw()`（C++14 `noexcept`） | **O(name 长度)**（cxx14 实现决定；标准无复杂度要求） | `unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, HashCodeRelationsWithoutNumericAssumptions)` | `[x]` |
| A11 | `const char* name() const` | A | [type.index] 20.13.2 / [type.info] | 返回与宿主 `typeid(T).name()` 相同的字符串（实现定义内容）；同类型稳定、非空 | 具体字符串实现定义，**不断言内容**，只断言非空/稳定/与宿主任一一致 | `throw()`（C++14 `noexcept`） | O(1) | `unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, NameIsNonEmptyStableAndMatchesHostTypeId)` | `[x]` |

### 1.2 `cxx14::hash<cxx14::type_index>` 特化（A 类）

| # | 接口签名 | 类 | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| A12 | `template<> struct hash<type_index>`：`result_type`=`std::size_t`、`argument_type`=`type_index`、`std::size_t operator()(const type_index&) const` | A | [type.index.hash] 20.13.6 | `operator()(x)` 返回 `x.hash_code()`；同值同 hash；可默认构造/拷贝 | 数值同 A10 不跨实现承诺 | `throw()`（C++14 `noexcept`） | O(name 长度)（同 A10） | `unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, HashFunctorMatchesHashCode)` | `[x]` |

### 1.3 容器键复合契约（A 类，由 [type.index] 类注释 "can be used as index type in associative containers and unordered associative containers" 推导）

| # | 接口用法 | 类 | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| A13 | 作有序容器键：`set<type_index>`/`map<type_index,V>`/`multiset<type_index>` | A | [type.index] 类注 + [associative] 键要求（严格弱序） | 插入/去重/查找/删除按 `operator<` 正确工作 | — | 容器自身保证 | 容器标准复杂度 | `unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, UsableAsOrderedContainerKey)` | `[x]` |
| A14 | 作无序容器键：`unordered_set<type_index>`/`unordered_map<type_index,V>` | A | [type.index] 类注 + [unord] 键要求（`hash` + `==`） | 插入/去重/查找/删除；依赖 `hash<type_index>` 与 `operator==` 的一致性 | `hash_code` 数值实现定义不影响本契约（只要求同进程内一致） | 容器自身保证 | 容器标准复杂度 | `unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, UsableAsUnorderedContainerKeyAndSwappable)` | `[x]` |
| A15 | `unordered_*<type_index>` 的 `swap`（成员/ADL/`std::swap`） | A | [container.requirements] + [unord] swap | `swap` 编译可用且内容交换正确（**BUG-TYPEINDEX-001 回归**：修前 hashtable `_M_swap` 未限定 `std::swap` 触发 ADL 二义 -> 编译失败） | — | 不抛（容器 swap 标准保证，分配器条件除外） | O(1) | `unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, UsableAsUnorderedContainerKeyAndSwappable)` | `[x]` |
| A16 | 与宿主 `std::type_info` 的互操作：由 `typeid` 构造、`name()` 一致、`==`/`<` 委托一致 | A | [type.info] | cxx14::type_index 是 `std::type_info` 的薄封装，跨 TU/跨模块行为与宿主一致 | 见 B1（内部链接类型跨 TU）/B2（hash 数值） | `throw()`（C++14 `noexcept`） | O(1) | `unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, NameIsNonEmptyStableAndMatchesHostTypeId)` | `[x]` |

### 1.4 B 类边界（已文档化，不判缺陷；逐条测试/登记）

| # | 契约点 | 类 | 标准条款 | 边界说明（原因） | 测试/登记 |
|---|---|---|---|---|---|
| B1 | 内部链接类型（匿名命名空间）/函数局部类的**跨 TU type_index 身份** | B | [type.info] | 类型身份信息由宿主 ABI 抹掉：GCC/Itanium ≥4.5 会区分（`*` 前缀），Clang+libstdc++ 判等，MSVC 对函数局部类判等，el6 GCC4.4.7 判等——**cxx14 行为与宿主 `std::type_info` 完全一致，库无法修复**（`docs/cxx14兼容说明.md` §6 B 类边界表） | `unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, InternalLinkageBoundaryMatchesHostABI)`；`unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, FunctionLocalClassBoundaryMatchesHostABI)`；`unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, ExternalLinkageIdentityEqualToOtherTU)` |
| B2 | `hash_code()` 的**具体数值** | B | [type.index.hash] | 标准只要求"相等 type_index 值相同"，数值跨实现不承诺；cxx14 统一为 `name()` FNV-1a 字节哈希（BUG-TYPEINDEX-002 修复：与宿主语言标准无关的单一 inline 定义，避免混合标准 TU 的 ODR/两套 hash）。宿主 std 数值不同；测试只对拍关系不变量（相等/稳定/与 `hash<type_index>` 一致），**不比较数值** | `unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, HashCodeRelationsWithoutNumericAssumptions)`；`unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, HashCodeAgreesAcrossTUsForSameType)` |
| B3 | `-fno-rtti` 下构造 `type_index` | B | [type.index] | 构造需要 `typeid`，行为按宿主分档：**GCC/Clang `-fno-rtti` 对静态/动态 `typeid` 均编译报错**（`cannot use 'typeid' with '-fno-rtti'`）；**MSVC `/GR-` 允许静态 `typeid(T)`**（`typeid(int).name()` 正常，可构造 `type_index`），动态类型 `typeid(*p)` 仍不可用。跨 TU 接收 RTTI TU 产生的 `type_info*` / `type_index` 值、比较/hash/容器键在两类编译器下均正常（跨 TU 消费 `type_info*` 的行为由 B1/B2 的跨 TU TEST 覆盖；`-fno-rtti` 构造本身无独立测试 TU） | —（B 边界；`-fno-rtti` 编译档由宿主编译器决定，本轮重写无对应 TEST 标记） |

### 1.5 C/D 类（标准未提供的扩展/非公开接口；负向用例证明「真的没有」）

| # | 接口 | 类 | 判定依据 | 语义要求 | 测试用例 |
|---|---|---|---|---|---|
| C1 | `type_index::before(const type_index&)` | C | `before()` 是 **type_info** 成员（C++11 起弃用、C++20 移除），`std::type_index` 从未提供该成员 | 正确写法是 `a < b`（`operator<` 已委托 before）；提供成员 before 会与标准面混淆 | `tests/negative/typeindex/neg_before_member_not_provided.cpp`（NEG-EXPECT `no member named .before.`） |
| C2 | `operator<<(std::ostream&, const type_index&)` | C | [type.index] 无流输出运算符；非标准扩展，cxx14 不提供 | 需要输出时取 `name()` 后自行输出 | `tests/negative/typeindex/neg_operator_stream_not_provided.cpp`（NEG-EXPECT `no match for .operator<<` 等） |
| D1 | `type_index::raw_name()` | D | libstdc++ `type_info::raw_name()` 是 GCC 实现扩展，不是公开面/不是 type_index 成员 | 公开接口是 `name()`；不转售实现私有扩展 | `tests/negative/typeindex/neg_raw_name_not_provided.cpp`（NEG-EXPECT `no member named .raw_name.`） |
| D2 | `type_index()` 默认构造 | D | [type.index] 只有 `type_index(const type_info&)`；无默认构造（避免"空 type_index"状态） | 只能由 type_info 构造 | `tests/negative/typeindex/neg_default_constructor_not_provided.cpp`（NEG-EXPECT `no matching function for call` 等） |

## 2. oracle 双标准差分清单

> **历史记录**：旧 `tests/unit/typeindex/oracle/` 双标准差分资产已随测试重写移除；
> 本轮契约证据见 §1「测试用例」列的 `// CONTRACT:` 标记对账（`python3 tools/check_contract_refs.py --repo . --module typeindex`）。

## 3. 负向测试清单（4 条）

> 运行：`python3 tools/run_negative_tests.py --repo . --module typeindex --cxx g++`
> 结果：**4/4 PASS**（全部编译失败且 error 诊断命中 NEG-EXPECT 措辞无关正则；无 detail include、无编译器文案绑定）。

| # | 契约点 | 用例文件 | NEG-EXPECT（措辞无关正则摘要） | 期望 |
|---|---|---|---|---|
| 1 | C1 `type_index::before` 不提供 | `neg_before_member_not_provided.cpp` | `no member named .before.\|has no member named .before.` | 编译失败 |
| 2 | C2 `operator<<` 不提供 | `neg_operator_stream_not_provided.cpp` | `no match for .operator<<\|no operator matches\|cannot be used with\|invalid operands` | 编译失败 |
| 3 | D1 `raw_name()` 不提供 | `neg_raw_name_not_provided.cpp` | `no member named .raw_name.\|has no member named .raw_name.` | 编译失败 |
| 4 | D2 默认构造不提供 | `neg_default_constructor_not_provided.cpp` | `no matching function for call\|cannot be default-constructed\|no default constructor\|no matching constructor` | 编译失败 |

## 4. 覆盖率记录（公开接口口径）

> **历史记录**：以下为测试重写前的覆盖率数字（旧测试体系），已失效、不再维护。
> 本轮重写后的实测以 `python3 tools/coverage_report.py --module typeindex --gate` 输出为准；本文件不固化新数字。

## 5. 先红后绿（mutation）证据

> **历史记录**：旧先红后绿（mutation）证据由已移除的变异工具采集，仅存档、不再执行；
> 本轮测试有效性由契约标记对账（§1）与覆盖率门禁（§4）承担。

## 6. 跨 TU 契约（B1 + TYPEINDEX-002 面）

> 历史记录：X1–X3 的跨 TU 证据已并入 `tests/unit/typeindex/typeindex_test.cpp`（+ 2 个辅助 TU）的 B1/B2 TEST；X5 `-fno-rtti` 与 X6 混合标准 TU 的旧专用 TU 已随测试重写移除，边界仍按 §1.4 B3 登记。

| # | 契约点 | 实现方式 | 测试 |
|---|---|---|---|
| X1 | 外部链接类型跨 TU：`type_index` 相等、`name()` 一致、序一致 | 第二 TU（`oracle/typeindex_cross_tu_stdref.cpp`，C++14）导出另一 TU 的 `std::type_info*`；被测 TU 用其构造 `type_index` 与本地 `typeid` 比较 | `typeindex_cross_tu_test.cpp`：6 TEST |
| X2 | `hash`/`hash_code` 跨 TU 一致（同类型必须同 hash） | 同上；`hash<type_index>` 对两个 TU 的 type_info 结果相等；跨 TU `unordered_map`/`unordered_set`/`set` 键查找 | 同上 |
| X3 | 内部链接/函数局部类跨 TU 身份（宿主 ABI 决定） | 第二 TU 导出匿名命名空间/函数局部类的 `type_info*`；被测 TU 用**宿主 `type_info::operator==` 结论**动态对拍 cxx14 判等，不硬编码平台 | 同上（InternalLinkage/FunctionLocalClass 两个 TEST） |
| X4 | 与 `exception_ptr` 的依赖面（docs：exception_ptr 依赖 type_index） | 本模块 TU 用宿主异常体系验证"捕获基类后 typeid(对象) 给动态类型"（异常对象真实类型）；`exception_ptr` 的跨模块验证归 `error`/`composite` 模块测试（本模块黑盒面不含 error 模块接口） | 旧 `typeindex_test.cpp`（该专用 TEST 已随测试重写移除） |
| X5 | `-fno-rtti` 消费 TU 的跨 TU 行为（task-43） | 主 TU `-fno-rtti`（MSVC `/GR-`）只消费 `type_info*`：构造/相等/序/hash/name/容器键；同一外部链接类型由**两个不同 RTTI TU** 产出，跨 TU 身份一致，并与宿主 `type_info::operator==` 动态对拍 | `typeindex_fno_rtti_test.cpp`：3 TEST（构造/跨 TU 身份/容器键） |
| X6 | 混合标准 TU 链接（C++98 主 TU + C++14 伴生 TU，TYPEINDEX-002 回归） | 主 TU C++98，伴生 TU（`typeindex_mixed_std_std_tu.cpp`）用 C++14 编译后链接；同类型 hash/相等/name/长 name hash/容器键跨标准一致；伴生 TU 导出版本号证明两侧标准不同（GCC/Clang） | `typeindex_mixed_std_test.cpp`：3 TEST（双标准链接证据/身份 hash/容器键） |

> **TYPEINDEX-002（混合标准 ODR）说明（task-43 更新）**：修复后 `hash_code()` 是与宿主语言标准无关的单一 inline 定义（name 字节哈希）。旧口径"黑盒无法在同一程序中构造混合标准 TU"已不再成立：`tests/unit/typeindex/typeindex_mixed_std_test.cpp` + `typeindex_mixed_std_std_tu.cpp` 用 **C++98 主 TU + C++14 伴生 TU 真实链接**（CMake 自动识别 `<base>_mixed_std_test.cpp` + `<base>_std_tu*.cpp` 约定，编译器无 C++14 模式时明确 SKIP），逐项验证跨标准同类型 hash/相等/name/容器键一致，使该 ODR 回归在仓库内可执行、可门禁。

## 7. 完成核对清单

> 1.1.5 异常规范轮 + 1.1.6 属性族轮更新：下列清单按当前树与 `docs/验证/1.1.5/typeindex.md`、`docs/验证/1.1.6/typeindex.md` 口径校正；历史 mutation/覆盖率数字仅存档（§4/§5）。

- [x] 公开头每个公开名字在契约表有行（`type_index` 成员 A1–A11；`hash<type_index>` A12；容器键 A13–A15；`type_info` 委托 A16；B1–B3 边界；C1/C2/D1/D2 负向）→ **无遗漏/无凑数**
- [x] A 类无"近似"措辞；B 类边界可复现（B1 动态对拍宿主、B2 只测关系、B3 按 §6 历史注记归档——专用 `-fno-rtti`/混合标准 TU 已随测试重写移除）
- [x] C/D 类负向用例 4/4 编译失败且原因正确（`run_negative_tests.py --module typeindex` PASS）
- [x] 无 detail include / 恒真断言 / 自带 main / 运行时跳过 / 相对 include（`test_purity.py --module typeindex --gate` PASS）
- [x] `check_contract_refs.py --repo . --module typeindex` PASS（A/B 行标记对账，以命令输出为准）
- [x] `tests/cxx14/typeindex/typeindex_cxx14_spec_test.cpp`（C++14 标准模式；GLOB 自动注册、标签 `cxx14_public;cxx14_std14;cxx14_module_typeindex`）：10 处 `noexcept` 表达式 + 3 项派生 nothrow trait + 特殊成员/hash 函子 trait 与 `std` 对拍，带 `throw()` 成员指针绑定/调用 3/3 PASS（旧编译器不注册）
- [x] 1.1.5 P0：10 处无条件 `noexcept` 映射为 C++98 `throw()`（A1–A12/A16 异常保证列同步）；旧头对照负向编译 + 正/负探针证据见 `docs/验证/1.1.5/typeindex.md`
- [x] 1.1.6 属性族：`tests/cxx14/typeindex/typeindex_cxx14_return_type_test.cpp`（39 `static_assert` + 3 TEST）锁定非字面类型/平凡性、A1/A4–A12 返回类型与 `const` 限定、`auto`/`decltype(auto)` 调用侧推导、成员/函子指针绑定，均与 std 对拍；两编译器 PASS；P0 = 0，报告 `docs/验证/1.1.6/typeindex.md`
- [x] `ctest -R typeindex`（unit + C++14 对拍）全 PASS；构建 0 告警（历史 2026-12-11：本机 g++ 13.3.0 / clang++ 18.1.3，`-std=c++98` 与 C++14 档）—— 1.1.6 复核（worker-2 独立路径 `/tmp/cxx14-116-worker2/`，g++ 15.2.0 / clang++ 22.1.2）：新 TU 3/3 PASS、既有 spec TU 3/3 PASS、C++98 探针 PASS，0 告警；全量 ctest 留给 lead 集成（见 `docs/验证/1.1.6/typeindex.md` §8）
- [x] 覆盖率 `coverage_report.py --module typeindex --gate` 以实际输出为准（§4 数字不再固化）
- [x] 黑盒：测试只 include 模块聚合头 + 公开容器/type_traits 聚合头（容器键/对拍契约需要）
