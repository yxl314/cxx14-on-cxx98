# algorithm 模块 1.1.2 第一轮属性验证（ref 限定 / 左右值绑定）

| 项 | 内容 |
|---|---|
| 版本 | **1.1.2 第一轮**（属性族：ref 限定 `&`/`&&`、左值/右值调用边界） |
| 模块 | `algorithm`（`include/cxx14/algorithm/**`、`tests/unit/algorithm/**`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-112-worktrees/algo-bitset` / `ver112/algo-bitset` |
| 基线 | 1.1.1（`b232d8dd`，`ver111/integration` 合入后） |
| 参考 | vendored GCC 6.4 C++14 `<algorithm>/<numeric>`（`third_party/gcc-6.4/include/c++/6/bits/stl_algo.h`、`bits/stl_algobase.h`、`bits/stl_numeric.h`、`bits/algorithmfwd.h`）；本机 `-std=c++14` std 对照 |
| 审计维度 | 算法参数（迭代器/值/比较器/谓词/生成器/引擎）左值右值绑定、返回引用/按值绑定、比较器 const/ref-qualified 调用、ref 限定成员（本模块公开面无成员函数） |
| 结论 | **P0 = 0**（全部 C++14 可表达的 ref 绑定与 GCC 6.4/std 一致）；P1/B = 3 项（`shuffle` 的 `URBG&&` 右值引擎、`for_each`/`generate` 的 move-only 右值可调用体、`random_shuffle` 的 `_Generator&&` D 类）；P2 = 2 项（ref 专项测试缺口→本轮补；契约 #46 措辞与 API 文档同步） |
| 测试 | 新增 `tests/unit/algorithm/ref_binding_test.cpp`（12 TEST，纯 C++98、黑盒、GLOB 自动注册） |
| 源码改动 | **无**（`&&`/转发引用在 C++98 不可表达，按《接口属性审查范围》§4 登记 B，不做伪修复；无 P0 可修） |
| 结果 | algorithm 单元 **19/19 PASS**；全量 ctest **268/268 PASS**；属性探针 **44/44 PASS**；负向 11/11 PASS；测试纯净度 R1–R8 PASS；契约对账 5/5 PASS；include 粒度 PASS；license bad=0 |

## 1. 审计口径

- **P0**：C++14 合法且可用 C++98 表达的 ref 绑定/重载在 cxx14 不可用、或可编译但绑定语义错误（右值对象错误命中非 ref 语义、const 左值/右值边界错误、返回引用属性丢失）。
- **P1 / B**：C++98 无 ref-qualifier / 转发引用 / 移动语义，C++14 的 `&&` 形参与右值绑定不可精确表达 → 按《接口属性审查范围》§4「`&`/`&&` ref 限定：不可表达 → 登记 B；验证左/右值调用边界」登记。
- **P2**：测试/契约/文档缺口。

**算法模块的 ref 实体全景**（C++14 公开面）：

| 实体 | C++14 属性 | cxx14 现状 | 判定 |
|---|---|---|---|
| 迭代器参数（全部算法） | 按值（右值/左值均可传递） | 按值，一致 | A |
| 值参数（find/count/remove/replace/fill/…） | `const T&` 或按值 | 一致（左值/const 左值/右值均绑定） | A |
| 比较器/谓词/生成器参数 | 按值（`_Compare`/`_Predicate`/`_Generator`） | 按值，一致（右值/const 左值/函数指针均可） | A |
| `shuffle` 引擎参数 | **`URBG&&`**（右值可绑定；gcc6.4 `stl_algo.h:3720`、`algorithmfwd.h:554`） | `_UniformRandomNumberGenerator&`（仅非 const 左值） | **P1/B** |
| `random_shuffle` 生成器参数 | **`_Generator&&`**（`algorithmfwd.h:734`） | D 类不提供（C++14 弃用） | D |
| `min`/`max` 返回 | `const T&` | `const T&`（1.1.1 已对齐） | A |
| `minmax` 返回 | `pair<const T&, const T&>` | `pair<const T&, const T&>`（1.1.1 P0 修复） | A |
| 其余算法返回 | 按值（迭代器/数值/函数对象） | 一致 | A |
| ref-qualified **成员函数** | `<algorithm>/<numeric>` 无公开类成员函数；`_Temporary_buffer` 为内部实现名（GCC 同形），非公开契约 | 无公开成员函数 | N/A |

C++98 对照策略：`&`/`&&` 形参不可表达 → 登记 B（§4）；其余 ref 绑定用三档探针对拍
（cxx14/C++98、cxx14/C++14、std/C++14）。

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | 未发现「C++14 可表达的 ref 绑定在 cxx14 不可用/绑定错误」：参数左右值、返回引用、比较器/谓词/生成器值类别、C++14 档 ref-qualified 可调用体（`&`/`const&` 接受、`&&` 拒绝）全部与 std 一致 |
| P1/B | 3 | ① `shuffle` 引擎 `URBG&&`：右值引擎（C++14 合法）cxx14 拒绝；② `for_each`/`generate` 的 move-only 右值可调用体：C++14 合法、C++98 目标档拒绝（移动语义族，登记 1.1.4）；③ `random_shuffle` 的 `_Generator&&` 按 D 类不提供 |
| P2 | 2 | ① ref/左右值绑定专项测试缺口 → 本轮补 12 TEST；② 契约 #46 的 B 边界措辞与 API 文档同步（见 §8） |
| B 边界（保持） | 既有 | `algorithm-shuffle`（引擎接口 `gen(n)` + 非转发引用）、`algorithm-move-tag`（1.1.1 既有登记）**不变** |

## 3. 左/右值绑定矩阵（P0 专项）

> 探针：`/home/wpx/桌面/tmp/cxx14-112-probes/algorithm/cases/ref_matrix.cpp`，三档编译运行，
> cxx14/C++98 与 std/C++14 **逐行 diff 一致**，cxx14 C++98/C++14 两档逐行一致。
> `RefTest` 列 = 新增 `tests/unit/algorithm/ref_binding_test.cpp` 用例。

### 3.1 参数值类别

| # | 场景 | C++14 | cxx14 现状 | 判定 | 证据 |
|---|---|---|---|---|---|
| 1 | 值参数：左值实参（`find(v,n,needle)`） | `const T&` 绑定 | 一致 | A | `RefTest.ValueArgumentValueCategories` |
| 2 | 值参数：const 左值实参 | 一致 | 一致 | A | 同上 |
| 3 | 值参数：右值实参（`find(..., 9)`、`fill(..., 0)`、`count(..., 1)`） | 绑定 const&/按值 | 一致 | A | 同上 |
| 4 | 迭代器：右值表达式（`v.begin()`）、左值变量、const 限定迭代器对象 | 按值传参 | 一致 | A | `RefTest.IteratorValueCategories` |
| 5 | `const_iterator` 源（本库容器 + 宿主 std 容器） | 按值 | 一致 | A | 同上；矩阵 |
| 6 | 输出迭代器为右值临时（`std::back_inserter`） | 按值 | 一致 | A | 同上 |
| 7 | 比较器：左值、const 左值、右值、非 const `operator()`、函数指针 | 按值形参 | 全部一致 | A | `RefTest.ComparatorValueCategories` |
| 8 | 谓词：左值、const 左值、右值、函数指针 | 按值形参 | 全部一致 | A | `RefTest.PredicateValueCategories` |
| 9 | 生成器：右值（`generate(values, values+4, counting_generator())`） | 按值形参 | 一致 | A | `RefTest.GenerateGeneratorValueCategories` |
| 10 | 数值算法初值/二元运算：左值、const 左值、右值、函数对象 | 按值 | 一致 | A | `RefTest.NumericParameterValueCategories` |
| 11 | C++14 档 ref-qualified 可调用体：`operator() &` / `operator() const &`（以右值传入） | 算法内部按左值调用 → 接受 | cxx14 同样按左值调用 → 接受 | A | 矩阵（`-std=c++14` 档）；探针 `pos_refq_comparator_lvalue/pos_refq_predicate_lvalue` |
| 12 | C++14 档 ref-qualified 可调用体：`operator() &&`（以右值传入） | 拒绝（内部按左值调用） | 同档拒绝 | A | 探针 `neg_refq_comparator_rvalue/neg_refq_predicate_rvalue` |

### 3.2 返回绑定

| # | 场景 | C++14 | cxx14 现状 | 判定 | 证据 |
|---|---|---|---|---|---|
| 13 | `min`/`max` 返回 `const T&`：const 引用绑定到实参本身（左值/const 左值实参） | `&min(a,b)==&a` 等 | 一致 | A | `RefTest.MinMaxReturnReferenceBinding`；探针 `pos_min_return_const_ref` |
| 14 | `min`/`max` 结果绑定**非 const 引用** | 非法（返回 const T&） | 同档非法 | A（否定） | 探针 `neg_min_return_nonconst_ref`（std/cxx14 均失败） |
| 15 | C++14 档 `min`/`max` 结果绑定 **`T&&`** | 非法（const 左值不可绑 T&&） | 同档非法 | A（否定） | 探针 `neg_min_return_rvalue_ref`（std/cxx14 均失败） |
| 16 | `minmax` 返回 `pair<const T&,const T&>`：左值实参引用身份 | `&p.first==&a` | 一致（1.1.1 修复后） | A | `RefTest.MinMaxValueCategoryMix` |
| 17 | `minmax` 右值实参：返回引用指向临时（C++14 悬垂边界） | 合法但仅限完整表达式内使用 | 一致 | A（B 语义边界同 std） | 同上；矩阵 |
| 18 | 按值返回（迭代器/数值/函数对象）绑定 const 引用/直接比较解引用 | 合法 | 一致 | A | `RefTest.AlgorithmReturnValueBinding` |
| 19 | `for_each` 返回 `Function` 按值：左值 functor 原对象不被调用、返回副本携带状态；右值/const 左值 functor 同理 | 一致 | 一致 | A | `RefTest.ForEachFunctorValueCategories` |

### 3.3 其他 ref 相关调用边界

| # | 场景 | C++14 | cxx14 现状 | 判定 | 证据 |
|---|---|---|---|---|---|
| 20 | `iter_swap`/`swap_ranges` 传右值迭代器表达式 | 按值 | 一致 | A | `RefTest.IterSwapValueCategories` |
| 21 | `swap`（`T&,T&`）传右值 | 非法（无 `T&&` 重载） | 同档非法 | A（否定） | C++14 标准 `std::swap` 仅左值；算法聚合头不额外提供 |
| 22 | `min/max/minmax` 以右值比较器调用 | 按值形参 | 一致 | A | `RefTest.MinMaxReturnReferenceBinding`/`MinMaxValueCategoryMix` |

## 4. `shuffle` 引擎 ref 边界（P1/B 详情）

C++14：`shuffle(_RAIter,_RAIter,_UGenerator&&)`（GCC 6.4 `stl_algo.h:3720`、`algorithmfwd.h:554`），
`URBG&&` 为转发引用 → **右值引擎可绑定**（临时对象状态调用后销毁，不可观察）。
cxx14：`shuffle(..., _UniformRandomNumberGenerator& __g)`（B 类载体，引擎接口为 `gen(n)`）→
**右值引擎不可绑定**（C++98 无右值引用/转发引用）。

| 场景 | std/C++14 | cxx14/C++98 | cxx14/C++14 档 | 判定 | 证据 |
|---|---|---|---|---|---|
| 非 const 左值引擎（状态就地推进） | 接受 | 接受 | 接受 | A | `RefTest.ShuffleEngineLvalueBinding`；`pos_shuffle_lvalue_engine`（三档 PASS） |
| const 左值引擎 + `operator() const` 可调用 | 接受 | 接受（模板推导吸收 const） | 接受 | A | `pos_shuffle_const_engine`；矩阵 |
| const 左值引擎 + 非 const `operator()` | 拒绝 | 拒绝 | 拒绝 | A（否定） | `neg_shuffle_const_engine_nonconst_op`（三档 FAIL） |
| **右值引擎** | **接受** | **拒绝** | **拒绝** | **P1/B** | `neg_shuffle_rvalue_engine`（std PASS；cxx14 两档 FAIL） |

- 该边界与 1.1.0/1.1.1 已登记的 `algorithm-shuffle` B 行**同一实体**（C++98 无转发引用），
  本轮由探针固化「左值/const 左值/右值」三态矩阵；既有负向用例
  `tests/negative/algorithm/neg_algorithm_shuffle_temporary_engine.cpp` 继续锁定右值拒绝。
- 若后续引入 tag 载体近似（复制局部引擎驱动临时实参），会与既有负向用例/契约 #46 冲突，
  需契约轮统一决策；本轮按 §4「不可表达 → 登记 B」处理，不做伪修复。

## 5. move-only 右值可调用体（P1/B，登记 1.1.4 移动语义族）

C++14 对 `for_each`（[alg.foreach]）与 `generate` 的可调用体要求 **MoveConstructible**，
右值 move-only 可调用体合法；cxx14 按值形参在 **C++98 目标档**需要拷贝构造 → 拒绝。
C++98 无移动语义（库以 `tag<T>` 显式载体近似），属移动语义族边界，按 1.1.4（explicit/move-only）轮处置。

| 场景 | std/C++14 | cxx14/C++98 | cxx14/C++14 档 | 判定 | 证据 |
|---|---|---|---|---|---|
| `for_each(..., move_only_functor())`（MoveConstructible） | 接受 | **拒绝** | 接受（语言档提供移动） | P1/B（1.1.4） | `neg_for_each_moveonly_functor`（std PASS / c98 FAIL / c14 PASS） |
| `generate(..., move_only_generator())` | 接受 | **拒绝** | 接受 | P1/B（1.1.4） | `neg_generate_moveonly_generator`（同上） |
| `sort(..., move_only_compare())` | 拒绝（Compare 需可拷贝） | 拒绝 | 拒绝 | A（否定，非合法 C++14 用法） | 已由 std 侧实测确认 |

## 6. P2（本轮处置 / 复核）

| # | 项 | 处置 |
|---|---|---|
| P2-1 | 左右值/ref 绑定专项测试缺口：1.1.1 的 algorithm 测试覆盖行为语义，但未系统覆盖参数值类别、返回引用绑定、比较器/生成器右值、引擎左值状态推进 | **本轮修复**：新增 `tests/unit/algorithm/ref_binding_test.cpp`（12 TEST） |
| P2-2 | 契约 `docs/test-contract/algorithm.md` #46 的 B 描述（「临时/const 引擎不可绑定」）与实际不完全一致：const 左值引擎**可绑定**（模板推导吸收 const，需 `operator() const`），仅**临时（右值）**引擎不可绑定；#46 未区分三态 | 本轮复核并登记（契约/文档在写范围外，交由契约轮统一订正）；探针三态矩阵见 §4 |
| P2-3 | `docs/API分析/api-surface/` 中 algorithm 的 `shuffle` 签名（`URNG&`）与参考 `URBG&&` 差异已在库外文档登记（1.1.0 起 B 行），本轮无签名变化 | 不需要重生成（源码零改动） |

## 7. P0 判定依据

- C++14 `<algorithm>/<numeric>` 公开面中可被 C++98 表达的 ref 实体只有 **带引用形参/返回值的普通函数模板**：
  - 形参：迭代器按值、值参数 `const T&`/按值、比较器/谓词/生成器按值 —— cxx14 全部按值/const& 一致，
    左值/const 左值/右值实参全部可绑定（§3.1 #1–#10）；
  - 返回：`min`/`max` 为 `const T&`（身份保留）、`minmax` 为 `pair<const T&,const T&>`（1.1.1 修复）、
    其余按值（§3.2 #13–#19）；
  - 成员函数 ref-qualifier：算法模块无公开类成员函数 → N/A（§1）。
- C++14 档 ref-qualified 可调用体（`&`/`const&` 接受、`&&` 拒绝）与 std 逐项一致（§3.1 #11–#12）。
- `&&` 形参（`URBG&&`、`random_shuffle` 的 `_Generator&&`）在 C++98 **不可表达**，按《接口属性审查范围》§4
  登记 B（§4/§5）；move-only 右值可调用体归移动语义族（1.1.4）。
- **结论：P0 = 0；无需修改 `include/cxx14/algorithm/**`。** 不做与 C++14 语义无对应关系的伪修复。

## 8. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/algorithm/ref_binding_test.cpp` | 新增 | ref/左右值绑定属性专项测试（12 TEST，纯 C++98，GLOB 自动注册，无 CMake 改动） |
| `docs/验证/1.1.2/algorithm.md` | 新增 | 本报告 |

`include/cxx14/algorithm/**` **无源码改动**（ref 族 P0 = 0）。

## 9. 验证记录（串行执行）

构建与测试（`/home/wpx/桌面/tmp/cxx14-112-build-algo`，g++ 15.2.0，Release，`-j4`）：

```text
cmake -S cxx14-112-worktrees/algo-bitset -B cxx14-112-build-algo -DCMAKE_BUILD_TYPE=Release  # OK（包版本 1.1.1）
cmake --build cxx14-112-build-algo -j4                                                      # OK
ctest -j4 -R algorithm --output-on-failure                                                  # 19/19 PASS
ctest -j4                                                                                   # 268/268 PASS
```

门禁（worktree 根，只读检查）：

| 门禁 | 结果 |
|---|---|
| `python3 tools/test_purity.py --repo . --gate` | **PASS**（R1–R8 违规 0；新增 TU 仅聚合头、无平台/标准分支、无恒真断言） |
| `python3 tools/check_test_includes.py --repo .` | **PASS**（890 条 cxx14 include / 21 头，0 细头/detail） |
| `python3 tools/check_contract_refs.py --repo . --module algorithm` | **PASS**（契约行/标记对上；新增 TEST 带 `// CONTRACT:` 标记） |
| `python3 tools/run_negative_tests.py --repo . --module algorithm --jobs 2` | **11/11 PASS**（含既有 `neg_algorithm_shuffle_temporary_engine` 右值引擎拒绝） |
| `python3 tools/check_license_headers.py --repo .` | **PASS**（781 文件，bad=0） |

属性探针（`/home/wpx/桌面/tmp/cxx14-112-probes/algorithm/`）：

```text
bash run_probes.sh   # SUMMARY fail=0（44/44 PASS；日志在 logs/）
```

探针要点：

- `ref_matrix.cpp` 三档编译运行，cxx14/C++98 与 std/C++14 **逐行一致**、cxx14 两档逐行一致；
- 13 个正/负向编译用例 × 3 档 = 39 项，覆盖引擎三态、min/max 返回绑定、
  ref-qualified 可调用体、move-only 右值可调用体，全部按期望 PASS/FAIL。

## 10. 复现

```bash
# 构建与测试（桌面 tmp，串行 -j4）
cd /home/wpx/桌面/tmp
cmake -S cxx14-112-worktrees/algo-bitset -B cxx14-112-build-algo -DCMAKE_BUILD_TYPE=Release
cmake --build cxx14-112-build-algo -j4
ctest --test-dir cxx14-112-build-algo -j4 -R algorithm --output-on-failure
ctest --test-dir cxx14-112-build-algo -j4

# 属性探针（左右值矩阵三档 + 负向编译矩阵）
cd /home/wpx/桌面/tmp/cxx14-112-probes/algorithm
bash run_probes.sh
```

## 11. 后续（写范围外）

1. **契约轮**：`docs/test-contract/algorithm.md` #46 的 B 描述按 §6-P2-2 订正为
   「非 const 左值引擎 = 引用语义；临时（右值）引擎不可绑定；const 可调用引擎 const 左值可绑定」。
2. **1.1.4（explicit/move-only 轮）**：`for_each`/`generate` 的 move-only 右值可调用体
   （§5）随 tag 载体/移动语义统一处置。
3. 本版无接口签名变化，无需重生成 `docs/API分析/api-surface/`。
