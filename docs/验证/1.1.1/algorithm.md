# algorithm 模块 1.1.1 第一轮属性验证（const / volatile / mutable）

| 项 | 内容 |
|---|---|
| 版本 | **1.1.1 第一轮**（属性族：const-volatile-mutable） |
| 模块 | `algorithm`（`include/cxx14/algorithm/**`、`tests/unit/algorithm/**`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-111-worktrees/algo-bitset` / `ver111/algo-bitset` |
| 基线 | 1.1.0（`11c465f3`） |
| 日期 | 2026-12-18 |
| 构建目录 | `/home/wpx/桌面/tmp/cxx14-111-build-algo`（g++ 15.2.0，Release，`-j4`，串行命令） |
| 结论 | **P0 修复 1 项**（`minmax` 返回值 const/引用属性）；新增 14 个回归 TEST；algorithm 18/18、全量 ctest **248/248 PASS**；属性探针 15/15 PASS |
| 提交 | 本 worktree 内 `feat(1.1.1/algorithm): ...`（分支 `ver111/algo-bitset`，未 push） |

---

## 1. 范围、口径与判级

范围（task-28）：`algorithm` 模块公开面的 **const / volatile / mutable** 属性、
**const 迭代器 / const 对象可用性**、**比较器/谓词的 const 调用**；修复 P0 并补测试。
判级沿用《接口属性审查范围》§3/§5：

- **P0**：C++14 明确禁止但 cxx14 可调用/可隐式转换；C++14 要求 const 可用但 cxx14 不可用；
  move-only 变成可拷贝；trait 与声明矛盾；`= delete` 失效。
- **P1**：C++98 不可精确表达但已有近似且行为一致；缺 `noexcept`/`constexpr`/ref 限定等属性。
- **P2**：测试/契约/文档缺口，或仅影响诊断信息/警告。
- **B/C 边界**：C++98 无法诚实模拟且不提供，保留负向测试，不伪造。

约束遵守：只改 `include/cxx14/algorithm/**`、`tests/unit/algorithm/**`、本文件；
未改其他模块、未改 `docs/test-contract/**` 与 `docs/API分析/**`（相关跟进见 §8）；
未 push；构建与探针全部在桌面 `tmp/` 下。

---

## 2. 修改清单

| 文件 | 类型 | 内容 |
|---|---|---|
| `include/cxx14/algorithm/algorithm.hpp` | **P0 修复** | `minmax(a,b)` / `minmax(a,b,comp)` 返回类型 `pair<_Tp,_Tp>` → **`pair<const _Tp&, const _Tp&>`**（C++14 std 语义）；更正「C++98 pair 不能承载引用成员」的错误注释 |
| `tests/unit/algorithm/minmax_permutation_test.cpp` | 测试 | +2 TEST：`MinMaxReturnsReferencePair`（身份/并列/比较器）、`MinMaxAcceptsConstNonCopyableValues`（const 非可拷贝）；修正旧按值语义注释 |
| `tests/unit/algorithm/const_cv_test.cpp` | 测试（新增） | +12 TEST：const/volatile/mutable 属性矩阵（见 §4） |
| `tests/unit/algorithm/hunt_round2_edges_test.cpp` | 测试注释 | 原「minmax 按值 pair 的文档化差异」注释更新为 1.1.1 修复后语义（值对断言仍成立） |
| `docs/验证/1.1.1/algorithm.md` | 文档 | 本报告 |

修复后的实现（`include/cxx14/algorithm/algorithm.hpp:2705-2727`）：

```cpp
template<typename _Tp>
inline pair<const _Tp&, const _Tp&>
minmax(const _Tp& __a, const _Tp& __b)
{
  return __b < __a ? pair<const _Tp&, const _Tp&>(__b, __a)
                   : pair<const _Tp&, const _Tp&>(__a, __b);
}

template<typename _Tp, typename _Compare>
inline pair<const _Tp&, const _Tp&>
minmax(const _Tp& __a, const _Tp& __b, _Compare __comp)
{
  return __comp(__b, __a) ? pair<const _Tp&, const _Tp&>(__b, __a)
                          : pair<const _Tp&, const _Tp&>(__a, __b);
}
```

C++14 参考：`third_party/gcc-6.4/include/c++/6/bits/stl_algo.h:3299`（两值）、`:3320`（比较器版）
均声明 `_GLIBCXX14_CONSTEXPR pair<const _Tp&, const _Tp&> minmax(...)`。

---

## 3. 属性总矩阵

| # | 属性（C++14） | cxx14 现状 | 判定 | 证据 |
|---|---|---|---|---|
| 3.1 | `const` 成员函数 / const-nonconst 重载对 | 模块公开面为**自由函数模板**，无成员函数；唯一类 `_Temporary_buffer` 为内部实现名（`size()/requested_size()` const，`begin()/end()` 非 const，与 GCC 6.4 `bits/stl_tempbuf.h` 内部类同形，不是公开契约） | **N/A** | 公开面清单 `docs/API分析/api-surface/target/algorithm.md`；`check_layout`/`test_includes` PASS |
| 3.2 | const 容器对象 → const_iterator；只读算法全族 | 全部可用；逐行输出与 std C++14 一致 | **PASS** | `const_iter_matrix.cpp` 三档对拍；`const_cv_test.cpp:98-169` |
| 3.3 | const 迭代器类别覆盖（随机/双向/单向/代理/裸指针/宿主 std） | vector/list/forward_list/deque/vector<bool>/`const T*`/宿主 `std::vector`、`std::list` 全部可用 | **PASS** | `const_cv_test.cpp:170-260`；`const_iter_matrix.cpp` |
| 3.4 | const 限定迭代器对象（顶层 const，按值传参） | `const vector<int>::iterator` 可传给 `sort/reverse`（按值复制后内部可写） | **PASS** | `const_cv_test.cpp:262-273` |
| 3.5 | const 比较器对象（仅 const `operator()`）传入**变异**算法 | sort/stable_sort/partial_sort/nth_element/堆族/binary_search/集合/合并/min-max/permutation 全部编译+运行 | **PASS** | `const_cv_test.cpp:275-302`；`comp_const` 编译矩阵（§6 说明） |
| 3.6 | const 谓词对象（仅 const `operator()`） | all_of/find_if/count_if/copy_if/remove_if/partition/stable_partition 全部可用 | **PASS** | `const_cv_test.cpp:304-330` |
| 3.7 | const 对象上的 `min`/`max` | 返回 **`const T&`**，指向实参本身 | **PASS** | `const_cv_test.cpp:346-377`；`minmax_permutation_test.cpp:45-64` |
| 3.8 | const 对象上的 **`minmax`** | 1.1.0：按值 `pair<T,T>`（丢 const/引用、要求可拷贝）；1.1.1：`pair<const T&,const T&>` | **P0（已修复）** | §5 |
| 3.9 | `volatile` 只读源 | `find/count/min_element/max_element/accumulate/is_sorted` 可用，与 std C++14 实测一致（C++14 未要求 volatile，属兼容扩展） | **PASS** | `const_cv_test.cpp:379-395`；`cv_matrix.cpp` volatile 段 |
| 3.10 | `mutable` 数据成员 + const `operator()` | `mutable_counter`/`const_generator` 经 `for_each`/`generate` 状态可观察（返回副本计数=8） | **PASS** | `const_cv_test.cpp:332-344` |
| 3.11 | `constexpr`（C++14 极值六族） | C++98 无 `constexpr`，不提供（C 类） | **P1/C** | GCC 6.4 `stl_algobase.h:193/217/241/263`（min/max 两值+comp）、`stl_algo.h:3297/3318`（minmax）、`:3398/3426`（minmax_element）、`:3445–3479`（initializer_list 形态）、`:5451–5562`（min/max/minmax_element） |
| 3.12 | `noexcept` / `throw()` | `<algorithm>` 中 C++14 仅 `get_temporary_buffer` 带 `_GLIBCXX_NOEXCEPT`；本库按 D 政策不提供该 C++17 弃用接口，模块内无其他 noexcept 实体 | **P2** | `third_party/.../bits/stl_tempbuf.h:85`；`include/cxx14/algorithm/algorithm.hpp:325` |
| 3.13 | `= delete` / private 未定义 / `= default` / `explicit` / safe-bool | 模块无公开类、构造/转换运算符 → 不适用 | **N/A** | 公开面清单（仅 function_template） |
| 3.14 | `&` / `&&` ref-qualified 成员函数 | 无成员函数；C++98 不可表达 | **N/A（C++98 语言边界）** | — |
| 3.15 | `virtual` / `override` / `final` | 模块无类继承面 | **N/A** | — |
| 3.16 | 访问控制（公开面仅经聚合头） | 只经 `cxx14/algorithm/algorithm.hpp`（其尾部引 `numeric.hpp`）；无 detail/细头泄漏 | **PASS** | `check_test_includes.py` PASS（852 include/21 头）；`test_purity.py R1-R8` PASS |
| 3.17 | 返回类型 const/引用 | `min`/`max` → `const T&`；`minmax` → `pair<const T&,const T&>`（修复后）；`minmax_element` → `pair<It,It>`；`for_each` → `Function` 按值（C++14 同形） | **PASS** | §5、`minmax_permutation_test.cpp:198-286` |
| 3.18 | 顶层 const 返回值忽略规则 | 自由函数模板无「返回顶层 const 值」形态 | **N/A** | — |

---

## 4. const 专项矩阵（新增测试 `const_cv_test.cpp`，12 TEST）

| TEST（行号） | 覆盖属性 | 断言要点 |
|---|---|---|
| `ConstVectorReadOnlyAlgorithms`（98） | const 对象 + const_iterator | find/find_if/count/count_if/any_of/all_of/is_sorted/min_element/max_element/accumulate/equal/mismatch/is_permutation/search/find_end/adjacent_find/is_sorted_until/inner_product 全位置断言；`const_reference` 与底层同址 |
| `ConstVectorCopyToMutableOutput`（131） | const 源 → 可变输出 | copy/copy_if/copy_backward/transform/partial_sum/adjacent_difference/replace_copy 结果与返回尾 |
| `ConstIteratorCategories`（170） | 双向/单向/随机访问 const_iterator | `cxx14::list`/`forward_list`/`deque` 只读算法 |
| `ConstArrayAndPointerIterators`（202） | `const int[N]`、`const T*` | find/count/min/max/lexicographical_compare/equal/accumulate |
| `ConstProxyVectorBoolIterators`（219） | `vector<bool>` 代理 const_iterator | count/find/equal/accumulate/max_element/mismatch；const 下标按值 bool |
| `HostStdConstIteratorInterop`（239） | 宿主 std 容器 const_iterator | `std::vector<int>::const_iterator`、`std::list<int>::const_iterator` 互操作 |
| `ConstQualifiedIteratorObjects`（262） | 顶层 const 迭代器对象 | 按值传参复制后 sort/reverse 可写 |
| `ConstComparatorObjects`（275） | const 比较器左值 | sort/stable_sort/inplace_merge/min/max/minmax/lower_bound/binary_search/includes/lexicographical_compare |
| `ConstPredicateObjects`（304） | const 谓词左值 | count_if/any_of/all_of/find_if/copy_if/remove_copy_if/partition/stable_partition/is_partitioned/remove_if |
| `MutableStateThroughConstCallable`（332） | `mutable` + const `operator()` | for_each 返回副本 `calls==8`；const generator 生成序列 |
| `ConstObjectMinMaxReferenceSemantics`（346） | 返回 const 引用/引用对 | min/max 地址；`minmax` 的 `pair<const T&,const T&>` 身份；非可拷贝 const 值；比较器版 |
| `VolatileReadOnlySources`（379） | volatile 只读源 | find/count/min_element/max_element/accumulate/is_sorted（gtest 1.8.1 不能实例化 volatile 指针打印，故用 bool 比较） |

探针对拍（`/home/wpx/桌面/tmp/cxx14-111-probes/algorithm/`，`run_probes.sh`，**15/15 PASS**）：

- `const_iter_matrix.cpp`：cxx14/C++98 与 std/C++14 公共段逐行一致；cxx14 C++98/C++14 两档逐行一致；
- `cv_matrix.cpp`：const/volatile/mutable 公共段与 std/C++14 逐行一致（含 const 比较器跑全部变异算法、mutable 状态、volatile 源）；
- `minmax_p0.cpp` / `minmax_identity.cpp`：P0 before/after（§5）。

---

## 5. P0 详情：`minmax` 返回值 const/引用属性（已修复）

### 5.1 缺陷

C++14 [alg.min.max] 两值形态返回 **`pair<const T&, const T&>`**（GCC 6.4 `stl_algo.h:3299/3320`）：
不拷贝实参、保留实参身份与 const 属性，const 非可拷贝类型也可用。
1.1.0 实现（`include/cxx14/algorithm/algorithm.hpp:2710-2721`，基线）返回按值 `pair<T,T>`，
注释给出的理由「C++98 的 pair 不能承载引用成员」**不成立**：支撑层 `cxx14::pair`
经 `detail::__pair_param` 折叠「引用的引用」（`include/cxx14/detail/container/pair.hpp`
顶部差异说明），`pair<const T&, const T&>` 可持有引用成员并被返回。

可观察后果：

1. **const/引用属性丢失（身份丢失）**：`&minmax(a,b).first != &a`；用户写
   `const int& r = cxx14::minmax(a,b).first;` 会绑定到临时 pair 的成员（悬垂），
   而 C++14 std 绑定到实参本身；
2. **额外要求可拷贝**：`const` 非可拷贝对象无法调用 `minmax`（C++14 可用）——
   按《范围》§5 属「C++14 要求 const 可用但 cxx14 不可用」→ **P0**。

### 5.2 证据（before / after）

| 档 | 命令/探针 | 结果 |
|---|---|---|
| 1.1.0 基线（编译） | `g++ -std=c++98 -I cxx14-111-base/include -DUSE_CXX14 minmax_p0.cpp` | **编译失败**：`algorithm.hpp:2713: no matching function for call to 'cxx14::pair<noncopyable_value, noncopyable_value>::pair(const noncopyable_value&, const noncopyable_value&)'`（`logs/minmax_p0_base_compile.log`） |
| 1.1.0 基线（身份） | `minmax_identity.cpp` | `identity ref.first_is_a = 0` / `second_is_b = 0`（引用对绑定到临时成员，`logs/minmax_identity_base_run.log`） |
| 1.1.1 修复（运行） | 同一源码对 worktree 编译 | `identity ref.first_is_a = 1` / `second_is_b = 1`；非可拷贝 `min=3 max=8`，identity=1/1（`logs/minmax_p0_cxx98_run.log`） |
| std C++14 对照 | `g++ -std=c++14 -DUSE_STD minmax_p0.cpp` | 全部断言 PASS（`logs/minmax_p0_std_run.log`） |

### 5.3 修复后的语义与兼容性

- `minmax(a,b)`：等价时返回 `(a,b)`（[alg.min.max]），身份保留；比较器版按 `comp(b,a)` 选择；
- 旧按值调用点 `cxx14::pair<int,int> p = cxx14::minmax(a,b);` **仍可编译**
  （`pair<const T&,const T&>` → `pair<T,T>` 的转换构造；`minmax_p0.cpp` 的
  `value-compat` 段 PASS），既有算法单测无行为回归；
- `pair<const T&,const T&>` 与 std 一致：不可默认构造、不可赋值（引用成员语义），
  仅为返回值载体使用；header-only 模板，无 ABI 影响；
- 回归测试：`minmax_permutation_test.cpp:198`（`MinMaxReturnsReferencePair`）、
  `:257`（`MinMaxAcceptsConstNonCopyableValues`）；
- 旧 1.0.8 B 类边界探针
  `docs/API分析/api-surface/b-review/probes/probe_b_boundaries.cpp` 仍编译+运行
  （`PROBE algorithm:minmax_value ... SUMMARY fail=0`），说明「按值 pair 调用点」
  兼容层未破坏。

---

## 6. 其他发现（P1 / P2，未在本轮修改）

### P1（C++98 不可精确表达，已登记为 C/边界，不伪造）

1. **`constexpr` 缺失**：C++14 对极值六族标 `_GLIBCXX14_CONSTEXPR`
   （GCC 6.4 行号见 §3.11），C++98 无 `constexpr`；属 C 类（文档化不提供），
   不影响运行期语义。本轮未改。
2. **`min/max/minmax(initializer_list)` 重载不提供**：C++11 花括号/`initializer_list`
   语法在 C++98 不可书写（C 类）；负向用例
   `tests/negative/algorithm/neg_minmax_initializer_list_not_provided.cpp` 锁定，
   本轮 `run_negative_tests --module algorithm` **11/11 PASS**。
3. **`shuffle` 引擎形态**：形参为非 const 左值引用 + 引擎接口 `gen(n)`（非 C++14 URBG；
   B 类边界，C++98 无转发引用），临时引擎不可绑定；负向用例
   `neg_algorithm_shuffle_temporary_engine.cpp` PASS。
   补充观察（**P2，文档口径订正建议**）：由于模板推导可把 `URNG` 推成 `const X`，
   `cxx14::shuffle(..., const 引擎)` 实际**可以**编译（要求 `operator()` const）；
   而 GCC 6.4/本机 std C++14 的 `uniform_int_distribution` 形参为非 const `URBG&`，
   对 const 引擎**拒绝编译**。即 cxx14 在 const 引擎上比 std 更宽松，属实现差异
   （非 P0：不产生错误结果/非法隐式转换）；`docs/test-contract/algorithm.md` #46 的
   「const 引擎不可绑定」表述建议下一轮订正为「临时引擎不可绑定；const 引擎可绑定
   （仅需 const operator()）」。

### P2（测试/文档/跨模块观察）

1. **`get_temporary_buffer`/`return_temporary_buffer`/`random_shuffle`**：C++14 参考面
   仍有（后两者已弃用），本库按 D 政策不提供（`include/cxx14/algorithm/algorithm.hpp:325`、
   `docs/API分析/01-algorithm.md` §1）。属目标口径差异，非本属性轮修复范围。
2. **跨模块观察（container/iterator）**：`cxx14::vector<int>::const_iterator` 到
   `iterator` 的隐式转换在 `__normal_iterator` 的「catch-all」转换构造里**延迟到
   构造体实例化**才报错（`invalid conversion from 'const int*' to 'int*'`，硬错误而非
   SFINAE 友好失败）；直接写 `iterator it = cv.begin();` 会编译失败（未发生 const
   退化/写入），但 `is_convertible` 类探测在未实例化构造体时可能误报可转换。
   属 container/iterator 模块（本模块未修改），已列入跨模块建议。
3. **文档陈旧（需文档轮跟进）**：`docs/test-contract/algorithm.md` #84 仍标 **B**
   （依据「C++98 pair 不能持引用成员」已被本修复证伪，应为 **A**）；
   `docs/API分析/api-surface/{target,reference*.csv,*.md}`、
   `docs/API分析/api-surface/b-review/{core.csv,core.md}` 中 minmax 记录的返回类型/
   B 判定需按新签名重生成。本轮写范围不含这些文档（见 §8）。

---

## 7. 验证记录（全部串行执行）

构建与测试（`/home/wpx/桌面/tmp/cxx14-111-build-algo`）：

```text
cmake -S cxx14-111-worktrees/algo-bitset -B cxx14-111-build-algo -DCMAKE_BUILD_TYPE=Release   # OK
cmake --build cxx14-111-build-algo -j4                                                        # OK（全量）
ctest -j4 -R algorithm --output-on-failure                                                    # 18/18 PASS
ctest -j4                                                                                     # 248/248 PASS
```

门禁（在 worktree 根，只读检查）：

| 门禁 | 结果 |
|---|---|
| `python3 tools/test_purity.py --repo . --gate` | **PASS**（R1..R8 违规 0；新增 TU 仅聚合头、无平台/标准分支） |
| `python3 tools/check_test_includes.py --repo .` | **PASS**（852 条 cxx14 include / 允许 21 头，0 细头/detail） |
| `python3 tools/check_contract_refs.py --repo . --module algorithm` | **PASS**（A/B 契约行 93 条、标记 290 个/22 文件；新增 TEST 带 `// CONTRACT: algorithm:84`） |
| `python3 tools/run_negative_tests.py --repo . --module algorithm --jobs 2` | **11/11 PASS** |
| `python3 tools/check_license_headers.py --repo .` | **PASS**（759 文件，bad=0） |
| 旧 B 边界探针 `docs/API分析/api-surface/b-review/probes/probe_b_boundaries.cpp` | 编译+运行 PASS（`SUMMARY fail=0`） |

属性探针（`/home/wpx/桌面/tmp/cxx14-111-probes/algorithm/`）：

```text
bash run_probes.sh   # SUMMARY fail=0（15/15 PASS；日志在 logs/）
```

探针要点：P0 before（1.1.0 基线编译失败/身份丢失）与 after（worktree 编译+运行，
身份 1/1、非可拷贝可用、std C++14 对照）均已锁定；const 迭代器/const 对象/
const 比较器/volatile/mutable 三档（cxx14-C++98 / cxx14-C++14 / std-C++14）逐行对拍一致。

---

## 8. 兼容性、风险与后续

- **源码级兼容**：`minmax` 返回类型变为引用对；旧按值 `pair<T,T>` 调用点经转换构造
  继续编译（已用单测 + 1.0.8 B 探针锁定）。若用户代码曾依赖「minmax 返回可写
  `pair<T,T>` 的左值」则不成立（C++14 std 也不提供该形态）。
- **无 ABI 影响**：header-only、模板实现；无导出符号变化。
- **行为了兼容性**：`pair<const T&,const T&>` 与 std 相同地不可默认构造/赋值；
  返回值仅在完整表达式内安全（与 std 相同的悬垂语义边界）。
- **后续（文档轮，本轮写范围外）**：
  1. `docs/test-contract/algorithm.md` #84：B → **A**（返回 `pair<const T&,const T&>`、
     不要求可拷贝；`MinMaxReturnsReferencePair`/`MinMaxAcceptsConstNonCopyableValues`
     为新证据）；
  2. 重生成 `docs/API分析/api-surface/`（target/reference/diff、b-review 证据）中
     `minmax` 签名与 B 行；
  3. `docs/test-contract/algorithm.md` #46 的 shuffle「const 引擎不可绑定」口径按 §6-P1-3 订正；
  4. 跨模块（container/iterator）`__normal_iterator` 转换构造的 SFINAE 友好性
     （§6-P2-2）交下一轮对应模块处理。

---

## 9. 复现

```bash
# 构建与测试（桌面 tmp，串行 -j4）
cd /home/wpx/桌面/tmp
cmake -S cxx14-111-worktrees/algo-bitset -B cxx14-111-build-algo -DCMAKE_BUILD_TYPE=Release
cmake --build cxx14-111-build-algo -j4
ctest --test-dir cxx14-111-build-algo -j4 -R algorithm --output-on-failure
ctest --test-dir cxx14-111-build-algo -j4

# P0 探针（before=1.1.0 基线 / after=1.1.1 worktree / std 对照）
cd /home/wpx/桌面/tmp/cxx14-111-probes/algorithm
bash run_probes.sh
```
