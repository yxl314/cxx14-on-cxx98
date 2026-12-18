# bitset 模块 1.1.2 第一轮属性验证（ref 限定 / 左右值调用 / 代理边界）

| 项 | 内容 |
|---|---|
| 版本 | **1.1.2 第一轮**（属性族：ref 限定 `&`/`&&`、左值/右值调用） |
| 模块 | bitset（公开头 1 个：`include/cxx14/bitset/bitset.hpp`；`tests/unit/bitset/**`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-112-worktrees/bitset` / `ver112/bitset`（基于 1.1.1 `b232d8dd` 新建独立 worktree） |
| 参考 | vendored GCC 6.4 `third_party/gcc-6.4/include/c++/6/bitset`；本机 `std::bitset`（`-std=c++14`）作为 C++14 语义对照 |
| 审计维度 | bitset/reference 的左值/右值/xvalue 调用、变异成员返回 `bitset&`、`operator[]` 返回代理的 ref/生命期边界、隐式特殊成员的左右值绑定、字符串源与流/哈希的左右值绑定 |
| 结论 | **P0 = 0**（C++14 bitset 公开面本身**没有 ref-qualified 成员**；cxx14 的全部左右值调用形式、代理返回/绑定与 std/C++14 三档逐行一致；禁止形态与 std 同档拒绝）；P1/B = 2 项（C++98 语言级：右值引用/xvalue 调用与隐式 move 不可表达，登记 1.1.4）；P2 = 1 项（ref 专项测试缺口→本轮补 12 TEST） |
| 测试 | 新增 `tests/unit/bitset/ref_test.cpp`（11 TEST，纯 C++98、黑盒、GLOB 自动注册） |
| 源码改动 | **无**（ref-qualifier/右值引用在 C++98 不可表达，按《接口属性审查范围》§4 登记 B；无 P0 可修） |
| 结果 | bitset 单元 **9/9 PASS**；全量 ctest **268/268 PASS**；属性探针 **35/35 PASS**；负向 3/3 PASS；测试纯净度 R1–R8 PASS；契约对账 5/5 PASS；include 粒度 PASS；license bad=0 |

## 1. 审计口径

- **P0**：C++14 合法且可用 C++98 表达的 ref 行为在 cxx14 不可用/语义错误（右值对象错误命中非 ref 语义、const 左值/右值边界错误、返回引用/代理属性丢失、ref 限定被忽略）。
- **P1 / B**：C++98 无 ref-qualifier / 右值引用；C++14 的 `&&` 绑定与 xvalue 调用、隐式 move 构造/赋值不可精确表达 → 按《接口属性审查范围》§4 登记 B。
- **P2**：测试/契约/文档缺口。

**bitset 模块的 ref 实体全景**（C++14 公开面）：

| 实体 | C++14 属性 | cxx14 现状 | 判定 |
|---|---|---|---|
| `bitset` 全部成员函数（观察者/变异/转换/流） | **无 ref-qualifier**（`const` 或不带 cv；GCC 6.4 `bitset` 无 `&`/`&&` 成员） | 同样无 ref-qualifier（C++98 不可表达，也无需） | A（N/A） |
| `bitset::reference` 全部成员（`operator=(bool)`/`operator=(const reference&)`/`operator~`/`operator bool`/`flip`） | **无 ref-qualifier** | 同样无 | A（N/A） |
| 变异成员返回 | `bitset&`（`set/reset/flip/&=/\|=/\^=/<<=/>>=`） | `bitset&` | A |
| `operator[]` 返回 | 非 const 返回 `reference` **按值**；const 返回 `bool` **按值** | 一致 | A |
| `operator~`/成员移位返回 | `bitset` 按值 | 一致 | A |
| `reference` 的 `operator=`/`flip` 返回 | `reference&`（`*this`） | 一致 | A |
| C++14 **隐式 move** 构造/赋值（bitset 无用户声明特殊成员） | 右值构造/赋值走移动 | C++98 目标档退化为拷贝（无移动语义） | P1/B（1.1.4） |
| 显式 `&&`-qualified 成员 | 无（C++14 bitset 不提供） | 无 | N/A |

C++98 对照策略：`&`/`&&` 成员不可表达 → 登记 B（§4）；其余左右值调用用三档探针对拍
（cxx14/C++98、cxx14/C++14、std/C++14）。

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | 未发现「C++14 合法左右值调用在 cxx14 不可用/语义错误」：C++14 bitset 无 ref-qualified 成员，全部左右值调用、代理返回与绑定、禁止形态均与 std 一致 |
| P1/B | 2 | ① C++14 档右值引用绑定（`reference&&`、`bitset&&`/`std::move` 的 xvalue 变异调用）在 **C++98 目标档不可表达**（语言级，C++98 无右值引用）；② C++14 隐式 move 构造/赋值在 C++98 目标档退化为拷贝（移动语义族，登记 1.1.4） |
| P2 | 1 | ref/左右值/代理专项测试缺口 → 本轮补 `ref_test.cpp`（11 TEST） |
| B 边界（保持） | 2 行 | `bitset(unsigned long long)` #3、`to_ullong()` #29 的 `detail::uint64_t` 载体（与 1.1.1 一致，未改） |

## 3. 左右值调用矩阵（P0 专项）

> 探针：`/home/wpx/桌面/tmp/cxx14-112-probes/bitset/cases/ref_matrix.cpp`，三档编译运行，
> cxx14/C++98 与 std/C++14 **逐行 diff 一致**，cxx14 C++98/C++14 两档逐行一致。
> `RefTest` 列 = 新增 `tests/unit/bitset/ref_test.cpp` 用例。

### 3.1 bitset 对象（左值 / 右值 / const）

| # | 场景 | C++14 | cxx14 现状 | 判定 | 证据 |
|---|---|---|---|---|---|
| 1 | 左值对象：变异成员链（`set/flip/reset/set(pos)/reset(pos)`）返回 `*this` 引用 | `bitset&` | 一致（地址等于原对象） | A | `RefTest.LvalueMutatorChainsAndReturnRefs` |
| 2 | 左值对象：复合赋值链（`&=`/`\|=`/`\^=`/`<<=`/`>>=`）返回 `bitset&` | 一致 | 一致 | A | 同上 |
| 3 | 右值对象：观察者（size/count/all/any/none/test/to_ulong/to_ullong/to_string/`operator[]`） | 成员无 ref-qualifier → 右值可调用 | 一致 | A | `RefTest.RvalueObjectObserverAndMutatorCalls` |
| 4 | 右值对象：变异成员（`flip()/set()/reset()/set(pos)`）在完整表达式内链式使用 | 一致 | 一致 | A | 同上 |
| 5 | 右值对象：`operator~` / 成员移位返回新值 | 一致 | 一致 | A | 同上 |
| 6 | const 左值/const 右值：`operator[]` 返回 bool、观察者可用；变异成员被拒 | 一致 | 一致 | A | `RefTest.ConstObjectAndConstTemporaryObservers`；探针 `neg_const_*` |
| 7 | 拷贝构造/拷贝赋值的右值源（`bitset b2(bitset<8>(...)); b = bitset<8>(...);`） | 隐式 const& 绑定 | 一致 | A | `RefTest.CopyAssignAndCompareRvalue` |
| 8 | 比较运算符：左值/右值混合 | 一致 | 一致 | A | 同上 |
| 9 | 流输出 `operator<<` 接受右值 bitset；流输入 `operator>>` 仅接受非 const 左值 | 一致 | 一致（右值输入被拒） | A | `RefTest.StreamAndHashRvalue`；探针 `neg_stream_input_rvalue` |
| 10 | `hash<bitset>` 接受右值/const bitset，const hash 对象可调用 | 一致 | 一致 | A | `RefTest.StreamAndHashRvalue` |
| 11 | 字符串源：`std::string` 左值/const 左值/右值、`const char*`、N=0 | `const basic_string&`/`const charT*` | 一致 | A | `RefTest.StringSourceValueCategories` |
| 12 | N=0 右值对象全 API（size/count/all/none/flip/set/reset/to_ulong/to_string） | 一致 | 一致 | A | `RefTest.ZeroWidthRvalueCalls` |

### 3.2 `reference` 代理边界

| # | 场景 | C++14 | cxx14 现状 | 判定 | 证据 |
|---|---|---|---|---|---|
| 13 | `operator[]` 返回 `reference` **prvalue**；`operator=(bool)`/`operator=(const reference&)` 返回 `reference&` 支持链式（`b[0]=b[1]=true`、`(b[0]=true)=false`） | 一致 | 一致 | A | `RefTest.SubscriptProxyPrvalueAndChain` |
| 14 | prvalue 代理的 `flip()` 链（`(b[2].flip()).flip()`） | 成员无 ref-qualifier → prvalue 可调用、返回 `reference&` 到临时代理（完整表达式内有效） | 一致 | A | 同上 |
| 15 | prvalue 代理绑定到 `const reference&`（生命期延长，可重复读取；底层位变化可观察） | 一致 | 一致 | A | `RefTest.ProxyConstReferenceLifetime` |
| 16 | 代理之间赋值（位值拷贝、不共享/不重绑定；源位变化不影响目标） | 一致 | 一致 | A | `RefTest.ProxyAssignFromProxy` |
| 17 | 右值 bitset 的 `operator[]` 返回代理（仅完整表达式内使用）；右值 bitset 代理值赋给左值代理 | 一致 | 一致 | A | `RefTest.ProxyFromRvalueBitset` |
| 18 | 代理的 `operator bool() const` / `operator~() const` 在任何值类别上可用 | 一致 | 一致 | A | `RefTest.SubscriptProxyPrvalueAndChain` |
| 19 | C++14 档：`reference&& r = b[0];`、`const reference&&` 绑定 prvalue 代理 | 合法 | C++14 档合法；C++98 档不可表达（B） | A（C++14 档）/B（C++98 语言级） | 探针 `pos_c14_proxy_rvalue_ref`（c98 FAIL / c14、std PASS） |

## 4. 否定形态（C++14 禁止且 cxx14 同档拒绝）

> 同一 `.cpp` 以 `USE_STD` 宏切换 `cxx14::bitset` / `std::bitset`，两侧均须编译失败；
> 8 个否定用例 × 3 档 = 24 项全部按预期 FAIL（探针 `logs/`）。

| # | 被拒用法 | std/C++14 | cxx14/C++98 | cxx14/C++14 档 | 证据 |
|---|---|---|---|---|---|
| 20 | const bitset 调用变异成员（flip/set/reset/移位复合赋值） | 拒绝 | 拒绝 | 拒绝 | `neg_const_bitset_mutators` |
| 21 | const 右值 bitset 调用变异成员 | 拒绝 | 拒绝 | 拒绝 | `neg_const_rvalue_mutators` |
| 22 | `operator>>` 提取到右值 bitset（需非 const 左值） | 拒绝 | 拒绝 | 拒绝 | `neg_stream_input_rvalue` |
| 23 | `volatile bitset` 只读调用（C++14 bitset 无 volatile 成员） | 拒绝 | 拒绝 | 拒绝 | `neg_volatile_bitset_read` |
| 24 | `volatile bitset` 变异调用 | 拒绝 | 拒绝 | 拒绝 | `neg_volatile_bitset_write` |
| 25 | const `reference` 代理赋值 | 拒绝 | 拒绝 | 拒绝 | `neg_const_reference_write` |
| 26 | const `reference` 代理 `flip()` | 拒绝 | 拒绝 | 拒绝 | `neg_const_reference_flip` |
| 27 | const bitset 的 `operator[]`（bool）构造可写 `reference` | 拒绝 | 拒绝 | 拒绝 | `neg_const_bitset_to_reference` |

## 5. P1/B 登记（C++98 语言级，本轮不改源码）

| # | 差异 | C++14 | cxx14 目标档（C++98） | 处置 | 证据 |
|---|---|---|---|---|---|
| P1-1 | 右值引用绑定 / xvalue 调用 | `bitset&&`、`reference&&`、`std::move(bitset).flip()` 等合法（C++14 档实测 std/cxx14 均接受） | C++98 无右值引用语法，用户代码不可书写；库接口本身无 `&&` 成员，故无「C++14 合法调用被库拒绝」的实体 | 登记 **B**（《接口属性审查范围》§4：`&`/`&&` 不可表达）；C++14 语言档探针为 A | 探针 `pos_c14_xvalue_mutators`、`pos_c14_proxy_rvalue_ref`（c98 FAIL / c14、std PASS）；矩阵 §7 |
| P1-2 | 隐式 move 构造/赋值 | bitset 无用户声明特殊成员 → 右值构造/赋值走移动 | C++98 目标档为拷贝（无移动语义；语义可观察差异仅性能/源对象状态，bitset 为值语义 POD 数组，拷走等价） | 登记 **B**（移动语义族，1.1.4 轮统一处置） | 矩阵 §7 `std::move` 路径（c14 档通过）；C++98 档不可表达 |

## 6. P2（本轮处置）

| # | 项 | 处置 |
|---|---|---|
| P2-1 | ref/左右值/代理专项测试缺口：1.1.1 测试覆盖 const 对象/代理语义，但未系统覆盖左值/右值对象调用、prvalue 代理链与生命期、`operator[]` 返回值类别、右值源拷贝/赋值/流/哈希 | **本轮修复**：新增 `tests/unit/bitset/ref_test.cpp`（11 TEST） |
| P2-2 | 契约 `docs/test-contract/bitset.md` 无 ref-qualifier 相关行（C++14 bitset 本身无 ref-qualified 成员），本轮无接口变化 | 不需要更新契约/API 文档 |

## 7. P0 判定依据

- C++14 `std::bitset` 公开面**不存在 ref-qualified 成员函数**（GCC 6.4 `bitset` 全文无 `&`/`&&` 限定成员），因此 ref 轮对本模块的可表达检查面是：
  1. **对象值类别**：同一成员在左值/右值/xvalue 上均可调用（无 ref 限定）——cxx14 与 std 三档一致（§3.1 #1–#12）；
  2. **返回引用/代理**：变异成员返回 `bitset&`、`operator[]` 返回 `reference`/`bool` 按值、代理赋值/flip 返回 `reference&`——cxx14 与 std 一致（§3.1/#3.2）；
  3. **禁止形态**：const 对象/const 代理/volatile/右值流提取——cxx14 与 std 同档拒绝（§4）；
  4. 代理 prvalue 的生命期/链式边界（`const reference&` 延长、`(b[0].flip()).flip()`、右值 bitset 代理）——与 std 一致（§3.2）。
- C++14 的 `&&` 仅出现在**语言级右值引用绑定/隐式 move**，C++98 不可表达 → 按 §4 登记 B（§5），非库缺陷。
- **结论：P0 = 0；无需修改 `include/cxx14/bitset/**`。**

## 8. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/bitset/ref_test.cpp` | 新增 | ref/左右值/代理边界专项测试（11 TEST，纯 C++98，GLOB 自动注册，无 CMake 改动） |
| `docs/验证/1.1.2/bitset.md` | 新增 | 本报告 |

`include/cxx14/bitset/**` **无源码改动**（ref 族 P0 = 0）。

## 9. 验证记录（串行执行）

构建与测试（`/home/wpx/桌面/tmp/cxx14-112-build-bitset`，g++ 15.2.0，Release，`-j4`）：

```text
cmake -S cxx14-112-worktrees/bitset -B cxx14-112-build-bitset -DCMAKE_BUILD_TYPE=Release  # OK
cmake --build cxx14-112-build-bitset -j4                                                  # OK
ctest -j4 -R bitset --output-on-failure                                                   # 9/9 PASS
ctest -j4                                                                                 # 268/268 PASS
```

门禁（worktree 根，只读检查）：

| 门禁 | 结果 |
|---|---|
| `python3 tools/test_purity.py --repo . --gate` | **PASS**（R1–R8 违规 0；新增 TU 仅聚合头、无平台/标准分支、无恒真断言） |
| `python3 tools/check_test_includes.py --repo .` | **PASS**（890 条 cxx14 include / 21 头，0 细头/detail） |
| `python3 tools/check_contract_refs.py --repo . --module bitset` | **PASS**（契约行/标记对上；新增 TEST 带 `// CONTRACT:` 标记） |
| `python3 tools/run_negative_tests.py --repo . --module bitset --jobs 2` | **3/3 PASS**（既有 explicit char\*、reference 默认构造、operator= char\*） |
| `python3 tools/check_license_headers.py --repo .` | **PASS**（781 文件，bad=0） |

属性探针（`/home/wpx/桌面/tmp/cxx14-112-probes/bitset/`）：

```text
bash run_probes.sh   # SUMMARY fail=0（35/35 PASS；日志在 logs/）
```

探针要点：

- `ref_matrix.cpp` 三档编译运行，cxx14/C++98 与 std/C++14 **逐行一致**、cxx14 两档逐行一致；
- 10 个正/负向编译用例 × 3 档 = 30 项，覆盖 const/volatile 否定形态与 C++14 档
  右值引用绑定，全部按期望 PASS/FAIL。

## 10. 复现

```bash
# 构建与测试（桌面 tmp，串行 -j4）
cd /home/wpx/桌面/tmp
cmake -S cxx14-112-worktrees/bitset -B cxx14-112-build-bitset -DCMAKE_BUILD_TYPE=Release
cmake --build cxx14-112-build-bitset -j4
ctest --test-dir cxx14-112-build-bitset -j4 -R bitset --output-on-failure
ctest --test-dir cxx14-112-build-bitset -j4

# 属性探针（左右值/代理矩阵三档 + 否定/C++14 档编译矩阵）
cd /home/wpx/桌面/tmp/cxx14-112-probes/bitset
bash run_probes.sh
```

## 11. 后续（写范围外）

1. **1.1.4（explicit/move-only/移动语义轮）**：bitset 的隐式 move 构造/赋值
   （§5-P1-2）随移动语义族统一登记/处置。
2. 本版无接口签名变化，无需重生成 `docs/API分析/api-surface/`。
3. 契约 `docs/test-contract/bitset.md` 无 ref 行，无需变更。
