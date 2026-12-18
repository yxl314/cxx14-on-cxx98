# algorithm 模块 1.1.4 第一轮属性验证（explicit / safe-bool / 隐式转换 / move-only）

| 项 | 内容 |
|---|---|
| 版本 | **1.1.4 第一轮**（属性族：explicit / safe-bool / 隐式转换 / move-only） |
| 模块 | `algorithm`（`include/cxx14/algorithm/**`、`tests/unit/algorithm/**`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-114-worktrees/algo-bitset` / `ver114/algo-bitset` |
| 基线 | 1.1.3（`4a0f6002`，`ver113/integration` 合入后） |
| 参考 | C++14 `[alg.generate]`/`[algorithms.general]`；vendored GCC 6.4 `bits/stl_algo.h`、`bits/stl_algobase.h`；本机 `-std=c++14` std / `std::unique_ptr` 对拍 |
| 审计维度 | `explicit` 构造/转换、safe-bool/上下文 bool 转换、隐式转换（谓词/比较器返回值、值/迭代器实参、函数指针、显式模板实参）、move-only（元素、可调用体、输出值） |
| 结论 | **P0 = 1（已修复）**：`generate`/`generate_n` 的 **move-only 生成器右值**（C++14 `MoveConstructible`）在 cxx14 的 tag 载体协议下不可用（1.1.3 及更早：`cxx14::generate(..., cxx14::move(gen))` 推导为 `tag<F>` 后调用 `__gen()` 编译失败）→ 新增 tag 重载修复。P1/B = 1（`for_each` 返回 Function 本身，C++98 无法按值返回 move-only；`cxx14::ref` 近似可用）；P2 = 3（契约/API 文档同步、`ref` 弱结果跨模块边界、move-only 输出载体入契约） |
| 测试 | 新增 `tests/unit/algorithm/moveonly_conv_test.cpp`（10 TEST，纯 C++98、黑盒、GLOB 自动注册） |
| 源码改动 | `include/cxx14/algorithm/algorithm.hpp`：新增 `generate`/`generate_n` 的 `const tag<_Generator>&` 重载（+注释） |
| 结果 | algorithm 单元 **21/21 PASS**；全量 ctest **308/308 PASS**；属性探针 **44/44 PASS**；负向 11/11 PASS；测试纯净度 R1–R8 PASS；契约对账 5/5 PASS；include 粒度 PASS；license bad=0 |

## 1. 审计口径

- **P0**：C++14 合法用法在 cxx14 不可用（含 move-only 右值传参在库自身 tag 载体协议下不可用）；explicit 失效；safe-bool/隐式转换越权；move-only 变可拷贝。
- **P1 / B**：C++98 语言不可精确表达（无移动语义/右值引用、无 `explicit operator bool` 语法等）。
- **P2**：契约/文档同步、跨模块近似、测试缺口。

**algorithm 模块在 1.1.4 属性族的检查面**：

| 实体 | C++14 属性 | 1.1.3 现状 | 判定 |
|---|---|---|---|
| 公开类/构造函数 | 无（自由函数模板）；`_Temporary_buffer` 为内部保留名、非 explicit 构造 | 无公开构造 → **explicit 检查 N/A** | N/A |
| 布尔转换对象（safe-bool） | 算法模块不暴露 bool 类对象 | 无 → **safe-bool 检查 N/A**；用户谓词返回类型见 §4 | N/A |
| 谓词/比较器返回类型 | 上下文转换到 bool（接受 `int`/指针/隐式 bool 代理/`explicit operator bool`（C++14）；拒绝 void、成员指针 safe-bool） | 与 std 一致 | A |
| 隐式转函数指针的比较器（surrogate call） | 合法 | 接受（与 std 同） | A |
| 值实参隐式转换（long/short→int 等）、迭代器 `int*`/`const int*` 混用、显式模板实参 `min<long>` | 合法 | 与 std 一致 | A |
| move-only **元素**（tag 移动协议：`cxx14::unique_ptr` 等） | 就地算法要求 MoveConstructible/MoveAssignable | 就地算法全支持（sort/stable_sort/partial_sort/nth_element/heap/remove/unique/partition/stable_partition/reverse/rotate/inplace_merge/move/min/max/minmax/minmax_element）；拷贝语义算法（copy/merge/remove_copy/partial_sort_copy）与 std 同拒 | A（tag 载体） |
| move-only **生成器**（`generate`/`generate_n` 右值） | `Generator` 仅需 MoveConstructible，右值合法 | **1.1.3 拒绝**（tag 实参不可调用） | **P0（已修复）** |
| move-only **functor**（`for_each` 右值） | `Function` 仅需 MoveConstructible，右值合法 | 拒绝（C++98 无法按值返回 move-only）；`cxx14::ref(f)` 近似可用 | **P1/B** |
| move-only 比较器/谓词（sort/count_if 右值） | **不合法**（Compare/Predicate 需 CopyConstructible） | 与 std 同拒 | A（否定） |
| move-only **输出值**（transform/generate 返回 move-only） | 合法（返回 prvalue，move 赋值） | C++98 经 `rvalue<T>` 持有式载体（`cxx14::make_rvalue`）支持；直接按值返回 move-only 不可表达 | A（B 载体） |
| move-only 变可拷贝 | 禁止 | 所有 move-only 形态保持不可拷贝（私有拷贝 + tag 协议） | A |

## 2. P0 详情（已修复）：`generate`/`generate_n` 的 move-only 生成器

### 2.1 缺陷

C++14 `[alg.generate]`：`void generate(ForwardIt first, ForwardIt last, Generator g)`、
`generate_n(OutputIt first, Size n, Generator g)`，生成器只要求 **MoveConstructible**；
右值 move-only 生成器合法（`std::generate(v, v+n, MoveOnlyGen{})` 在 std/C++14 编译并运行）。
本库以 **tag 载体**（`cxx14::move(gen)` → `tag<F>`）作为 C++14 右值实参的 C++98 调用点等价物；
1.1.3 及更早只有按值通用重载 `generate(It, It, _Generator __gen)`，实参 `tag<F>` 被推导为
`_Generator = tag<F>`，循环体内 `__gen()` 对 `tag<F>` 不可调用 → **编译失败**
（1.1.2/1.1.3 报告已把该 move-only 可调用体边界登记为「待 1.1.4 处置」）。

### 2.2 修复

`include/cxx14/algorithm/algorithm.hpp` 新增两个重载（`move` 模块的 `tag`/`move_if_noexcept` 已在
algorithm.hpp 包含链内）：

```cpp
template<typename _ForwardIterator, typename _Generator>
inline void
generate(_ForwardIterator __first, _ForwardIterator __last,
         const cxx14::tag<_Generator>& __gen)
{
  _Generator __g(cxx14::move_if_noexcept(__gen.get()));
  for (; __first != __last; ++__first)
    *__first = __g();
}
// generate_n 同形
```

语义：

- `F` 有 tag 移动构造（`move_traits<F>::nothrow_move` 为真）→ `move_if_noexcept` 返回 `tag<F>`，
  `__g` 由 tag 构造**真正搬移**，源生成器 moved-from（与 C++14 `Generator` 右值被移动一致）；
- `F` 可拷贝（无 tag 移动）→ `move_if_noexcept` 返回 `const F&`，**拷贝回退**，源对象状态不变
  （与 C++14 对可拷贝生成器右值实参的复制语义一致）；
- 循环内联执行，不复制生成器（不要求 CopyConstructible）；
- 重载解析：tag 实参时 `const tag<F>&` 比通用按值 `_Generator` 更特化 → 选中新重载；
  非 tag 实参（左值/右值/函数指针/`std::ref`）仍走通用重载（回归用例 `GenerateOverloadSetNoHijack`）。

### 2.3 证据（before / after / std）

| 档 | 命令/探针 | 结果 |
|---|---|---|
| 1.1.3 基线（cxx14/C++98） | `g++ -std=c++98 -DUSE_CXX14 -I <1.1.3 include> cases/generate_moveonly_rvalue.cpp` | **编译失败**：`no match for call to '(cxx14::tag<MoveGen>) ()'`（`algorithm.hpp:1045`；`logs/p0_before_base_generate.log`） |
| std/C++14 | `g++ -std=c++14 cases/generate_moveonly_rvalue.cpp` | 编译+运行：`0=0 5=5` |
| 1.1.4 修复后（cxx14/C++98） | 同探针对 worktree | 编译+运行：`0=0 5=5`（`logs/p0_after_fix_generate.log`） |
| 语义对拍 | `cases/generate_tag_semantics.cpp`（std 用 `std::move`，cxx14 用 `cxx14::move`） | 输出逐行一致：`movegen: 0 1 2 3 state=-1`（搬移）、`copygen: 0 1 2 3 state=0`（拷贝回退）、`moven: 0 1 2 state=-1`、`copyn: 0 1 9 state=0` |
| 回归 | `generate` 非 tag 调用（左值/右值/函数指针） | `GenerateOverloadSetNoHijack` PASS；既有 numeric/algorithm 测试全绿 |

## 3. move-only 元素矩阵（tag 移动协议）

> 探针：`/home/wpx/桌面/tmp/cxx14-114-probes/algorithm/cases/*.cpp`（26 用例；
> std 用 `std::unique_ptr<int>`，cxx14 用 `cxx14::unique_ptr<int>`）。
> 期望：就地算法两档均接受且输出逐行一致；拷贝语义算法两档均拒绝。

| 类别 | 用例（std/C++14 与 cxx14/C++98 均接受，输出一致） | 判定 |
|---|---|---|
| 排序族 | `sort`、`stable_sort`、`partial_sort`、`nth_element` | A |
| 堆族 | `make_heap`/`push_heap`/`pop_heap`/`sort_heap` | A |
| 删除/去重 | `remove`、`remove_if`、`unique` | A |
| 划分/重排 | `partition`、`stable_partition`、`reverse`、`rotate`、`iter_swap`、`swap_ranges` | A |
| 归并 | `inplace_merge` | A |
| 极值（不拷贝） | `min_element`、`max_element`、`minmax_element`、两值 `min`/`max`/`minmax` | A |
| 查询 | `is_sorted`、`lower_bound`/`binary_search`（异构比较器）、`find_if`/`count_if`/`for_each` | A |
| 移动算法 | `move`、`move_backward`（tag 载体） | A |
| **拷贝语义算法**（两档均拒绝） | `copy`、`merge`、`remove_copy`、`partial_sort_copy` | A（否定，与 std 同） |

> 说明：1.1.2 报告「move-only 元素不支持」指**未实现 tag 移动协议**的类类型（负向
> `neg_algorithm_move_requires_tag.cpp` 锁定）；实现 tag 协议的 move-only 类型（`cxx14::unique_ptr` 等）
> 由本轮矩阵证明已覆盖全部就地算法。`merge`/`copy`/`set_*` 等 C++14 本身为拷贝语义，move-only 在 std 亦拒绝，
> 属一致（A），不是缺陷。

move-only **输出值**（transform/generate）：std 以按值返回的 move-only prvalue 实现；cxx14 以
`rvalue<T>` 持有式载体（`cxx14::make_rvalue`）作为返回值形态 —— 探针 `moveonly_output_rvalue`
（std 返回 `unique_ptr`，cxx14 返回 `rvalue<unique_ptr>`）两档输出逐行一致（`transform: 10 20 30`、
`generate: 100 101 102`）；按值返回 move-only 本身在 C++98 不可表达（B 载体，见 §5）。

## 4. move-only 可调用体与隐式转换矩阵

### 4.1 可调用体（9 用例，三档对拍）

| 场景 | std/C++14 | cxx14/C++98 | cxx14/C++14 档 | 判定 | 证据 |
|---|---|---|---|---|---|
| `for_each` + move-only functor **右值** | 接受 | 拒绝 | 拒绝 | **P1/B**（C++98 无法按值返回 move-only；见 §5） | `for_each_moveonly_rvalue` |
| `for_each` + move-only functor **左值** | 拒绝（需 CopyConstructible） | 拒绝 | 拒绝 | A（否定） | `for_each_moveonly_lvalue` |
| `generate` + move-only 生成器 **右值** | 接受 | **接受（1.1.4 修复）** | 接受 | **P0 修复** | `generate_moveonly_rvalue`；§2 |
| `generate_n` + move-only 生成器 **右值** | 接受 | **接受（1.1.4 修复）** | 接受 | **P0 修复** | `generate_n_moveonly_rvalue`；§2 |
| `generate` + move-only 生成器 **左值** | 拒绝 | 拒绝 | 拒绝 | A（否定） | `generate_moveonly_lvalue` |
| `sort` + move-only 比较器 **右值** | 拒绝（Compare 需可拷贝） | 拒绝 | 拒绝 | A（否定） | `sort_moveonly_comparator_rvalue` |
| `count_if` + move-only 谓词 **右值** | 拒绝 | 拒绝 | 拒绝 | A（否定） | `countif_moveonly_pred_rvalue` |
| `for_each` + `ref(move-only functor)` | 接受 | 接受（`cxx14::ref`） | 接受 | A（C++98 工作区） | `for_each_refwrap_moveonly`（calls=6 一致） |
| `count_if` + `ref(move-only predicate, 含 result_type)` | 接受 | 接受 | 接受 | A（C++98 工作区） | `countif_refwrap_moveonly`（n=3 calls=6 一致） |

> `cxx14::ref` 作为谓词/比较器时返回类型按 functional 契约 #17 的弱结果口径：目标**无 `result_type`**
> 时 `operator()` 返回 void → 只能用于忽略返回值的 `for_each`；作为谓词需目标带 `result_type`
> （既有 functional B 边界，本模块不重复登记）。

### 4.2 隐式转换 / safe-bool / explicit（三档对拍 + 负向）

> 探针 `cases/implicit_conv_matrix.cpp`：cxx14/C++98 与 std/C++14 公共段**逐行一致**；
> cxx14/C++14 档（含 `explicit operator bool` 返回类型）与 std **逐行一致**。
> 负向 5 用例 × 3 档全部按预期拒绝。

| # | 场景 | std/C++14 | cxx14/C++98 | 判定 | 证据 |
|---|---|---|---|---|---|
| 1 | 谓词返回 `int`（上下文转 bool）：count_if/find_if/all_of/any_of/none_of | 3/2/0/1/0 | 一致 | A | `AlgorithmImplicitConversion.ImplicitBoolPredicates` |
| 2 | 谓词返回指针（`const void*`） | 3 | 一致 | A | 同上 |
| 3 | 谓词返回隐式 bool 代理（`operator bool`） | 3；partition 后 is_partitioned=1 | 一致 | A | 同上 |
| 4 | 比较器返回 `int`（上下文转 bool） | sort 通过 | 一致 | A | `ComparatorImplicitConversions` |
| 5 | 比较器隐式转换到函数指针（surrogate call） | sort 通过 | 一致 | A | 同上 |
| 6 | 函数指针比较器 / functor / generator | 通过 | 一致 | A | 同上；`ValueIteratorAndExplicitTemplateConversions` |
| 7 | 值实参隐式转换：`find/count/binary_search/remove_copy` 传 long/short 给 int 元素 | 一致 | 一致 | A | `ValueIteratorAndExplicitTemplateConversions` |
| 8 | 累积类：long 元素 + int 初值（隐式收窄） | 10 | 一致 | A | 同上 |
| 9 | 迭代器 `int*` 与 `const int*` 混用（equal/mismatch 独立模板形参） | 一致 | 一致 | A | 同上 |
| 10 | `min<long>(int,long)` / `max<int>(long,int)` 显式模板实参触发转换 | 3 / 8 | 一致 | A | 同上 |
| 11 | C++14 档：谓词/比较器返回 `explicit operator bool` 类型（上下文转换） | 接受 | C++14 档接受；C++98 语法不可表达（语言级） | A（C++14 档） | `implicit_conv_matrix`（`explicitpred: count=3`、`explicitless: 0 5`） |
| 12 | C++98 成员指针 safe-bool 作为谓词返回类型 | **拒绝**（不可上下文转 bool） | 拒绝 | A（否定） | `neg_safebool_memberptr_pred`（三档 FAIL） |
| 13 | 谓词返回 `void` | 拒绝 | 拒绝 | A（否定） | `neg_void_predicate`（三档 FAIL） |
| 14 | `min(int, long)` 混型推导冲突 | 拒绝 | 拒绝 | A（否定） | `neg_min_mixed_deduction`（三档 FAIL） |
| 15 | 值实参 int → 显式构造类型 `E` 不可隐式转换（`find(E*, E*, 1)`） | 拒绝 | 拒绝 | A（否定） | `neg_explicit_value_conversion`（三档 FAIL） |
| 16 | `transform` 输出 move-only 且 op 按值拷贝（`return p;`） | 拒绝 | 拒绝 | A（否定） | `transform_copy_negative`（三档 FAIL） |

**explicit / safe-bool 结论**：algorithm 模块无公开类/构造函数（explicit 检查 N/A），无 bool 转换对象
（safe-bool 检查 N/A）；算法对用户谓词/比较器的上下文转换与 C++14 std 一致（int/指针/隐式布尔/显式布尔
（C++14）均接受；void、成员指针 safe-bool 均拒绝）；不存在「safe-bool 允许不应有的 bool/int 转换」——
用户可调用体由用户定义，算法只做上下文转换；隐式转换边界全部与 std 一致。

## 5. P1/B 与 P2 登记

### P1/B

| # | 项 | 说明 | 证据 |
|---|---|---|---|
| P1-1 | `for_each` 的 move-only 右值 functor | C++14 `[alg.foreach]` 仅要求 MoveConstructible，且返回 `Function`（C++14 按值返回 move-only）；C++98 无移动构造，无法按值返回 move-only 对象 → 不可诚实模拟。C++98 近似：`cxx14::ref(functor)`（copyable 代理，已验证 calls 一致）或可拷贝 functor。 | `for_each_moveonly_rvalue`（std P / cxx F）；`ForEachMoveOnlyFunctorViaRef` |
| P1-2 | 按值返回 move-only 的函数形态（用户 functor 返回值） | C++98 无移动语义，move-only 返回值须用 `cxx14::rvalue<T>` 持有式载体（`make_rvalue`）；算法 `transform`/`generate` 对 `rvalue<T>` 返回值已支持（§3）。 | `moveonly_output_rvalue`；`RvalueCarrierMoveOnlyOutput` |
| B-1 | `cxx14::ref(谓词/比较器)` 弱结果类型 | functional 契约 #17 既有 B：无 `result_type` 目标返回 void；算法用作谓词需目标带 `result_type`（`for_each` 忽略返回值不受限）。 | `countif_refwrap_moveonly`（带 result_type 通过） |

### P2

| # | 项 | 说明 | 证据 |
|---|---|---|---|
| P2-1 | 契约/API 文档同步 | `generate`/`generate_n` 新增 tag 重载；`docs/test-contract/algorithm.md` #32/#33 与 `docs/API分析/api-surface/target/algorithm.md` 尚未列出（写范围外，文档轮同步）。1.1.2/1.1.3 报告「move-only 可调用体登记 1.1.4」：generate/generate_n 本轮已修，for_each 保留 B。 | 源码 `algorithm.hpp`（新增重载）；本报告 |
| P2-2 | 隐式转换/显式转换专项测试缺口 | 1.1.3 测试未覆盖 move-only 元素/生成器、隐式 bool 返回、surrogate 比较器、值隐式转换等 → 本轮补 `moveonly_conv_test.cpp`（10 TEST） | 新测试文件；探针 44 项 |
| P2-3 | 负向用例入库 | `for_each` move-only、move-only 比较器/谓词、`transform` 拷贝拒绝等负向形态当前由桌面 tmp 探针锁定（`tests/negative/algorithm/` 不在本轮写范围）；建议负向用例轮补充（或 1.1.5 后统一） | 探针 `cases/neg_*`、`for_each_moveonly_*`、`sort_moveonly_*` |

## 6. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/algorithm/algorithm.hpp` | **P0 修复** | 新增 `generate`/`generate_n` 的 `const tag<_Generator>&` 重载（搬移/拷贝回退 + 内联循环；注释说明 C++14 MoveConstructible 与 for_each B 边界） |
| `tests/unit/algorithm/moveonly_conv_test.cpp` | 新增 | move-only 元素/生成器/输出 + 隐式转换/上下文 bool 专项测试（10 TEST，纯 C++98，GLOB 自动注册） |
| `docs/验证/1.1.4/algorithm.md` | 新增 | 本报告 |

## 7. 验证记录（串行 `-j3`）

构建与测试（`/home/wpx/桌面/tmp/cxx14-114-build-algo`，g++ 15.2.0，Release，`-j3`）：

```text
cmake -S cxx14-114-worktrees/algo-bitset -B cxx14-114-build-algo -DCMAKE_BUILD_TYPE=Release  # OK
cmake --build cxx14-114-build-algo -j3                                                     # OK
ctest -j3 -R algorithm --output-on-failure                                                 # 21/21 PASS
ctest -j3                                                                                  # 308/308 PASS
```

门禁（worktree 根，只读检查）：

| 门禁 | 结果 |
|---|---|
| `python3 tools/test_purity.py --repo . --gate` | **PASS**（R1–R8 违规 0） |
| `python3 tools/check_test_includes.py --repo .` | **PASS**（989 条 cxx14 include / 21 头） |
| `python3 tools/check_contract_refs.py --repo . --module algorithm` | **PASS**（契约行/标记对上） |
| `python3 tools/run_negative_tests.py --repo . --module algorithm --jobs 2` | **11/11 PASS** |
| `python3 tools/check_license_headers.py --repo .` | **PASS**（827 文件，bad=0） |

属性探针（`/home/wpx/桌面/tmp/cxx14-114-probes/algorithm/`）：

```text
bash run_probes.sh   # SUMMARY fail=0（44/44 PASS；日志在 logs/）
```

探针要点：

- move-only 元素 26 用例：22 项 std/cxx 均接受且输出逐行一致；4 项拷贝语义算法两档均拒绝；
- move-only 可调用体 9 用例三档接受性矩阵全中（含 generate/generate_n 修复后 P）；
- 语义对拍：`generate_tag_semantics`（搬移/拷贝回退）、`moveonly_output_rvalue`（rvalue 载体输出）std 与 cxx98 输出逐行一致；
- 隐式转换矩阵：cxx98 与 std 公共段一致、cxx14 档（含 explicit-bool）与 std 全量一致；
- 负向 5 用例 × 3 档全拒；P0 before（1.1.3 基线编译失败）/after 证据入 logs。

## 8. 复现

```bash
# 构建与测试（桌面 tmp，串行 -j3）
cd /home/wpx/桌面/tmp
cmake -S cxx14-114-worktrees/algo-bitset -B cxx14-114-build-algo -DCMAKE_BUILD_TYPE=Release
cmake --build cxx14-114-build-algo -j3
ctest --test-dir cxx14-114-build-algo -j3 -R algorithm --output-on-failure
ctest --test-dir cxx14-114-build-algo -j3

# 属性探针（move-only 元素/可调用体/输出 + 隐式转换矩阵 + P0 before/after）
cd /home/wpx/桌面/tmp/cxx14-114-probes/algorithm
bash run_probes.sh
```

## 9. 后续（写范围外）

1. **文档轮**：`docs/test-contract/algorithm.md` #32/#33 与 `docs/API分析/api-surface/target/algorithm.md`
   同步新增的 `generate`/`generate_n` tag 重载；`for_each` move-only 在契约中登记 B（`cxx14::ref` 近似）。
2. **负向用例**：建议 `tests/negative/algorithm/` 增加 `for_each` move-only 右值拒绝、move-only 比较器/谓词拒绝
   等用例（本轮写范围不含 `tests/negative`）。
3. **1.1.5+**：`for_each` move-only 返回 value 的 C++98 语言边界维持 B；若未来提供 `rvalue<F>` 返回形态需独立
   API 决策（不在本轮范围）。
4. 本版除新增 tag 重载外无接口变化。
