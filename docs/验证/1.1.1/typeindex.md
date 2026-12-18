# 1.1.1 属性修复验证 · typeindex

> 版本轮次：**1.1.1 / 属性族 const-volatile-mutable（typeindex 模块）**
> worktree：`/home/wpx/桌面/tmp/cxx14-111-worktrees/typeindex`（分支 `ver111/typeindex`，基于 1.1.0 `11c465f3` 新建独立 worktree）
> 模块：`include/cxx14/typeindex/**`、`tests/unit/typeindex/**`
> 审计口径：`/home/wpx/桌面/tmp/cxx14-on-cxx98/接口属性审查范围.md`（§2.1/§2.11/§2.12、P0/P1/P2 判级）+ `ATTRIBUTE-CHECKLIST.md`
> 探针目录（不随库提交）：`/home/wpx/桌面/tmp/cxx14-111-probes/`
> 构建目录：`/home/wpx/桌面/tmp/cxx14-111-build/typeindex-tt`（`-j4` 串行构建）

## 1. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | 未发现 const 相关缺陷：六个比较成员 + `hash_code()` + `name()` 全部为 **const 成员**，const 对象/const& 上可调用；`hash<type_index>` 的 `operator()(const type_index&) const` 可由 **const 函子**调用（C++14 [unord.hash] Callable-with-const 要求）；const `type_index` 可作有序/无序容器键（含 const 容器上的 find/count）；拷贝语义/容器键/跨 TU 一致性均与宿主 `std::type_info` 对拍通过 |
| P1 | 10（属性） | `type_index` 构造、6 个比较、`hash_code()`、`name()` 与 `hash<type_index>::operator()` **缺 `noexcept`**（C++14 std 全部为 `noexcept(true)`）；C++98 无 noexcept 语法，本库按契约 §1 设计「不声明异常规范、行为等价」，登记为属性轮 P1 |
| P2 | 2 | ① 契约 §1 文字「type_index 成员除 `name()` 外均 noexcept」不准确——C++14 std 的 `name()` 也是 noexcept；② `hash<type_index>` 提供 `result_type`/`argument_type`（C++14 `std::hash` 特化已无这两个 typedef，cxx14 为 C++98 容器旧式 trait 保留） |
| B 边界（保持） | 3 | B1 内部链接/函数局部类型的跨 TU 身份由宿主 ABI 决定；B2 `hash_code()` 数值不跨实现承诺（cxx14 = `name()` FNV-1a，与宿主数值不同，只保证「相等同值 + 进程内稳定 + 与 `hash<type_index>()` 一致」）；B3 `-fno-rtti` 下构造按宿主编译器分档 |

`include/cxx14/typeindex/**` **无源码改动**（P0=0；P1/P2 涉及契约文档与属性轮，写作用域外）。

## 2. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/typeindex/typeindex_const_test.cpp` | 新增 | const 对象/const 成员/hash const/平台不变量专项测试（6 个 TEST，纯 C++98，GLOB 自动注册，无 CMake 改动） |
| `docs/验证/1.1.1/typeindex.md` | 新增 | 本报告 |

## 3. const 对象 / const 成员矩阵（P0 专项）

| # | 场景 | C++14 要求 | cxx14 现状 | 级别 | 证据 |
|---|---|---|---|---|---|
| 3.1 | const `type_index` 上的 `==/!=/</<=/>/>=` | 六个比较均 `const noexcept` 成员 | 六个均 const 成员（`typeindex.hpp:58-86`，`type_info` 薄封装 `struct type_index`）；const 对象/const& 上全部可调用 | — | 新测试 `ConstObjectComparisonsAndObservers`；`OrderingDelegatesToHostBefore` 既有测试 |
| 3.2 | const `type_index` 上的 `hash_code()` / `name()` | const noexcept 成员 | 均 const 成员（`hash_code()` 在 `typeindex.hpp:88`、`name()` 在 `:105`） | — | 新测试（const 对象与 const& 同时观察） |
| 3.3 | const 成员函数指针取证：`bool (type_index::*)(const type_index&) const` 等 6 个 + `size_t (…)() const` + `const char* (…)() const` | 成员为 const | 9 个成员指针全部取址 + 经 const 对象调用成功 | — | 新测试 `ConstMemberFunctionPointers` |
| 3.4 | `hash<type_index>` 的 **const 函子**调用 | [unord.hash]：可默认构造/拷贝，`operator()` 为 const | `operator()(const type_index&) const`（`typeindex.hpp:116-126`）；const 函子、const 拷贝、const 引用调用均成功 | — | 新测试 `ConstHashFunctorAndHasherCopy` |
| 3.5 | const `type_index` 作有序/无序容器键 | 可用作关联/无序关联容器索引类型 | `set/map/multiset` 与 `unordered_set/unordered_map` 均可用；const 容器上 `find/count/size` 正常 | — | 新测试 `ConstTypeIndexAsContainerKey`；既有 `UsableAsOrderedContainerKey`/`UsableAsUnorderedContainerKeyAndSwappable` |
| 3.6 | const 值语义：const 拷贝构造/赋值给非 const 变量 | 值类型 | 均成功（仅持有 `const type_info*`） | — | 新测试 `ConstValueSemanticsAndCvIdentity`；既有 A2/A3 测试 |
| 3.7 | `volatile`/`mutable` | std 未给 type_index 任何 volatile/mutable 接口 | 头内无 mutable 数据成员、无 volatile 成员函数（唯一数据成员 `const std::type_info*`）；volatile 对象不可调用 const 成员属语言一致行为 | — | 源码审查；cv 变换断言（`remove_cv<const type_index>` 恒等） |
| 3.8 | const 键在自定义 const 成员函数内使用 | 成员 const 可用 | 成立（`ConstKeyHolder` 的 `same()`/`hash()` 均为 const 成员） | — | 新测试 `ConstTypeIndexAsContainerKey` 末段 |

结论：**P0 = 0**。

## 4. 平台差异与 hash 不变量（只锁关系，不锁数值）

| 检查 | 结果 | 级别 | 证据 |
|---|---|---|---|
| `name()` 非空、同类型稳定、与宿主 `typeid(T).name()` 一致（内容实现定义） | 通过 | — | 新测试 `PlatformInvariantsOnly`；既有 `NameIsNonEmptyStableAndMatchesHostTypeId` |
| `hash_code()` 进程内稳定、相等类型同值 | 通过 | — | 新测试；既有 `HashCodeRelationsWithoutNumericAssumptions` |
| `hash<type_index>()(x) == x.hash_code()` | 通过 | — | 新测试 `ConstHashFunctorAndHasherCopy`；既有 A12 测试 |
| `hash_code()` 数值 vs 宿主 `std::type_index::hash_code()` | **不同**（cxx14 为 `name()` FNV-1a；标准不承诺数值，只承诺相等同值） | B2（文档化） | 契约 §1.4 B2；头注释（BUG-TYPEINDEX-002 单一定义避免混合标准 ODR） |
| `before`/`operator<` 顺序 | 依宿主 ABI 实现定义；cxx14 与宿主 `type_info::before` 委托一致（只锁一致性） | B（文档化） | 新测试与既有 `OrderingDelegatesToHostBefore` |
| 内部链接/函数局部类型跨 TU 身份 | 与宿主 `std::type_info` 判定完全一致（cxx14 不自行判定） | B1（文档化） | 既有 `InternalLinkageBoundaryMatchesHostABI` 等 3 个跨 TU 测试 |
| `-fno-rtti` | 构造需 `typeid`，行为按宿主编译器分档（GCC/Clang 报错；MSVC `/GR-` 允许静态 typeid） | B3（文档化） | 契约 §1.4 B3 |

## 5. 属性对拍（C++14 std vs cxx14，探针 `typeindex_attrs_std.cpp`）

29 项属性对拍（g++15 `-std=c++11/14`、clang22 `-std=c++14`），**仅 11 项差异**：

- **10 项为 noexcept 缺口（P1）**：构造、`==/!=/</<=/>/>=`、`hash_code()`、`name()`、`hash<type_index>::operator()` 在 std 为 `noexcept(true)`，cxx14 未声明异常规范（C++98 无 noexcept；本模块契约选择不声明 `throw()`）。
- **1 项为 `hash` typedef 差异（P2）**：`cxx14::hash<type_index>` 提供 `result_type`/`argument_type`（C++98 旧式 trait 兼容），C++14 `std::hash` 特化已无这些 typedef。
- 其余 18 项一致：`is_copy_constructible/assignable`、`is_trivially_copyable/trivial/standard_layout`、非空、无默认构造、`type_info` 构造可隐式、nothrow 拷贝/析构、`size_t hash_code()`/`const char* name()` 返回值类型、const 函子可调用等。

## 6. 构建与测试（串行，`-j4`）

```bash
cmake -S /home/wpx/桌面/tmp/cxx14-111-worktrees/typeindex \
      -B /home/wpx/桌面/tmp/cxx14-111-build/typeindex-tt \
      -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build /home/wpx/桌面/tmp/cxx14-111-build/typeindex-tt -j4 \
      --target cxx14_test_unit_typeindex_typeindex_test \
               cxx14_test_unit_typeindex_typeindex_const_test
ctest -R "typeindex" --output-on-failure
```

结果：**2 项 typeindex 测试全通过**（既有 15 TEST 主 TU + 新增 `typeindex_const_test` 6 TEST）。新测试跨档自检（`-fsyntax-only`）：g++ `-std=c++98/14`、clang++ `-std=c++98/14` 通过（`-Wall -Wextra` 0 告警）。

门禁：`check_layout` / `check_license_headers` / `test_purity` / `layer_guard` / `platform_guard` / `check_contract_refs --module typeindex` / `fake_green_guard`（248/248 源对账）全部 PASS；负向用例 **4/4 PASS**。

## 7. 未纳入本轮

- P1（10 处 noexcept）：修复需在 `typeindex.hpp` 为成员补 `throw()`（C++11+ 档即 `noexcept(true)`），同时更新 `docs/test-contract/typeindex.md` 的异常保证列——契约文档不在本任务写作用域，登记给属性轮统一处理。
- P2 契约文字「除 `name()` 外均 noexcept」修正（`name()` 在 C++14 std 亦为 noexcept）及 `hash` typedef 说明，属文档轮。
- B2 hash 数值与宿主不同、B1/B3 平台边界保持文档化，不伪造。
