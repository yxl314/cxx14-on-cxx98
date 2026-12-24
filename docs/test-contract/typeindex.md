# 契约文件 · typeindex

> 测试体系同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；§2/§4/§5 历史 oracle/mutation/覆盖率叙述已改为存档。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `typeindex`（聚合头 `#include <cxx14/typeindex/typeindex.hpp>`） |
| 公开头文件 | `include/cxx14/typeindex/typeindex.hpp`（133 行）；共 **1** 个公开头（排除 `detail/`；合计 133 行） |
| 标准依据 | C++14 **[type.index]**（`type_index` 类成员）、**[type.index.hash]**（`hash<type_index>` 返回 `index.hash_code()`）、**[type.info]**（`type_info` 的 `==`/`before`/`name`/`hash_code` 宿主语义） |
| 兼容性分类来源 | `docs/cxx14兼容说明.md` §6（`type_index` = A；内部链接类型跨 TU = B 边界；`hash_code` 数值不跨实现承诺）、`docs/API分析/18-typeindex.md` |
| 测试目录 | `tests/unit/typeindex/`（6 个 gtest TU + 3 个辅助 TU / 41 个 TEST：1.1.9 新增 2-TU ODR 1 TU / 4 TEST）；`tests/cxx14/typeindex/`（5 个 C++14 标准模式对拍 TU / 20 个 TEST：1.1.5 noexcept + 1.1.6 constexpr/auto/返回类型 + 1.1.7 virtual/override/final 无多态类证据 + 1.1.8 标准属性/对齐/TLS 证据 + 1.1.10 类型/成员/模板属性矩阵与 SFINAE 边界 1 TU / 5 TEST）；`tests/negative/typeindex/`（10 条负向用例：4 条 C++98 既有 + 6 条 C++14 = 1 条 1.1.7 非多态 + 1 条 1.1.8 TLS + 4 条 1.1.10 构造/模板/cv 边界；1.1.11 N3 删除 private 访问/over-aligned 2 条形状锁）；跨模块断言见 `tests/integration/` |
| 契约维护 | 本轮测试重写同步 + 1.1.6 属性族复核（counts 同步）+ 1.1.7 virtual/override/final 复核（task-179）+ 1.1.8 标准属性/对齐/TLS 复核（task-202）+ 1.1.10 类型/成员/模板属性复核（task-253）：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；1.1.6 复核报告见 `docs/验证/1.1.6/typeindex.md`；1.1.7 复核见本文件 §8 与 `docs/验证/1.1.7/typeindex.md`；1.1.8 复核见本文件 §9 与 `docs/验证/1.1.8/typeindex.md`；1.1.10 复核见本文件 §11 与 `docs/验证/1.1.10/typeindex.md` |
| 完成状态 | **1.1.11 负向修订轮交付（§12）**：按 N1/N2/N3 规则复核 12 条，保留 10 条 N1（`before`/`operator<<`/`raw_name`/默认构造/非多态/线程局部无默认构造/花括号指针/两参构造/`hash<const>` 主模板/volatile 成员），删除 2 条 N3 形状锁（private 成员访问、非 over-aligned），负向 10/10 两编译器 PASS；库/正测/CMake 0 改动。**1.1.10 类型/成员/模板属性轮交付（§11）**：审计 `type_index` / `hash<type_index>` 的 C++14 类型属性、成员/访问/布局、模板/SFINAE/ODR 与 cv 边界；P0 = 0、P1 = 0、P2 = 2（新增 1 TU / 5 TEST + 4 条 C++14 负向；B 边界由 7 项扩为 8 项，新增 B8 `hash` 主模板/cv 限定边界）；契约 30 行（A 18 / B 8 / C 2 / D 2）；报告 `docs/验证/1.1.10/typeindex.md`。**1.1.9 声明与链接轮交付（§10）**：审计 typeindex 的 static/inline/friend/using/默认实参、extern "C"/extern template/匿名命名空间、ODR 与静态成员定义、友元/重载；P0 = 0、P1 = 0、P2 = 1（新增 2-TU ODR 证据）；新增 `tests/unit/typeindex/typeindex_odr_link_shared.hpp` + `typeindex_odr_link_test.cpp` + `_tu2.cpp`（1 TU / 4 TEST / 8 `CONTRACT:` 标记 A4/A10/A12/A16/A17/A18/B7）；严格档 g++/clang++ C++98 4/4 PASS；契约 29 行（A 18 / B 7 / C 2 / D 2）；报告 `docs/验证/1.1.9/typeindex.md`。**1.1.8 标准属性/对齐/TLS 轮交付（§9）**：审计 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 公开消费点、`alignas`/`alignof`/`aligned_storage`/`max_align_t`/over-aligned/`operator new` 对齐、`thread_local` 公开 API 缺口与内部 TLS 载体（P0 = 0；三项在本模块公开面均无适用/消费点，不伪造可选设施；报告 `docs/验证/1.1.8/typeindex.md`）；新增 `tests/cxx14/typeindex/typeindex_cxx14_attr_align_tls_test.cpp` 1 TU / 5 TEST / 3 `CONTRACT:` 标记（B4/B5/B6）与 `tests/negative/typeindex/` 2 条 C++14 负向；`tests/cxx14/typeindex/` 合计 4 TU / 15 TEST；负向 8 条；契约 26 行（A 16 / B 6 / C 2 / D 2）。**1.1.7 virtual/override/final 轮交付（§8）**：审计 `type_index` / `hash<type_index>` 类层次、虚析构、覆盖、异常规范、访问控制与 RTTI 差异（P0 = 0；无公开多态类/无 override/final 站点/无内部类 final 候选）；新增 `typeindex_cxx14_virtual_final_test.cpp` 1 TU / 4 TEST / 12 `CONTRACT:` 标记与 2 条 C++14 负向。**1.1.6 属性族轮**：审计 constexpr/auto/返回类型（P0 = 0），新增 `typeindex_cxx14_return_type_test.cpp` 1 TU / 3 TEST / 39 `static_assert`。**1.1.5 异常规范轮**：契约 23 行（A 16 / B 3 / C 2 / D 2）；`typeindex_cxx14_spec_test.cpp` 1 TU / 3 TEST；契约对账 `python3 tools/check_contract_refs.py --repo . --module typeindex`（以命令输出为准）；覆盖率以 `tools/coverage_report.py --module typeindex --gate` 输出为准 |

**A/B/C/D 计数**：A 类 18 行、B 类 8 行、C 类 2 行、D 类 2 行（共 30 行）。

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
| A16 | 与宿主 `std::type_info` 的互操作：由 `typeid` 构造、`name()` 一致、`==`/`<` 委托一致 | A | [type.info] | cxx14::type_index 是 `std::type_info` 的薄封装，跨 TU/跨模块行为与宿主一致 | 见 B1（内部链接类型跨 TU）/B2（hash 数值） | `throw()`（C++14 `noexcept`） | O(1) | `unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, NameIsNonEmptyStableAndMatchesHostTypeId)`；`unit/typeindex/typeindex_odr_link_test.cpp:TEST(TypeIndexOdrLink, ValuesAndHashesAreInterchangeableAcrossTUs)` | `[x]` |
| A17 | 成员函数地址跨 TU 唯一：`&type_index::hash_code`、`&type_index::name`、`&type_index::operator==` | A | [type.index] + [basic.def.odr] | 2-TU 链接后同一成员函数指针相等（类内隐式 inline 成员唯一实体） | — | 不抛 | O(1) | `unit/typeindex/typeindex_odr_link_test.cpp:TEST(TypeIndexOdrLink, MemberFunctionAddressesHaveSingleEntityAcrossTUs)` | `[x]` |
| A18 | `hash<type_index>::operator()` 成员函数地址跨 TU 唯一 | A | [type.index.hash] + [basic.def.odr] | 2-TU 链接后 `&hash<type_index>::operator()` 相等，且与 `hash_code()` 结果一致 | — | 不抛 | O(name 长度) | `unit/typeindex/typeindex_odr_link_test.cpp:TEST(TypeIndexOdrLink, HashFunctorMemberHasSingleEntityAcrossTUs)` | `[x]` |

### 1.4 B 类边界（已文档化，不判缺陷；逐条测试/登记）

| # | 契约点 | 类 | 标准条款 | 边界说明（原因） | 测试/登记 |
|---|---|---|---|---|---|
| B1 | 内部链接类型（匿名命名空间）/函数局部类的**跨 TU type_index 身份** | B | [type.info] | 类型身份信息由宿主 ABI 抹掉：GCC/Itanium ≥4.5 会区分（`*` 前缀），Clang+libstdc++ 判等，MSVC 对函数局部类判等，el6 GCC4.4.7 判等——**cxx14 行为与宿主 `std::type_info` 完全一致，库无法修复**（`docs/cxx14兼容说明.md` §6 B 类边界表） | `unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, InternalLinkageBoundaryMatchesHostABI)`；`unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, FunctionLocalClassBoundaryMatchesHostABI)`；`unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, ExternalLinkageIdentityEqualToOtherTU)` |
| B2 | `hash_code()` 的**具体数值** | B | [type.index.hash] | 标准只要求"相等 type_index 值相同"，数值跨实现不承诺；cxx14 统一为 `name()` FNV-1a 字节哈希（BUG-TYPEINDEX-002 修复：与宿主语言标准无关的单一 inline 定义，避免混合标准 TU 的 ODR/两套 hash）。宿主 std 数值不同；测试只对拍关系不变量（相等/稳定/与 `hash<type_index>` 一致），**不比较数值** | `unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, HashCodeRelationsWithoutNumericAssumptions)`；`unit/typeindex/typeindex_test.cpp:TEST(TypeIndex, HashCodeAgreesAcrossTUsForSameType)` |
| B3 | `-fno-rtti` 下构造 `type_index` | B | [type.index] | 构造需要 `typeid`，行为按宿主分档：**GCC/Clang `-fno-rtti` 对静态/动态 `typeid` 均编译报错**（`cannot use 'typeid' with '-fno-rtti'`）；**MSVC `/GR-` 允许静态 `typeid(T)`**（`typeid(int).name()` 正常，可构造 `type_index`），动态类型 `typeid(*p)` 仍不可用。跨 TU 接收 RTTI TU 产生的 `type_info*` / `type_index` 值、比较/hash/容器键在两类编译器下均正常（跨 TU 消费 `type_info*` 的行为由 B1/B2 的跨 TU TEST 覆盖；`-fno-rtti` 构造本身无独立测试 TU） | —（B 边界；`-fno-rtti` 编译档由宿主编译器决定，本轮重写无对应 TEST 标记；1.1.7 复核探针 g++/clang++ × c++98/c++14 见 `docs/验证/1.1.7/typeindex.md` §5：不写 `typeid` 的消费 TU 4/4 编译通过，使用 `typeid` 4/4 报错） |
| B4 | `thread_local` TLS 载体 | B | [type.index] + `[basic.stc.thread]`/`[dcl.stc]` | `type_index` 无 TLS 成员、模块无内部 TLS 载体（无静态缓存/无 thread_local 计数器），**不提供 TLS 公开 API**（无缺口，标准 [type.index] 无 TLS 接口）。**用户侧**：C++11+ 可用 `thread_local cxx14::type_index value(typeid(T))` 自建每线程实例（每线程独立、地址不同、值/name 与线程内 `typeid` 一致；本机 g++/clang++ C++14 `-pthread` 探针与新增 TU 均通过）；因无默认构造（D2），`thread_local cxx14::type_index value;` 不带初始化器不可编译（负向 #7）；**C++98 无 `thread_local`**（`__thread` 不能承载动态初始化的 `type_index`：g++ `needs dynamic initialization`、clang++ `must be a constant expression`，报告 §3 探针） | `tests/cxx14/typeindex/typeindex_cxx14_attr_align_tls_test.cpp:TEST(TypeIndexCxx14AttrAlignTls, ThreadLocalStorageCarriesIndependentTypeIndexPerThread)`；`tests/negative/typeindex/neg_typeindex_thread_local_no_default_ctor.cpp`（§3 #7）；报告 `docs/验证/1.1.8/typeindex.md` §3 |
| B5 | 标准属性 `[[noreturn]]` / `[[deprecated]]` / `[[carries_dependency]]` 的消费点 | B | [type.index] / [dcl.attr.noreturn] / [dcl.attr.deprecated] / [dcl.attr.depend] | 模块公开头与实现均 **0 消费点**：`type_index` 不抛成员（`CXX14_DETAIL_NOEXCEPT` 10 处，C++14 `noexcept` / C++98 `throw()`）不是 noreturn 声明点（不抛 ≠ 不返回，无 `[[noreturn]]`/`CXX14_NORETURN`）；[type.index] 无 deprecated 成员、无废弃接口；`hash<type_index>` 无 order-dependency/`[[carries_dependency]]` 消费点；**不伪造可选设施**。T0 `CXX14_NORETURN`/`CXX14_ALIGNAS`/`CXX14_ALIGNOF` 在 C++14 映射标准拼写（由平台层与其它模块消费，typeindex 不引用内部宏）。编译期哨兵：-Werror 下完整调用公开面，未来若加 `[[deprecated]]`（默认 deprecated 告警）或误加 `[[noreturn]]`（noreturn 诊断）将编译失败 | `tests/cxx14/typeindex/typeindex_cxx14_attr_align_tls_test.cpp:TEST(TypeIndexCxx14AttrAlignTls, PublicSurfaceIsUsableWithoutStandardAttributeConsumption)`；grep 证据与 `[[noreturn]]` 诊断探针见报告 `docs/验证/1.1.8/typeindex.md` §1 |
| B7 | 外部链接类型的 `type_info*` / `type_index` 身份跨 TU | B | [type.info] + [basic.def.odr] | 外部链接类型（ODR 唯一定义）的 `typeid(T)` 地址跨 TU 唯一、`type_index` 值/`name()`/`hash_code()` 一致；库只做宿主 `type_info` 委托，不改变 ABI 身份语义 | `unit/typeindex/typeindex_odr_link_test.cpp:TEST(TypeIndexOdrLink, ExternalLinkageTypeInfoIsUniqueAcrossTUs)`；`unit/typeindex/typeindex_odr_link_test.cpp:TEST(TypeIndexOdrLink, ValuesAndHashesAreInterchangeableAcrossTUs)` |
| B6 | 对齐与 over-aligned（`alignas`/`alignof`/`aligned_storage`/`max_align_t`/`operator new`） | B | [type.index] / [basic.align] / [expr.new] | `type_index` = 单指针 `const std::type_info*` 薄封装（`typeindex.hpp:114`），自然对齐 == 指针对齐 == 宿主 `std::type_index` 对齐（本机 8）== `alignment_of`、cv 不改变、`sizeof` == 指针大小（8）、`<= alignof(std::max_align_t)`（本机 16）→ **非 over-aligned**；`alignas(type_index)` 缓冲、`std::aligned_storage<sizeof, alignof>`、普通 `operator new` 均满足对齐；`alignas(32/64)` 容器栈/静态存储对齐由编译器保证；`hash<type_index>` 空类对齐 1 == 宿主 `std::hash` 对齐。**边界**：C++14 无 aligned-new（C++17 才有），over-aligned 堆 `new` 走非对齐 `operator new`（g++ 告警 `-Waligned-new`；本次指针恰好对齐取决于分配器、非库保证），库**不提供/不承诺** over-aligned 堆分配，不做该断言 | `tests/cxx14/typeindex/typeindex_cxx14_attr_align_tls_test.cpp` 前 3 个 TEST（`NaturalAlignmentMatchesPointerHostAndIsNotOveraligned`、`AlignedStorageAlignasAndOperatorNewRespectAlignment`、`OverAlignedContainerPreservesAlignmentOnStackAndStaticStorage`）；`tests/negative/typeindex/neg_typeindex_not_overaligned.cpp`（§3 #8）；报告 `docs/验证/1.1.8/typeindex.md` §2 |
| B8 | `hash` 主模板与 cv 限定实参（`hash<const type_index>` 等） | B | [type.index.hash] / [unord.hash] | [type.index.hash] 只规定 `hash<type_index>` 特化（cv 非限定）；cv 限定实参落 `hash` 主模板。**GCC 6.4**：`<typeindex>:98` 对主模板仅前置声明（`bits/functional_hash.h:57-58` 同）；只 include 模块头时 `hash<const type_index>` 为不完整类型（`aggregate ... has incomplete type`）；同时 include `<functional>` 后主模板 `functional_hash.h:84-86`（`hash<T> : __hash_enum<T>`，非枚举基类私有 move ctor + 私有 dtor）亦不可默认构造/无 `operator()`。**我方**：`typeindex.hpp:50` 经公开 `container.hpp` 已含 `functional_hash.hpp` 主模板定义（`hash<T> : detail::container::__hash_primary<T>`，镜像 GCC 6.4 `__hash_enum` 的私有 move ctor/私有 dtor；`functional_hash.hpp:186-224`），故只 include 模块头时 `hash<const type_index>` 即可命名但默认构造被删除/无可行 `operator()`（g++ `use of deleted function`、clang++ `implicitly-deleted default constructor`）；两实现均编译失败、可用性一致，差别仅在**诊断形态与主模板可见性**（宿主 15 仅含 `<typeindex>` 时同为不完整、加 `<functional>` 后同为 deleted）。不提供 cv 偏特化（标准不要求；GCC 6.4/宿主 15 亦不提供），不承诺 `hash<const T>` 可用、不新增特化 | `tests/negative/typeindex/neg_typeindex_hash_const_not_default_constructible.cpp`（§3 #11）；报告 `docs/验证/1.1.10/typeindex.md` §4 |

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

## 3. 负向测试清单（10 条）

> 运行：`python3 tools/run_negative_tests.py --repo . --module typeindex --cxx g++`（clang++ 同）
> 结果：**10/10 PASS**（两编译器；全部编译失败且 error 诊断命中 NEG-EXPECT 措辞无关正则；无 detail include、无编译器文案绑定；1.1.11 按 N1/N2/N3 删除 private 访问、非 over-aligned 2 条 N3 形状锁；余下均为 N1 标准/实现面契约）。

| # | 契约点 | 用例文件 | NEG-EXPECT（措辞无关正则摘要） | 期望 |
|---|---|---|---|---|
| 1 | C1 `type_index::before` 不提供 | `neg_before_member_not_provided.cpp` | `no member named .before.\|has no member named .before.` | 编译失败 |
| 2 | C2 `operator<<` 不提供 | `neg_operator_stream_not_provided.cpp` | `no match for .operator<<\|no operator matches\|cannot be used with\|invalid operands` | 编译失败 |
| 3 | D1 `raw_name()` 不提供 | `neg_raw_name_not_provided.cpp` | `no member named .raw_name.\|has no member named .raw_name.` | 编译失败 |
| 4 | D2 默认构造不提供 | `neg_default_constructor_not_provided.cpp` | `no matching function for call\|cannot be default-constructed\|no default constructor\|no matching constructor` | 编译失败 |
| 5 | 1.1.7 非多态类契约（`type_index` 无虚函数、无虚析构；不可 `dynamic_cast<void*>`） | `neg_typeindex_not_polymorphic.cpp` | `not polymorphic`（`NEG-STD: c++14`） | 编译失败 |
| 6 | 1.1.8 TLS 不豁免「无默认构造」契约（D2/B4）：`thread_local cxx14::type_index value;` 不带初始化器仍不可编译 | `neg_typeindex_thread_local_no_default_ctor.cpp` | `no matching function for call\|no matching constructor\|cannot be default-constructed\|no default constructor`（`NEG-STD: c++14`） | 编译失败 |
| 7 | 1.1.10 A1/A12/A16 构造面：`type_index` 非聚合、无指针构造，`{ &typeid(int) }` 花括号列表不能把 `const type_info*` 折成 `const type_info&` | `neg_typeindex_brace_init_from_pointer.cpp` | `could not convert\|cannot convert\|no matching constructor\|no matching function`（`NEG-STD: c++14`） | 编译失败 |
| 8 | 1.1.10 A1/A12/A16 模板/SFINAE：`type_index` 无两参/转接构造（非聚合、无可变参构造模板） | `neg_typeindex_two_arg_constructor.cpp` | `no matching function\|no matching constructor`（`NEG-STD: c++14`） | 编译失败 |
| 9 | 1.1.10 B8 `hash` 主模板/cv 边界：`hash<const type_index>` 落主模板不可默认构造（默认构造删除/无 `operator()`） | `neg_typeindex_hash_const_not_default_constructible.cpp` | `deleted function\|implicitly-deleted\|use of deleted`（`NEG-STD: c++14`） | 编译失败 |
| 10 | 1.1.10 A10/A11 成员 cv 限定：`name()` 为 const 非 volatile 成员，volatile 对象调用应编译失败 | `neg_typeindex_volatile_member_not_callable.cpp` | `discards qualifiers\|not marked volatile`（`NEG-STD: c++14`） | 编译失败 |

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

- [x] 公开头每个公开名字在契约表有行（`type_index` 成员 A1–A11；`hash<type_index>` A12；容器键 A13–A15；`type_info` 委托 A16；B1–B8 边界（B4 TLS / B5 标准属性零消费点 / B6 对齐与 over-aligned / B7 外部链接身份跨 TU / B8 `hash` 主模板与 cv 限定）；C1/C2/D1/D2 负向）→ **无遗漏/无凑数**
- [x] A 类无"近似"措辞；B 类边界可复现（B1 动态对拍宿主、B2 只测关系、B3 按 §6 历史注记归档——专用 `-fno-rtti`/混合标准 TU 已随测试重写移除、B8 主模板/`cv` 限定按 GCC 6.4/宿主探针对拍登记）
- [x] 负向用例 10/10 编译失败且原因正确（`run_negative_tests.py --module typeindex` PASS；4 条 C++98 既有 + 1 条 1.1.7 C++14 非多态 + 1 条 1.1.8 C++14 TLS 无默认构造 + 4 条 1.1.10 C++14 花括号指针/两参构造/`hash<const>` 主模板/volatile 成员；1.1.11 N3 删除私有访问/非 over-aligned 2 条形状锁）
- [x] 无 detail include / 恒真断言 / 自带 main / 运行时跳过 / 相对 include（`test_purity.py --module typeindex --gate` PASS）
- [x] `check_contract_refs.py --repo . --module typeindex` PASS（A/B 行标记对账，以命令输出为准）
- [x] `tests/cxx14/typeindex/typeindex_cxx14_spec_test.cpp`（C++14 标准模式；GLOB 自动注册、标签 `cxx14_public;cxx14_std14;cxx14_module_typeindex`）：10 处 `noexcept` 表达式 + 3 项派生 nothrow trait + 特殊成员/hash 函子 trait 与 `std` 对拍，带 `throw()` 成员指针绑定/调用 3/3 PASS（旧编译器不注册）
- [x] 1.1.5 P0：10 处无条件 `noexcept` 映射为 C++98 `throw()`（A1–A12/A16 异常保证列同步）；旧头对照负向编译 + 正/负探针证据见 `docs/验证/1.1.5/typeindex.md`
- [x] 1.1.6 属性族：`tests/cxx14/typeindex/typeindex_cxx14_return_type_test.cpp`（39 `static_assert` + 3 TEST）锁定非字面类型/平凡性、A1/A4–A12 返回类型与 `const` 限定、`auto`/`decltype(auto)` 调用侧推导、成员/函子指针绑定，均与 std 对拍；两编译器 PASS；P0 = 0，报告 `docs/验证/1.1.6/typeindex.md`
- [x] 1.1.7 virtual/override/final：审计 `type_index`/`hash<type_index>` 无基类、无虚函数、无虚析构、无 override/final 站点与内部类 final 候选（P0 = 0）；新增 `tests/cxx14/typeindex/typeindex_cxx14_virtual_final_test.cpp`（4 TEST / 12 `CONTRACT:` 标记：非多态/非 final/无虚析构/标准布局/无 vptr、用户 final 与多态类 RTTI、排序/名称/哈希宿主对拍、派生类与访问控制）+ 2 条 C++14 负向；两编译器严格档 PASS；报告 `docs/验证/1.1.7/typeindex.md`
- [x] 1.1.8 标准属性/对齐/TLS：审计 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 公开消费点（typeindex 均 0，不伪造；T0 在 C++14 映射标准拼写，typeindex 不引用内部宏）、对齐（自然对齐=指针=宿主=8、`<= max_align_t`=16、非 over-aligned；`alignas`/`aligned_storage`/`operator new` 对齐；over-aligned 容器栈/静态对齐；C++14 无 aligned new，over-aligned 堆分配不由库保证）、TLS（无公开 API/内部载体；C++11+ 用户可自建 `thread_local` 每线程实例；C++98 无 TLS 载体；`thread_local` 不豁免无默认构造）→ P0 = 0；新增 `tests/cxx14/typeindex/typeindex_cxx14_attr_align_tls_test.cpp`（5 TEST / 3 `CONTRACT:` 标记 B4/B5/B6）+ 2 条 C++14 负向；两编译器严格档 PASS；B4–B6 登记见 §1.4，报告 `docs/验证/1.1.8/typeindex.md`，章节见 §9
- [x] 1.1.10 类型/成员/模板属性：审计 `type_index`/`hash<type_index>` 的类型属性矩阵（非平凡/非聚合/非字面/standard-layout/平凡拷贝移动赋值析构/非空/非 final/非多态等，与宿主 `std::type_index`/`std::hash` 逐项对拍）、成员/访问/布局（唯一 private 指针成员、成员指针类型与 cv 绑定、`sizeof`/`alignof`、非 over-aligned）、模板/SFINAE/ODR（非聚合无两参构造、隐式转换参与比较/赋值/hash、`hash<const type_index>` 主模板 B8、显式实例化/`extern template` 探针）→ P0 = 0、P1 = 0；新增 `tests/cxx14/typeindex/typeindex_cxx14_type_member_template_test.cpp`（1 TU / 5 TEST / 15 `CONTRACT:` 标记 A1–A12/A16/B6/B8）+ 4 条 C++14 负向（§3 #9–#12）；B8 登记见 §1.4；两编译器严格档 PASS；报告 `docs/验证/1.1.10/typeindex.md`，章节见 §11
- [x] `ctest -R typeindex`（unit + C++14 对拍）全 PASS；构建 0 告警（历史 2026-12-11：本机 g++ 13.3.0 / clang++ 18.1.3，`-std=c++98` 与 C++14 档）—— 1.1.6 复核（worker-2 独立路径 `/tmp/cxx14-116-worker2/`，g++ 15.2.0 / clang++ 22.1.2）：新 TU 3/3 PASS、既有 spec TU 3/3 PASS、C++98 探针 PASS，0 告警；1.1.7 复核（worker-8 独立路径 `/tmp/cxx14-117-worker8/typeindex/`，g++ 15.2.0 / clang++ 22.1.2，`-Wsuggest-override` 严格档）：cxx14 3 目标（10 TEST）+ unit 5 目标（37 TEST）两编译器 8/8 PASS、0 告警，负向 6/6 PASS；1.1.8 复核（worker-8b 独立路径 `/tmp/cxx14-118b-worker8/`，g++ 15.2.0 / clang++ 22.1.2，严格档）：cxx14 4 目标（15 TEST）+ unit 5 目标（37 TEST）两编译器 18/18 PASS（合计 52 TEST/编译器）、0 告警，负向 8/8 PASS；独立 Ninja 构建相关 `ctest -R typeindex` 9/9 PASS、0 告警；全量 ctest 留给 lead 集成（见 `docs/验证/1.1.6/typeindex.md` §8、`docs/验证/1.1.7/typeindex.md` §7、`docs/验证/1.1.8/typeindex.md` §7）；1.1.10 复核（worker w118b-3 独立路径 `/home/wpx/桌面/tmp/cxx14-1110-w118b-3/`，g++ 15.2.0 / clang++ 22.1.2 严格档）：cxx14 5 TU/20 TEST + unit 6 TU/41 TEST 两编译器 PASS、0 告警，负向 12/12 PASS，独立 Ninja 构建 `ctest -R typeindex` 11/11 PASS（0.08s）
- [x] 覆盖率 `coverage_report.py --module typeindex --gate` 以实际输出为准（§4 数字不再固化）
- [x] 黑盒：测试只 include 模块聚合头 + 公开容器/type_traits 聚合头（容器键/对拍契约需要）

## 8. 1.1.7 virtual/override/final 审查章节（task-179）

### 8.1 口径与结论

- **范围**：`接口属性审查范围.md` §4.2 typeindex 项；`docs/1.1.7计划书.md`（typeindex 任务：虚拟/覆盖/final 审计）；基线 `ver117/integration` @ `e282d19b` + T0/T1（`override_spec.hpp` / `NEG-STD: c++14`）。
- **结论**：**P0 = 0；P1 = 0；P2 = 2**（P2-1 新增 C++14 正/负向属性证据测试；P2-2 同步契约计数、B3 证据与 §8）；**B 类边界沿用 3 项**（B1/B2/B3；1.1.7 复核 B3 `-fno-rtti` 探针并登记，不新增 B 行）；**C/D 类不变**（C1 `before()`、C2 `operator<<`、D1 `raw_name()`、D2 默认构造；`is_final` 维持 C 类不提供，归属 type_traits，见 `cxx14.md` #21）。
- **类层次/覆盖审计**：`cxx14::type_index` 无基类、无虚函数、无虚析构、无纯虚函数、无用户声明的析构/拷贝/赋值/移动、非 final；`cxx14::hash<type_index>` 为空类仿函数，无基类/无虚函数/非 final。模块内**无虚函数/override/final 站点、无内部类 final 候选**；`virtual`/`override`/`final`/`throw` 在公开头均 0 命中（关键词出现仅注释里的 `noexcept` 2 处）。
- **RTTI 差异**：模块不实现 `type_info`，仅持有宿主 `const std::type_info*`；A16 互操作行为与宿主一致；用户 final 类型与多态类的 `typeid`/动态类型由宿主 RTTI 决定（新 TU 锁定）；`-fno-rtti` 消费/构造边界见 B3 复核。
- **访问控制**：唯一数据成员 `_M_target` private；公开成员函数均 public、无 friend、无 protected 成员、无 private 虚函数（无虚函数）；新增 C++14 负向锁定私有访问与“非多态类”契约。

### 8.2 审计方法与原始证据

1. **模块头关键词 grep**（`include/cxx14/typeindex/typeindex.hpp`，133 行）：`virtual`=0、`override`=0、`final`=0、`class`=1（注释）、`struct`=4（注释 1 + 声明 3）、`template`=2、`operator`=8、`explicit`=0、`private`=1、`protected`=0、`public`=0、`friend`=0、`constexpr`=0、`auto`=0、`decltype`=0、`throw`=0（`noexcept` 仅在注释 2 处）；`CXX14_DETAIL_(OVERRIDE|FINAL|IS_FINAL)`、`__is_final`、`override_spec` 在模块头与 typeindex 测试目录 0 引用。
2. **`-Wsuggest-override` 探针**：`/tmp/cxx14-117-worker8/typeindex/probe_ti.cpp`（只 include 模块头 + 使用 `type_index`/`typeid`），g++ 15.2.0 / clang++ 22.1.2 × `-std=c++98`/`-std=c++14` + 严格档 + `-Wsuggest-override` → **4/4 rc=0、0 告警**；新 TU 严格档 + `-Wsuggest-override` 两编译器 0 告警。
3. **类型特征对拍**（C++14 标准模式，`std::` 为 oracle，新 TU `static_assert`）：`!is_polymorphic`、`!has_virtual_destructor`、`!is_abstract`、`!is_final`、`is_standard_layout`、`is_trivially_copyable`、`is_trivially_destructible`、`!is_default_constructible`、copyable/nothrow 拷贝/赋值/析构、`sizeof(type_index) == sizeof(const std::type_info*)` 且与 `std::type_index` 同宽；`hash<type_index>` 空类/非多态/非 final/可默认构造/可平凡拷贝。GCC 6.4 `third_party/gcc-6.4/include/c++/6/typeindex:52-105` 对照同形。
4. **RTTI 探针**：`-fno-rtti` 消费 TU（不写 `typeid`，仅用 `type_index` 引用 + `name()`）两编译器 × c++98/c++14 4/4 rc=0；使用 `typeid(int)` 的 TU 在 `-fno-rtti` 下 g++ 报 `cannot use 'typeid' with '-fno-rtti'`、clang++ 报 `use of typeid requires -frtti`（4/4 失败）→ 确认 B3 边界；新 TU 用用户 final 多态类（`poly_leaf final : poly_base`）+ `typeid(*base_ref)` 验证动态类型/相等/名称与 `std::type_index` 一致。
5. **C++14 负向（新增 2 条）**：`neg_typeindex_not_polymorphic.cpp`（`(void)dynamic_cast<void *>(&value)`；`NEG-EXPECT: not polymorphic`）与 `neg_typeindex_private_member_not_accessible.cpp`（读取 `value._M_target`；`NEG-EXPECT: is private|private within this context|private member`），均带 `NEG-STD: c++14`、`NEG-LINE` 行内诊断，两编译器 PASS。
6. **回归**：库头 0 改动；既有 `tests/cxx14/typeindex/` 2 TU（spec 3 TEST + return_type 3 TEST）与 `tests/unit/typeindex/` 5 目标/37 TEST 全 PASS（g++/clang++，严格档）。

### 8.3 正向/负向证据与验证

- **正向**：新增 `tests/cxx14/typeindex/typeindex_cxx14_virtual_final_test.cpp`（4 TEST / 12 `CONTRACT:` 标记 A1/A2/A4–A12/A16；`TypeIndexCxx14VirtualFinal.*`）：公开类非多态/非 final/无虚析构/标准布局/单指针无 vptr；final 用户类型与多态类 RTTI；六比较/名称/哈希与宿主对拍；派生类/切片/派生 hash 可用；严格档两编译器 4/4 PASS。
- **负向**：新增 2 条（§3 #5/#6），`run_negative_tests.py --module typeindex` g++/clang++ 均 **6/6 PASS**。
- **测试数量（同步 §0）**：`tests/cxx14/typeindex/` 3 TU / 10 TEST；`tests/negative/typeindex/` 6 条；`tests/unit/typeindex/` 5 个 gtest TU + 2 个辅助 TU / 37 TEST 不变。
- **验证命令与结果**（独立路径 `/tmp/cxx14-117-worker8/typeindex/`；g++ 15.2.0 / clang++ 22.1.2；gtest 库 `/tmp/cxx14-117-worker6/gtest/libgtest.a`、`libgtest_main.a`）：
  - 新 TU 严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override -Iinclude -isystem third_party/googletest/include`：两编译器 0 告警，链接运行 **4/4 PASS**；
  - 全套脚本 `/tmp/cxx14-117-worker8/run_typeindex.sh <cxx> <tag>`（cxx14 3 TU 严格档 + unit 5 目标 C++98 严格档）：g++、clang++ 各 **8/8 目标 PASS**（cxx14 10 TEST + unit 37 TEST）；`-Wsuggest-override` 全 0 告警；
  - `python3 tools/run_negative_tests.py --repo . --module typeindex --cxx g++ --gate`：**6/6 PASS**（clang++ 同）；
  - `python3 tools/check_contract_refs.py --repo . --module typeindex`：A/B 标记对账 PASS（91 个标记/7 文件，以命令输出为准）；`python3 tools/test_purity.py --repo . --module typeindex --gate`：16/16 PASS（0 FAIL）；
  - 库文件 0 改动（`git diff --stat -- include/cxx14/typeindex` 为空；报告 `docs/验证/1.1.7/typeindex.md`）。

## 9. 1.1.8 标准属性 / 对齐 / TLS 审查章节（task-202）

### 9.1 口径与结论

- **范围**：`接口属性审查范围.md` §5（1.1.8 专章：标准属性/对齐/TLS）；`docs/1.1.8计划书.md`；`docs/铁面测试规范.md`；基线 `ver118/integration`（自 `main` `069fe61a`）+ T0（`detail/platform/compiler/attributes.hpp` 在 C++14 将 `CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_ALIGNOF_DIRECT`/`CXX14_NORETURN` 映射为标准 `alignas`/`alignof`/`[[noreturn]]`，C++98/C++11 保留扩展）+ T1（`// NEG-STD: c++14`）。
- **结论**：**P0 = 0；P1 = 0；P2 = 2**（P2-1 新增 C++14 正向证据 TU；P2-2 新增 2 条 C++14 负向（TLS/对齐）+ 同步契约计数、B4–B6 登记与 §9）；**B 类边界由 3 项扩为 6 项**（B1/B2/B3 沿用；新增 B4 TLS 载体、B5 标准属性零消费点、B6 对齐与 over-aligned 边界）；**C/D 类不变**（C1 `before()`、C2 `operator<<`、D1 `raw_name()`、D2 默认构造）。库实现 0 改动（标准属性/对齐/TLS 三族在 `typeindex` 公开面均无适用/消费点，不伪造可选设施）。
- **标准属性（B5）**：`include/cxx14/typeindex/typeindex.hpp`（133 行）对 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`/`CXX14_NORETURN`/`CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_ALIGNOF_DIRECT` 均 **0 命中**；`type_index` 全部成员为不抛的普通成员（`CXX14_DETAIL_NOEXCEPT` 10 处代码：C++14 展开 `noexcept`、C++98 展开 `throw()`），不是 noreturn 声明点（不抛 ≠ 不返回，调用方仍可正常返回并继续）；C++14 [type.index] 无 deprecated 成员，`hash<type_index>` 无 `[[carries_dependency]]`/order-dependency 消费点；故 B5 = 登记边界 + 编译期哨兵（-Werror 下完整调用公开面；未来若给公开 API 加 `[[deprecated]]` 触发默认 deprecated 告警、误加 `[[noreturn]]` 触发 noreturn 诊断即编译失败），不新增公开 API。T0 的 C++14 标准拼写映射由平台层与其它模块消费，typeindex 不引用内部宏（测试纯度 R14=0）。
- **对齐（B6）**：`type_index` = `const std::type_info* _M_target` 单指针薄封装（`typeindex.hpp:114`），无 vptr/额外成员/对齐指示符；`alignof(cxx14::type_index)` == `alignof(const std::type_info*)` == `alignof(std::type_index)` == `alignment_of`（本机均 8），cv 不改变；`sizeof` == 指针大小（8）；`<= alignof(std::max_align_t)`（本机 16）→ **非 over-aligned**；`alignas(type_index)` 缓冲、`std::aligned_storage<sizeof, alignof>`、普通 `operator new` 均满足对齐（探针实测 8/8 对齐）；`alignas(32)`/`alignas(64)` 容器栈/静态存储对齐由编译器保证；`hash<type_index>` 空类对齐 1（== `std::hash<std::type_index>` 对齐）。**边界**：C++14 无 aligned-new（C++17 才引入），over-aligned 堆 `new` 走非对齐 `operator new`（g++ 告警 `-Waligned-new` + 提示 `-faligned-new`；本次指针恰好对齐取决于分配器、非库保证），库不提供/不承诺 over-aligned 堆分配（B6 登记，报告 §2 探针）。
- **TLS（B4）**：公开头 `thread_local`/`__thread` 0 命中；模块内无函数局部/静态/类静态 TLS 载体（`hash_code()` 走 `_Hash_impl::hash` 无状态；无静态缓存、无 thread_local 计数器）；无缺公开 TLS API 需伪造。**用户侧**：C++11+ 允许 `thread_local cxx14::type_index value(typeid(T))`（g++/clang++ C++14 `-pthread` 探针 2/2 通过：每线程独立实例、地址不同、值与 `name()` 正确、计数器互不串扰；新 TU 锁定）；因 `type_index` 无默认构造（D2），`thread_local cxx14::type_index value;` 不带初始化器不可编译（负向 #7，`NEG-STD: c++14`）；C++98 无 `thread_local`（`__thread` 不能承载动态初始化的 `type_index`：g++ `needs dynamic initialization`、clang++ `must be a constant expression`，报告 §3 探针）。
- **废弃/依赖属性**：`[[deprecated]]`/`[[carries_dependency]]` 在 `include/cxx14/**` 公开头（平台层映射注释除外）0 实际消费点；`include/cxx14` 全仓搜索 `[[deprecated`、`[[carries_dependency`、`[[nodiscard`、`[[maybe_unused` 均 0 命中；typeindex 公开面无废弃成员、无依赖顺序声明，不伪造。

### 9.2 审计方法与原始证据

1. **模块头关键词 grep**（`include/cxx14/typeindex/typeindex.hpp`，133 行）：`[[noreturn]]`=0、`[[deprecated`=0、`[[carries_dependency`=0、`CXX14_NORETURN`=0、`CXX14_ALIGNAS`=0、`CXX14_ALIGNOF`=0、`alignas`=0、`alignof`=0、`thread_local`=0、`__thread`=0；`CXX14_DETAIL_NOEXCEPT` 12 行（注释 2 行 `:37/:40` + 代码 10 处：构造 `:65`、六比较 `:69/:73/:77/:81/:85/:89`、`hash_code` `:93`、`name` `:110`、`hash<type_index>::operator()` `:127`）；`noexcept` 仅 `:31`（include 路径）与 `:37/:40`（注释）3 行。
2. **测试目录 grep**（旧 `tests/unit/typeindex/`、`tests/negative/typeindex/` 用例）：标准属性/`alignas`/`alignof`/`thread_local` 均 0 命中；新 TU 仅含对齐/TLS 正向用例（见 §9.3）；`CXX14_DETAIL_*` 在测试中仅出现在“不引用”注释，无实际宏引用（purity R14=0）。
3. **T0 宏展开探针**（`/tmp/cxx14-118b-worker8/typeindex/`，g++ 15.2.0 / clang++ 22.1.2 严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude`）：`-E -dM` dump：C++14 `CXX14_ALIGNAS(n)`→`alignas(n)`、`CXX14_ALIGNOF(T)`/`CXX14_ALIGNOF_DIRECT(T)`→`alignof(T)`、`CXX14_NORETURN`→`[[noreturn]]`；C++98 →`__attribute__((aligned(n)))`/`__alignof__(T)`/`__attribute__((noreturn))`；`probe_t0_14.cpp`/`probe_t0_98.cpp` 4/4 rc=0；`-E` 确认 C++14 `struct alignas(32) aligned_probe { int value; };`、`[[noreturn]] void t0_die() noexcept;`，C++98 `struct __attribute__((aligned(32)))`、`__attribute__((noreturn)) void t0_die() throw();`。
4. **`[[noreturn]]` 声明点与 noexcept/throw 交互**：`probe_noreturn_diag.cpp`（`CXX14_NORETURN void bad_noreturn() { return; }`）g++ 报 `function declared ‘noreturn’ has a ‘return’ statement [-Werror]`、clang++ 报 `function 'bad_noreturn' declared 'noreturn' should not return [-Werror,-Winvalid-noreturn]`（2/2 rc=1）；typeindex 公开面无 noreturn 声明点，不抛成员（`throw()`/`noexcept`）与 noreturn 无交互。
5. **对齐探针**（`probe_align.cpp`，两编译器 C++14 严格档）：`alignof(type_index)=8`、`alignof(const type_info*)=8`、`alignof(std::type_index)=8`、`sizeof(type_index)=8`、`alignof(hash<type_index>)=1`、`alignof(std::hash<std::type_index>)=1`、`alignof(max_align_t)=16`；`alignas(type_index)` 缓冲/`aligned_storage<8,8>`/普通 `new` 实测对齐均 8；栈 `alignas(32)` 容器对齐 32、静态 `alignas(64)` 容器对齐 64、`offsetof(holder,value)=0`；两编译器 compile+run rc=0，`PROBE-OK (align)`。
6. **over-aligned 堆 new 探针**（`probe_overaligned_new.cpp`，C++14）：`new aligned_holder{...}`（`alignas(32)` 容器）g++ 告警 `‘new’ of type ‘aligned_holder’ with extended alignment 32 [-Waligned-new=]` + `note: uses ‘void* operator new(std::size_t)’, which does not have an alignment parameter` + `note: use ‘-faligned-new’ to enable C++17 over-aligned new support`，clang++ 无告警；非 `-Werror` 档 g++ 告警并运行 rc=0、clang++ 无告警 rc=0（严格档 `-Werror` 下 g++ 告警升为编译错误 rc=1，故按告警档记录），本次指针恰好 32 对齐（取决于分配器，非库保证）→ C++14 无 aligned new；栈/静态 over-aligned 对齐由编译器保证，B6 登记（不写 over-aligned 堆分配断言）。
7. **TLS 探针**（`probe_tls.cpp` C++14 `-pthread`）：两编译器 compile+run rc=0，`PROBE-OK (tls)`：主线程与 worker 线程 `&thread_local type_index` 地址不同、worker 内 `type_index` 相等/`name()` 与 `typeid(int)` 一致、`thread_local int` 计数器隔离（main=7、worker=0）。C++98：`probe_tls_98.cpp`（`thread_local`）g++ `identifier ‘thread_local’ is a keyword in C++11 [-Werror=c++11-compat]` + `‘thread_local’ does not name a type`、clang++ `unknown type name 'thread_local'`；`probe_tls_98_gnu.cpp`（`__thread`）g++ `non-local variable ‘tl_type’ declared ‘__thread’ needs dynamic initialization`、clang++ `initializer for thread-local variable must be a constant expression`（均失败）→ C++98 无 TLS 载体（B4 证据）。
8. **负向（新增 2 条 C++14）**：`neg_typeindex_not_overaligned.cpp`（`static_assert(alignof(cxx14::type_index) > alignof(aligned_probe_32), ...)`，`NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>`）与 `neg_typeindex_thread_local_no_default_ctor.cpp`（`thread_local cxx14::type_index value;`，`NEG-EXPECT: no matching function for call|no matching constructor|cannot be default-constructed|no default constructor`），均带 `NEG-STD: c++14` 与 `NEG-LINE` 行内诊断；实测 g++/clang++ 诊断命中 NEG-EXPECT（not_overaligned 第 27 行 `static assertion failed`；TLS 第 21 行 `no matching function for call to ‘cxx14::type_index::type_index()’`/`no matching constructor for initialization of 'cxx14::type_index'`），两编译器 PASS。
9. **回归**：库头 0 改动；既有 `tests/cxx14/typeindex/` 3 TU（10 TEST）与 `tests/unit/typeindex/` 5 目标/37 TEST 全 PASS（g++/clang++，严格档）。

### 9.3 正向/负向证据与验证

- **正向**：新增 `tests/cxx14/typeindex/typeindex_cxx14_attr_align_tls_test.cpp`（1 TU / 5 TEST / 3 `CONTRACT:` 标记 B4/B5/B6；`TypeIndexCxx14AttrAlignTls.*`）：自然对齐与指针/宿主/`max_align_t`/`alignment_of`/cv/`sizeof`/`offsetof`/hash 空类对齐 + 13 项 `static_assert`；`alignas(type_index)` 缓冲、`aligned_storage`、普通 `operator new` 对齐；`alignas(32/64)` 容器栈/静态对齐；`thread_local` 每线程独立载体（地址不同、值与 `name()` 正确、计数器隔离）；公开面全调用 `-Werror` 哨兵 + 六比较/hash/name 与宿主对拍；严格档两编译器 5/5 PASS。
- **负向**：新增 2 条（§3 #7/#8），`run_negative_tests.py --module typeindex` g++/clang++ 均 **8/8 PASS**（`NEG-STD: c++14` 生效）。
- **测试数量（同步 §0）**：`tests/cxx14/typeindex/` 4 TU / 15 TEST；`tests/negative/typeindex/` 8 条；`tests/unit/typeindex/` 5 个 gtest TU + 2 个辅助 TU / 37 TEST 不变。
- **验证命令与结果**（独立路径 `/tmp/cxx14-118b-worker8/`；g++ 15.2.0 / clang++ 22.1.2；gtest 库 `/tmp/cxx14-118b-worker8/gtest/libgtest.a`、`libgtest_main.a`）：
  - 全套脚本 `/tmp/cxx14-118b-worker8/run_typeindex.sh <cxx> <tag>`（cxx14 4 TU 严格档 C++14 + unit 5 目标严格档 C++98）：g++、clang++ 各 **9/9 目标 PASS（cxx14 15 TEST + unit 37 TEST = 52 TEST/编译器）**、0 告警；
  - 独立 Ninja 构建（`cmake -S . -B /tmp/cxx14-118b-worker8/build -G Ninja -DCMAKE_BUILD_TYPE=Release` 后 `ninja` 构建上述 9 目标；`ctest --test-dir /tmp/cxx14-118b-worker8/build -R typeindex --output-on-failure`）：**9/9 PASS**、0 告警（cxx14 标准模式注册 101 个 TU）；
  - `python3 tools/run_negative_tests.py --repo . --module typeindex --cxx g++`（clang++ 同）：**8/8 PASS**（FAIL 0）；
  - `python3 tools/check_contract_refs.py --repo . --module typeindex`：**5 项 PASS（FAIL 0）**（A/B 16 行、B 边界 6 行、标记 94 个/8 文件）；`python3 tools/test_purity.py --repo . --module typeindex --gate`：**16/16 PASS（0 FAIL）**（gtest TU 9、辅助 TU 2、负向 8、helper 3，共 22 源）；
  - 库文件 0 改动（`git diff --stat -- include/cxx14/typeindex` 为空；报告 `docs/验证/1.1.8/typeindex.md`）。


## 10. 1.1.9 声明与链接审查章节（lead，task-233）

### 10.1 口径与结论

- **范围**：`接口属性审查范围.md` §6（1.1.9 专章：声明/链接/ODR）；`docs/1.1.9计划书.md`；基线 `ver119/integration` 自 `main` `1df01f22`，T0 `b93f05d5` / T1 `a1a2f52a` 后续重放为 `966ce70c`（清空重建后）。
- **结论**：**P0 = 0；P1 = 0；P2 = 1**（新增 2-TU ODR 证据测试）；B 类边界由 6 项扩为 7 项（新增 B7 外部链接类型跨 TU 身份；B1/B2 沿用）；C/D 类不变。库实现 0 改动（`typeindex` 为薄封装，无静态数据成员类外定义、无匿名命名空间、无 `extern "C"`、无 `extern template`、无 `using` 别名模板；`type_index` 与 `hash<type_index>` 成员均为类内定义，2-TU 地址唯一）。
- **接口面审计**：`type_index` 6 个比较运算符、`hash_code()`、`name()` 均为类内 inline 成员；`hash<type_index>::operator()` 类内 inline；无静态数据成员、无 friend、无 `static` 函数、无默认实参（构造为 `type_index(const std::type_info&)`，无默认实参）；无 `extern "C"`/`extern template`/显式实例化/匿名命名空间。公开头 133 行，与 GCC 6.4 `typeindex:52-105` 同形（A1–A16 沿用）。
- **ODR 证据**：2-TU 链接后 `&type_index::hash_code`、`&type_index::name`、`&type_index::operator==`、`&hash<type_index>::operator()` 在两侧 TU 相等；共享外部链接类型 `typeindex_odr_shared_type` 的 `typeid` 地址唯一；两 TU 构造的 `type_index` 值、`name()`、`hash_code()` 一致；`hash` 结果与 `hash_code()` 一致。
- **B7 边界**：外部链接类型的身份由宿主 ABI 决定；内部链接/函数局部类的跨 TU 身份差异仍按 B1 由宿主决定，库与宿主 `std::type_info` 判定完全一致。`hash_code()` 数值仍按 B2 只测关系不测具体数值。

### 10.2 审计方法与原始证据

1. **头文件审计**：`include/cxx14/typeindex/typeindex.hpp` 133 行；`static` 成员 0、`extern "C"` 0、`extern template` 0、匿名命名空间 0、`using` 别名模板 0、类外静态数据成员定义 0、`friend` 0、默认实参 0；仅 1 个数据成员 `const std::type_info* _M_target`（private）；无 `virtual`/`override`/`final`/`constexpr`/`auto`/`decltype`。
2. **2-TU 测试**：新增 `tests/unit/typeindex/typeindex_odr_link_shared.hpp`、`typeindex_odr_link_test.cpp`、`typeindex_odr_link_test_tu2.cpp`；主 TU 4 TEST / 8 `CONTRACT:` 标记（A4/A10/A12/A16/A17/A18/B7），辅助 TU 提供成员函数地址、共享类型 `type_info*`、`type_index` 值、另一类型 `type_info*`；按 `tests/CMakeLists.txt` `<stem>_*.cpp` 约定自动链接，不改 CMake。
3. **严格档验证**：`g++`/`clang++` `-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests -isystem third_party/googletest/include` + `libgtest.a`/`libgtest_main.a`；两编译器编译 0 告警、运行 4/4 PASS（2026-12-23 09:29 本机）。
4. **契约/纯度/负向**：`python3 tools/check_contract_refs.py --repo . --module typeindex`、`python3 tools/test_purity.py --repo . --module typeindex --gate`、`python3 tools/run_negative_tests.py --repo . --module typeindex --cxx g++`（clang++ 同）由 lead 最终门禁统一复跑；负向 8 条不变。
5. **未执行声明**：未在旧编译器（GCC 4.4.7/Clang 3.4.2）、MSVC、macOS 上运行本新增 TU；未跑覆盖率门禁（typeindex 覆盖门禁由 lead 统一执行）；未改 CMake；未改库头。三机验证在 1.1.9 发布前统一执行。

## 11. 1.1.10 类型 / 成员 / 模板属性审查章节（task-253）

### 11.1 口径与结论

- **范围**：`接口属性审查范围.md` §7（1.1.10 类型/成员/模板属性 20 模块）+ `docs/1.1.10计划书.md` + `docs/验证/1.1.10/README.md`；基线 `ver1110/integration`（自 `main` `b591ff97` 分出）；参考唯一下限 `third_party/gcc-6.4/include/c++/6/typeindex:52-105`、`bits/functional_hash.h:57-86`，宿主 GCC 15 `std::type_index`/`std::hash` 仅作标准强制可观察语义对照。
- **结论**：**P0 = 0；P1 = 0；P2 = 2**。P2-1：新增 `tests/cxx14/typeindex/typeindex_cxx14_type_member_template_test.cpp`（1 TU / 5 TEST / 15 `CONTRACT:` 标记 A1–A12/A16/B6/B8）。P2-2：新增 4 条 C++14 负向（§3 #9–#12）+ 同步契约计数（A 18 / B 8 / C 2 / D 2 = 30 行）、完成状态、§3、§7、§11。**B 类边界由 7 项扩为 8 项**：新增 B8（`hash` 主模板与 cv 限定实参 `hash<const type_index>`）；B1–B7 沿用、不重开。**C/D 类不变**（C1 `before()`、C2 `operator<<`、D1 `raw_name()`、D2 默认构造）。**库实现 0 改动**（`include/cxx14/typeindex/typeindex.hpp` 133 行未改；未新增宏/设施；1.1.5–1.1.9 结论不回退）。
- **类型属性（类级）**：`cxx14::type_index` = 单 private 指针 `const ::std::type_info* _M_target` + 用户提供 `type_index(const std::type_info&)`，隐式拷贝/移动/赋值/析构。判定：`is_class=1`、`is_empty=0`、`is_trivial=0`、`is_trivially_default_constructible=0`、`is_trivially_copy/move_constructible=1`、`is_trivially_copy/move_assignable=1`、`is_trivially_destructible=1`、`is_trivially_copyable=1`、`is_pod=0`、`is_standard_layout=1`、`is_literal_type=0`、`is_final=0`、`is_polymorphic=0`、`is_abstract=0`、`has_virtual_destructor=0`、`is_default_constructible=0`、`is_nothrow_default_constructible=0`、`is_copy/move_constructible=1`、`is_nothrow_copy/move_constructible=1`、`is_copy/move_assignable=1`、`is_destructible=1`、`is_nothrow_destructible=1`；`hash<type_index>`：空类（`is_empty=1`）、`is_class=1`、`is_trivial=1`、`is_pod=1`、`is_standard_layout=1`、`is_literal_type=1`、`is_trivially_*` 全 1、`is_default_constructible=1`、`is_nothrow_default_constructible=1`、`is_destructible=1`、`is_final/polymorphic/abstract=0`、`has_virtual_destructor=0`。均与宿主 `std::type_index`/`std::hash<std::type_index>` 及 GCC 6.4 源码形状同值（`cxx14::is_*` 层与宿主 `std::is_*` 对拍 87 行 0 差异，两编译器）。
- **成员/访问/布局**：唯一数据成员 `const ::std::type_info* _M_target`（`typeindex.hpp:114`，private）；`sizeof(type_index)`/`alignof(type_index)` 本机 x64 8/8、-m32 4/4 == `sizeof(const std::type_info*)` == 宿主 `std::type_index`；`<= alignof(std::max_align_t)`（x64 16）→ **非 over-aligned**；`hash<type_index>` 空类 `sizeof/alignof=1/1` == 宿主 `std::hash`。成员函数指针类型（`&type_index::hash_code`、`&type_index::name`、六比较、`&hash<type_index>::operator()`）与各自类 `const` 成员指针 typedef 逐一吻合；const 成员经 const 左值/非 const 左值/右值对象及成员指针调用均可；无静态数据成员、无变量模板、无默认实参、无 friend、无 `static` 成员函数、无类外定义（1.1.9 结论沿用）。
- **模板 / SFINAE / ODR**：`type_index` 非聚合、无指针构造/两参构造（`{ &typeid(int) }` 与 `(typeid(int), typeid(double))` 两编译器均编译失败，§3 #9/#10）；`const type_info&`/`type_info&`/`type_info` 可隐式转换构造 `type_index` 并作为 `==`/`!=`/`<`/`<=`/`>`/`>=`/赋值/`hash` 调用的右操作数（宿主同）；反向 `type_info == type_index` 不可用；`hash<type_index>` 经隐式转换接受 `const type_info&`/`type_info&`/`type_info`，拒绝 `const type_info*`/`int`/`void*`；`hash<const type_index>` 落主模板不可默认构造（B8、§3 #11；GCC 6.4 只 include 模块头时为不完整类型、加 `<functional>` 后主模板私有 move ctor/私有 dtor 不可默认构造；我方仅 include 模块头即命中已定义主模板的 deleted 诊断，两实现均失败、可用性一致）；成员函数地址跨 TU 唯一沿用 1.1.9 2-TU ODR 证据（A17/A18）；`template struct hash<type_index>` 显式实例化对全特化不产生新实例化、`extern template struct hash<type_index>` 命名空间作用域被两编译器接受（探针记录，无正/负向断言）。
- **标准属性 / TLS**：沿用 1.1.8 B4/B5（模块公开面无 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 消费点；TLS 无公开 API/内部载体，不伪造可选设施）；1.1.10 无新增。`CXX14_DETAIL_NOEXCEPT` 10 处（C++14 `noexcept` / C++98 `throw()`）。
- **跨模块 / 共享**：未改库头、共享平台头、CMake、其他模块；无跨模块问题需上报。

### 11.2 审计方法与原始证据

1. **头文件锚点**：`include/cxx14/typeindex/typeindex.hpp` 133 行；`struct type_index`（:64）、构造（:65-66）、六比较 `==`/`!=`/`<`/`<=`/`>`/`>=`（:68-90）、`hash_code()`（:92-106，name() 字节 FNV-1a，BUG-TYPEINDEX-002）、`name()`（:108-111）、private `_M_target`（:114）、`hash` 主模板前置（:116）、`hash<type_index>` 特化（:118-129）；include 仅 `<typeinfo>`、`<cstddef>`、`<cxx14/container/container.hpp>`（:50）。
2. **类型属性探针**（scratch `/home/wpx/桌面/tmp/cxx14-1110-w118b-3/ti/`）：`probe_matrix.cpp`/`out_matrix_{gcc,clang,std}.txt` 逐项输出 `cxx14::type_index`/`cxx14::hash<cxx14::type_index>` 与宿主 `std::type_index`/`std::hash` 的类型属性、构造/转换/赋值表达式资格、成员指针与布局；`probe_cxx14traits.cpp` 对拍 `cxx14::is_*` 层；两编译器 0 差异。
3. **成员/布局/访问**：`probe_matrix` 输出 + 新 TU `MemberAccessLayoutAndCvBinding`；`sizeof`/`alignof` 在 x64 与 -m32 实测（8/8、4/4）。
4. **模板/SFINAE 探针**：`n_brace.cpp`、`n_twoarg.cpp`、`n_hconst.cpp`、`n_vol.cpp` 与 `probe_neg.cpp`/`probe_neg2.cpp`（含 `hash<const>` 在仅模块头/加 `<functional>` 两形态、显式实例化、`extern template`、`type_info` 反向比较、`hash<type_index>` 指针/int/void* 拒绝等）；诊断写入 §3 #9–#12 的 NEG-EXPECT（措辞无关正则）。
5. **GCC 6.4 基线**：`third_party/gcc-6.4/include/c++/6/typeindex:52-105`（同形类/成员/特化，`:98` 主模板仅前置声明）；`bits/functional_hash.h:57-58`（主模板前置声明）、`:84-86`（`hash<T> : __hash_enum<T>` 非枚举基类私有 move ctor + 私有 dtor）。
6. **1.1.10 计划/范围**：`docs/1.1.10计划书.md` §4 任务表（typeindex task-253）、§8 既有 B#31/B#32 不重开；`docs/验证/1.1.10/README.md`。

### 11.3 正向/负向证据与验证结果（2026-12-24 本机，g++ 15.2.0 / clang++ 22.1.2）

- **正向新增**：`tests/cxx14/typeindex/typeindex_cxx14_type_member_template_test.cpp`（1 TU / 5 TEST：`TypeIndexTraitsAndLayoutMatchGcc64Baseline`、`HashFunctorTraitsAndLayoutMatchGcc64Baseline`、`MemberAccessLayoutAndCvBinding`、`TemplateSpecializationAndSfinaeBoundaries`、`RuntimeComparisonAndHashParity`；15 `CONTRACT:` 标记 A1–A12/A16/B6/B8）。严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`：g++/clang++ x64 均 5/5 PASS；`-m32` 均 5/5 PASS（gtest32 链接）。
- **正向回归**：`tests/cxx14/typeindex/` 两编译器 x64 5 TU / 20 TEST 全 PASS（既有 4 TU/15 TEST + 新增 1 TU/5 TEST）；`tests/unit/typeindex/` 6 TU / 41 TEST 全 PASS（独立 Ninja 构建 target 实跑）；C++98 目标保持可编译（库头未改）。
- **负向**：`python3 tools/run_negative_tests.py --repo . --module typeindex --cxx g++` 与 `--cxx clang++`：**12/12 PASS、FAIL 0**（§3 #9–#12 新增）。
- **纯度/契约/卫生**：`python3 tools/test_purity.py --repo . --module typeindex --gate`：16/16 PASS；`python3 tools/check_contract_refs.py --repo . --module typeindex`：5/5 PASS（A/B 接口契约行 18、B 边界行 8、契约标记 116 个 / 10 文件）；`check_license_headers.py`：total=1298 derived=68 self=1230 bad=0；`git diff --check` rc=0；库头 `git diff --stat -- include/cxx14/typeindex` 为空。
- **独立 Ninja 构建**：`/home/wpx/桌面/tmp/cxx14-1110-w118b-3/build`（`cmake -S . -B build` + `ninja -j2`，0 告警），`ctest --test-dir build -R typeindex`：**11/11 PASS（0.08s）**（unit 6 + cxx14 5）。

### 11.4 未执行声明

- 未在旧编译器（GCC 4.4.7 / Clang 3.4.2）、MSVC、macOS 上运行本新增 TU/负向；未执行三机 8 配置总回归（打 tag 前由 lead 统一执行）；未跑覆盖率门禁；未改 CMake、库头、共享平台头或其他模块；不更新 `九机验证报告.md`。跨平台/三机结论在 1.1.10 发布前由 lead 统一补测。

## 12. 1.1.11 负向测试修订章节（lead，task-275）

### 12.1 口径与分类

- **范围**：`docs/1.1.11计划书.md` N1/N2/N3 规则；`tests/negative/typeindex/` 12 条基线（4 条 C++98 + 8 条 C++14）；1.1.11 不改库、不改正测/CMake；`docs/验证/1.1.11/typeindex.md` 为交付报告。
- **分类结论**：12 → **10**。N1 10 / N2 0 / N3 2 删除（清零）；负向空池无共享 `tests/negative/cxx14/` 文件，契约/README 无池计数变化。
- **保留（N1）**：`before`/`operator<<`/`raw_name`/默认构造（C1/C2/D1/D2）；非多态 `dynamic_cast`（1.1.7）；TLS 无默认构造（1.1.8）；花括号指针构造、两参构造、`hash<const type_index>` 主模板、volatile 成员调用（1.1.10）。逐条依据已写入各用例首部注释：C++14 条文、GCC 6.4 公开头/实现范围与宿主 std 探针一致。
- **删除（N3，形状锁）**：`neg_typeindex_private_member_not_accessible.cpp`（私有成员访问形状）、`neg_typeindex_not_overaligned.cpp`（非 over-aligned 形状）。二者锁定实现形状而非标准公开契约，按 1.1.11 规则删除并清零，不迁移池；其原契约语义（A/B 接口面）仍由 §1 的 B6/访问控制与 1.1.7/1.1.8 正测/报告承担。
- **无 N2**：typeindex 负向不依赖 1.1.10 类型属性/成员模板近似（无 `has_member` 类 walker 证据），无 on-type 框架改写项；`hash` 主模板负向为直接 deleted/incomplete 行为，保留 N1。
- **A/B 契约面不变**：A 18 / B 8 / C 2 / D 2 共 30 行；§1 测试证据列与 `// CONTRACT:` 标记未改。

### 12.2 改动清单

- 删 `tests/negative/typeindex/neg_typeindex_not_overaligned.cpp`、`neg_typeindex_private_member_not_accessible.cpp`（2 条 N3）。
- 保留的 10 条负向文件仅补充 `1.1.11 N1 依据` 注释（不改 `NEG-EXPECT`/`NEG-LINE`、不改 include/断言语义；`git diff` 行级可核）。
- 本契约：§0 测试目录/完成状态、§3 清单与结果、§7 清单、本节；`docs/验证/1.1.11/typeindex.md` 9 节；README 索引行由 lead 集成回填。
- 未改：`include/**`、`tests/unit/**`、`tests/cxx14/**`、`tests/integration/**`、`tests/CMakeLists.txt`、其它模块契约。

### 12.3 验证证据（本机 g++ 15.2.0 / clang++ 22.1.2，2026-12-24）

- 负向：`python3 tools/run_negative_tests.py --repo . --module typeindex --cxx g++` → **10/10 PASS、FAIL 0**；`--cxx clang++` 同。
- 契约：`python3 tools/check_contract_refs.py --repo . --module typeindex` → **5/5 PASS**（A/B 30 行、标记/文件数按工具输出）。
- 纯度：`python3 tools/test_purity.py --repo . --module typeindex --gate` → 16/16 PASS；`git diff --check` rc=0；许可证头审计 `total=... bad=0`。
- 未在本轮重跑 unit/cxx14 全量 ctest（未改正测/库头；ctest 由 lead 全量集成验证承担）；三机 8 配置在 1.1.11 发布前统一执行。

### 12.4 未执行声明

- 未在 GCC 4.4.7 / Clang 3.4.2 / MSVC / AppleClang 实机跑本模块负向（由 lead 的 1.1.11 三机轮统一覆盖）；未跑覆盖率门禁；未更新 `九机验证报告.md`。
