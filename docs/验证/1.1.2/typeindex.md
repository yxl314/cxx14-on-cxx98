# 1.1.2 属性修复验证 · typeindex

> 版本轮次：**1.1.2 / ref 限定（左右值调用、ref 比较/哈希边界）**
> worktree：`/home/wpx/桌面/tmp/cxx14-112-worktrees/typeindex`（分支 `ver112/typeindex`，基线 1.1.1 `b232d8dd`）
> 模块：`include/cxx14/typeindex/**`、`tests/unit/typeindex/**`
> 审计口径：`/home/wpx/桌面/tmp/cxx14-on-cxx98/接口属性审查范围.md`（§2.2/§2.12、P0/P1/P2 判级）+ `ATTRIBUTE-CHECKLIST.md`
> 探针目录（不随库提交）：`/home/wpx/桌面/tmp/cxx14-111-probes/`
> 构建目录：`/home/wpx/桌面/tmp/cxx14-112-build/typeindex-tt`（`-j4` 串行构建）

## 1. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | 未发现左右值/ref 相关 P0：C++14 std 的 `type_index` **没有任何 ref-qualified 成员**（构造/六个比较/hash_code/name 均 `const`，比较与哈希函子取 `const type_index&`，vendored GCC 6.4 参考核对）；cxx14 结构/命名/`const` 限定与之一致。临时（右值）`type_index` 上全部成员可调用；比较结果与宿主 `type_info` 的 `==`/`before` 委托一致；`name()` 返回指针指向 `type_info` 静态存储，临时析构后仍有效；`hash<type_index>::operator()` 的 const 函子/临时函子/左值/右值实参均可用；临时作 cxx14 与宿主 std 容器键均可用；ref 绑定边界与 std 同一语言规则 |
| P1 | 1（继承 1.1.1 登记） | 10 处成员缺 `noexcept`（构造、6 个比较、`hash_code()`、`name()`、`hash<type_index>::operator()`；C++14 std 全部 `noexcept(true)`）。本模块契约按「C++98 不声明异常规范、行为等价」设计；修复需连带更新 `docs/test-contract/typeindex.md`（不在本任务写作用域），留待属性轮统一处理 |
| P2 | 1（观察级，非缺陷） | `hash<type_index>` 提供 `result_type`/`argument_type` 两个 typedef：与项目锁定的参考实现 GCC 6.4 `typeindex` **一致**；仅与当前宿主 libstdc++ 15 的 `std::hash` 特化（已无这两个 typedef）存在差异，属参考版本差异，不判缺陷 |
| B 边界（保持） | 3 | B1 内部链接/函数局部类型跨 TU 身份由宿主 ABI 决定；B2 `hash_code()` 数值不跨实现承诺（cxx14 = `name()` FNV-1a，只保证相等同值/进程内稳定/与 `hash<type_index>()` 一致）；`before`/`operator<` 顺序依宿主 ABI 实现定义，只锁委托一致性 |

`include/cxx14/typeindex/**` **无源码改动**（P0=0；P1 需契约同步，P2 为参考版本差异）。

## 2. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/typeindex/typeindex_value_category_test.cpp` | 新增 | 左右值调用 / ref 比较与哈希边界 / 容器键专项测试（6 TEST，纯 C++98，GLOB 自动注册，无 CMake 改动） |
| `docs/验证/1.1.2/typeindex.md` | 新增 | 本报告 |

## 3. ref-qualified / const 边界核对（vs 项目参考 GCC 6.4 `<typeindex>`）

| 成员 | C++14 std（GCC 6.4 参考） | cxx14 现状（`typeindex.hpp`） | 级别 |
|---|---|---|---|
| `type_index(const type_info&)` | 非 explicit，`noexcept` | 非 explicit；无异常规范 | P1（noexcept） |
| `operator==/!=/</<=/>/>=` | `const`，形参 `const type_index&`，`noexcept` | 均 `const`，形参 `const type_index&`；无异常规范 | P1（noexcept） |
| `hash_code() const` | `const`，`noexcept` | `const`；无异常规范 | P1（noexcept） |
| `name() const` | `const`，`noexcept`，返回 `const char*` | `const`；无异常规范 | P1（noexcept） |
| `hash<type_index>::operator()` | `const`，形参 `const type_index&`，`noexcept` | 同形（`const` const&）；无异常规范 | P1（noexcept） |
| ref-qualified 成员（`&`/`&&`） | **无** | **无**（若误加 `&&` 会使右值调用失效——由新测试的右值调用锁定） | — |
| `result_type`/`argument_type`（hash） | GCC 6.4 参考提供 | 提供 | P2（与宿主 libstdc++ 15 的参考版本差异） |

## 4. 左右值调用 / ref 边界矩阵（新增测试覆盖，纯 C++98）

| # | 场景 | 结果 | 证据 |
|---|---|---|---|
| 4.1 | 临时 `type_index` 六个比较（右值 vs 右值 / 右值 vs 左值 / 左值 vs 右值） | 与宿主 `type_info::operator==`/`before` 委托一致（顺序实现定义，只锁委托） | 新测试 `RvalueComparisonDelegatesToHostBefore`；探针 6 组对拍 |
| 4.2 | 临时 `type_index` 的 `name()`/`hash_code()` | 可用、稳定；`name()` 与宿主 `typeid().name()` 一致；`hash_code()` 相等类型同值 | 新测试 `RvalueNameAndHashCode` |
| 4.3 | `name()` 指针生命周期 | 指向 `type_info` 静态存储：临时 `type_index` 析构后指针仍有效且内容一致 | 同上（`kept` 检查）；探针 `name pointer survives temporary` |
| 4.4 | `hash<type_index>`：const 函子、临时函子、左值/右值实参 | 全部可用；返回值 = `hash_code()` | 新测试 `HashFunctorConstRefArgumentBoundary`；探针 4 组 |
| 4.5 | hash 函子成员指针签名 | `std::size_t (hash::*)(const type_index&) const` 取址 + 经 const 函子/临时函子调用 | 同上 |
| 4.6 | `result_type`/`argument_type` 类型身份 | `size_t` / `type_index` | 同上（A12） |
| 4.7 | ref 绑定：prvalue 绑 `const type_index&`（生命周期延长）、不得绑非 const 左值引用 | 与 std 同一语言规则 | 新测试 `RefBindingBoundaries`；探针 3 项 |
| 4.8 | 右值拷贝构造 / 右值赋值 / 宿主 `type_info&` 隐式转换 | 均正确（含 `copied((value_category_index(alpha)))` 拷贝初始化） | 新测试 `CopyAndAssignmentFromRvalue` |
| 4.9 | 右值键容器：cxx14 `set/map/unordered_set`（临时键插入/查找/计数） | 全部正确（无序容器走 hash 函子 const 路径） | 新测试 `RvalueKeysInContainers` |
| 4.10 | 宿主标准库容器：`std::set`/`std::map`/`std::vector<cxx14::type_index>`（右值键/临时键） | 可用（`std::less` 走 `operator<`，A13） | 同上；探针 `std::set with rvalue cxx14 type_index` 等 |
| 4.11 | 与 std 互操作边界：`std`/cxx14 `type_index` 互不可隐式转换 | 双向 `is_convertible` 为假（两者互不相关，符合预期） | 探针（C++14 档） |

探针 `typeindex_valcat_probe.cpp`：C++98 档 **23/23**、C++14 档 **33/33**（g++15 / clang22）通过；含 `trivially copyable`、`trivially copy constructible`、`is_convertible<const type_info&, type_index>`、`is_default_constructible`、`is_copy_assignable` 与 std 逐项对拍（全部一致）。

## 5. P1/P2 登记（本轮不修复）

| # | 项 | 说明 | 级别 |
|---|---|---|---|
| P1-1 | 10 处成员缺 `noexcept` | 构造、6 个比较、`hash_code()`、`name()`、`hash<type_index>::operator()`；C++14 std 全为 `noexcept(true)`。本模块契约 §1 注明 C++98 不声明异常规范、行为等价；修复需在 `typeindex.hpp` 补 `throw()`（C++98 等价、C++11+ 即 `noexcept(true)`）并同步契约异常保证列 | P1（继承 1.1.1 登记） |
| P2-1 | `hash` 的 `result_type`/`argument_type` | 与项目参考 GCC 6.4 一致；仅与当前宿主 libstdc++ 15 不同（该版本 `std::hash` 特化不再提供这两个 typedef） | P2（参考版本差异，非缺陷） |
| B1/B2 | 跨 TU 身份、hash 数值 | 已由既有 `InternalLinkageBoundaryMatchesHostABI`、`HashCodeAgreesAcrossTUsForSameType` 等测试锁定；本轮未改 | B（文档化） |

## 6. 构建与测试（串行，`-j4`）

```bash
cmake -S /home/wpx/桌面/tmp/cxx14-112-worktrees/typeindex \
      -B /home/wpx/桌面/tmp/cxx14-112-build/typeindex-tt \
      -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build /home/wpx/桌面/tmp/cxx14-112-build/typeindex-tt -j4 \
      --target cxx14_test_unit_typeindex_typeindex_test \
               cxx14_test_unit_typeindex_typeindex_const_test \
               cxx14_test_unit_typeindex_typeindex_value_category_test
ctest -R "typeindex" --output-on-failure
```

结果：**ctest -R typeindex 3 项全通过**（既有 15 TEST 主 TU、1.1.1 新增 const 专项 TU + 本轮新增 `value_category_test` 6 TEST）。新测试跨档自检（`-fsyntax-only -Wall -Wextra -Werror`）：g++ `-std=c++98/14`、clang++ `-std=c++98/14` 0 告警。

门禁：`check_layout` / `check_license_headers` / `test_purity` / `layer_guard` / `platform_guard` / `check_contract_refs --module typeindex` / `fake_green_guard`（268/268 源对账）全部 PASS；负向用例 **4/4 PASS**。

## 7. 未纳入本轮

- P1-1（10 处 noexcept）：修复需同步 `docs/test-contract/typeindex.md` 异常保证列，契约文档不在本任务写作用域，留待属性轮统一处理。
- P2-1（hash typedef 与宿主版本差异）：保持向项目参考 GCC 6.4 对齐，不改。
- B1/B2 平台/数值边界保持文档化，不伪造。
