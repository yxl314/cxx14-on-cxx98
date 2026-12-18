# algorithm 模块 1.1.3 第一轮属性验证（特殊成员 / delete / default / 访问控制）

| 项 | 内容 |
|---|---|
| 版本 | **1.1.3 第一轮**（属性族：特殊成员 / `=delete` / `=default` / 访问控制） |
| 模块 | `algorithm`（`include/cxx14/algorithm/**`、`tests/unit/algorithm/**`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-113-worktrees/algo-bitset` / `ver113/algo-bitset` |
| 基线 | 1.1.2（`53e99d18`，`ver112/integration` 合入后） |
| 参考 | vendored GCC 6.4 `bits/stl_algo.h`、`bits/stl_algobase.h`、`bits/stl_tempbuf.h`；本机 `-std=c++14` std 对照 |
| 审计维度 | 算法模块对象（`_Temporary_buffer` 及内部助手）的特殊成员与访问控制；**用户比较器/谓词/生成器**在算法按值持有下的特殊成员要求（CopyConstructible / CopyAssignable / DefaultConstructible / 访问控制） |
| 结论 | **P0 = 0**（C++14 可表达的合法用法全部接受；C++14 禁止/私有/显式拷贝形态全部与 std 同档拒绝；库自身唯一类型 `_Temporary_buffer` 的拷贝封印与访问控制与 GCC 6.4 内部类一致）；P1/B = 2 项（move-only 右值可调用体、`cxx14::ref` 弱结果比较器）；P2 = 3 项（cxx14 对非 CopyConstructible 比较器更宽松、`_Temporary_buffer::operator=` 返回型诊断差异、内部保留名可见） |
| 测试 | 新增 `tests/unit/algorithm/special_members_test.cpp`（11 TEST，纯 C++98、黑盒、GLOB 自动注册） |
| 源码改动 | **无**（P0 = 0；无伪修复） |
| 结果 | algorithm 单元 **20/20 PASS**；全量 ctest **288/288 PASS**；属性探针 **76/76 PASS**；负向 11/11 PASS；测试纯净度 R1–R8 PASS；契约对账 5/5 PASS；include 粒度 PASS；license bad=0 |

## 1. 审计口径

- **P0**：C++14 合法的特殊成员/访问形态在 cxx14 不可用；删除/私有接口变成公开可调用；move-only 变可拷贝；`=default` 改变 trivial/aggregate；访问控制失效。
- **P1 / B**：C++98 无移动语义 / 无转发引用 / 弱结果类型近似等既有 C++98 边界。
- **P2**：实现/诊断差异、测试/文档缺口、内部名政策。

**algorithm 模块的类/对象实体全景**（C++14 公开面）：

| 实体 | C++14 属性 | cxx14 现状 | 判定 |
|---|---|---|---|
| 公开算法（约 90 个函数模板） | 自由函数模板；无公开类/成员函数 | 一致（无公开类） | N/A（类特殊成员） |
| `_Temporary_buffer<It,Tp>` | GCC 6.4 内部类（`bits/stl_tempbuf.h`，保留名）：public typedefs/`size/requested_size/begin/end`/ctor/dtor；protected 数据成员；**private 未定义拷贝构造/拷贝赋值** | 同形：public 方法/ctor/dtor；protected `_M_original_len/_M_len/_M_buffer`；private 未定义拷贝构造/赋值 | **A**（拷贝封印见 §3） |
| 算法内部助手（`__lg`/`__merge`/`__move_assign` 等） | libstdc++ 内部保留名（`std::__*`） | cxx14 命名空间下 `__` 前缀保留名公开可见 | **P2**（保留名政策，与 libstdc++ 同策略） |
| 算法默认比较器 `container::less<T>` | 库内部默认构造（`sort(v.begin(),v.end())` 等） | 默认构造/拷贝可用（实现细节，非 algorithm 公开面） | A |
| 用户比较器/谓词/生成器 | C++14 按值形参 → 需 CopyConstructible（`for_each`/`generate` 仅 MoveConstructible）；不要求 CopyAssignable/DefaultConstructible | 按值形参 → C++98 需可拷贝构造；不要求赋值/默认构造 | A（除 §4/§5 边界） |

C++98 对照策略：特殊成员/访问控制用编译接受性矩阵对拍（std/C++14、cxx14/C++98、
cxx14/C++14 三档），已知边界按 §4/§5 登记。

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | 未发现「删除/私有接口公开可调用」「move-only 可拷贝」「default 改变 trivial/aggregate」「访问控制失效」「C++14 合法特殊成员形态不可用」类问题 |
| P1/B | 2 | ① `for_each`/`generate` 的 **move-only 右值可调用体**（C++14 `MoveConstructible`）在 C++98 目标档不可表达（`&&` 语法/移动语义缺失；C++14 语言档 A）→ 移动语义族，登记 1.1.4；② `cxx14::ref(比较器/谓词)` 对无 `result_type` 目标按**弱结果类型**返回 void（functional 契约 #17 既有 B）→ 作为算法比较器不可用（std 可用；目标带 `result_type` 或函数指针时可用） |
| P2 | 3 | ① cxx14 对 **非 CopyConstructible 的 `F(F&)` 拷贝构造比较器**比 std 更宽松（std 拒绝、cxx14 接受；C++14 要求 CopyConstructible，属「多接受」）；② `_Temporary_buffer::operator=` 返回型 `_Temporary_buffer&` vs GCC `void`（private 未定义，仅诊断差异）；③ 内部保留名（`__lg`/`_Temporary_buffer`）公开可见（保留名政策，与 libstdc++ 同策略） |
| 测试缺口 | 已补 | 1.1.2 测试未覆盖比较器特殊成员形态；本轮新增 `special_members_test.cpp`（11 TEST） |

## 3. 库对象：`_Temporary_buffer` 与访问控制

| # | 场景 | C++14/GCC 6.4 内部类 | cxx14 | 判定 | 证据 |
|---|---|---|---|---|---|
| 1 | 拷贝构造 | private 未定义（禁用拷贝） | private 未定义；外部拷贝编译失败 | A | 探针 `tempbuf_copy_negative`（std/cxx14 三档均 FAIL） |
| 2 | 拷贝赋值 | private 未定义（GCC 返回 `void`） | private 未定义（返回 `_Temporary_buffer&`） | A（P2 返回型诊断差异） | 源码对照 `bits/stl_tempbuf.h:118-186` vs `algorithm.hpp:363-399` |
| 3 | 默认构造 | 无（仅 `(first,last)` 构造） | 无 | A | 源码对照 |
| 4 | 公有成员（`size/requested_size/begin/end`/ctor/dtor） | public | public，同形 | A | 源码对照；`stable_sort`/`inplace_merge` 使用路径既有测试 |
| 5 | 数据成员访问 | protected（`_M_original_len/_M_len/_M_buffer`） | protected，同形 | A | 源码对照 |
| 6 | 公开算法访问控制 | 公开函数模板；内部 `__` 助手为保留名（`std::__*`） | 公开函数模板；`__` 助手为保留名公开可见（`cxx14::__lg(8)` 可调用） | P2（保留名政策，与 libstdc++ 同策略） | 探针 `internal_helper_visible`；`algorithm.hpp` 命名 |
| 7 | 删除接口（`random_shuffle` D 类等） | C++14 已弃用（C++17 移除） | 不提供；外部调用编译失败 | A（D 类既有） | 既有负向 `neg_random_shuffle_not_provided.cpp` 等 11/11 PASS |

## 4. 用户比较器/谓词/生成器的特殊成员矩阵（P0 专项）

> 探针：`/home/wpx/桌面/tmp/cxx14-113-probes/algorithm/cases/*.cpp`（25 用例 × 3 档 + 内部名观察），
> `run_probes.sh` 76/76 PASS；`SpecialTest` 列 = 新增 `tests/unit/algorithm/special_members_test.cpp`。

### 4.1 合法形态（应接受；std 与 cxx14 均通过）

| # | 用户可调用体形态 | 调用的算法 | std/C++14 | cxx14/C++98 | 判定 | 证据 |
|---|---|---|---|---|---|---|
| 8 | 引用成员比较器（拷贝赋值隐式删除） | sort / merge / inplace_merge / make_heap+sort_heap | 接受 | 接受 | A | `refmem_sort/merge/inplace_merge/heap`；`SpecialTest.ComparatorWithReferenceMember` |
| 9 | 引用成员一元谓词（拷贝赋值隐式删除） | find_if / count_if / partition / for_each | 接受 | 接受 | A | `refmem_findif`；`SpecialTest.PredicateWithReferenceMember` |
| 10 | const 数据成员比较器（拷贝赋值隐式删除） | sort / minmax | 接受 | 接受 | A | `constmem_sort/constmem_minmax`；`SpecialTest.ComparatorWithConstMember` |
| 11 | 显式删除拷贝赋值（保留拷贝构造） | sort / partition / for_each / merge / set_union / heap | 接受 | 接受 | A | `noassign_*`；`SpecialTest.ComparatorWithDeletedCopyAssignment`/`HeapAlgorithmsCopyOnlyComparator`/`MergeAndSetAlgorithmsComparatorCopies` |
| 12 | 无默认构造比较器/谓词/生成器 | sort / count_if / min_element / generate | 接受 | 接受 | A | `nodefault_pred/nodefault_sort`；`SpecialTest.FunctorsWithoutDefaultConstructor` |
| 13 | 非 const `operator()` 比较器 | sort | 接受 | 接受 | A | `SpecialTest.MutableCallOperatorComparator` |
| 14 | 函数指针比较器 | sort / lower_bound | 接受 | 接受 | A | `SpecialTest.FunctionPointerComparator` |
| 15 | 右值临时比较器 | sort / minmax | 接受 | 接受 | A | `SpecialTest`/矩阵 |
| 16 | 按值传参语义：左值 functor 原对象不被调用；`for_each` 返回副本状态可观察；`generate` 复制生成器原对象状态不变 | for_each / count_if / generate | 一致 | 一致 | A | `SpecialTest.FunctorStateIsolationByValue`/`GeneratorStateIsolationByValue` |

### 4.2 访问控制/删除形态（应拒绝；std 与 cxx14 均拒绝）

| # | 用户可调用体形态 | std/C++14 | cxx14/C++98 | cxx14/C++14 档 | 判定 | 证据 |
|---|---|---|---|---|---|---|
| 17 | 私有 `operator()` 比较器 | 拒绝 | 拒绝 | 拒绝 | A | `privatecall_sort`（三档 FAIL） |
| 18 | 私有拷贝构造比较器（按值传参） | 拒绝 | 拒绝 | 拒绝 | A | `privatecopy_sort`（三档 FAIL） |
| 19 | 受保护拷贝构造比较器 | 拒绝 | 拒绝 | 拒绝 | A | `protectedcopy_sort`（三档 FAIL） |
| 20 | 私有析构比较器（算法需销毁副本） | 拒绝 | 拒绝 | 拒绝 | A | `privatedtor_sort`（三档 FAIL） |
| 21 | `explicit` 拷贝构造比较器（按值复制初始化不考虑 explicit） | 拒绝 | 拒绝 | 拒绝 | A | `explicitcopy_sort`（三档 FAIL） |
| 22 | `_Temporary_buffer` 拷贝 | 拒绝 | 拒绝 | 拒绝 | A | `tempbuf_copy_negative`（三档 FAIL） |

### 4.3 已知差异（登记，不修）

| # | 差异 | std/C++14 | cxx14/C++98 与 C++14 档 | 判定 | 证据 |
|---|---|---|---|---|---|
| 23 | 非 CopyConstructible 的 `F(F&)` 比较器 + 非 const 左值实参 | **拒绝**（内部复制需 const&/右值；C++14 要求 CopyConstructible） | **接受**（只从非 const 左值复制） | **P2（更宽松，多接受）** | `nonconstcopy_sort_lvalue`（std F / cxx14 P） |
| 24 | `cxx14::ref(comp)` 作为比较器（`comp` 无 `result_type`） | 接受（std::ref） | **拒绝**（`reference_wrapper::operator()` 按弱结果类型返回 void → 无法转 bool） | **P1/B（functional 契约 #17 弱结果 B）** | `refwrap_const_less`/`refwrap_mutable_less`（std P / cxx14 F）；带 `result_type` 的比较器与函数指针 `ref` 均接受（`T_RESULT`/`T_MUTABLE_RESULT`/`T_FN`） |
| 25 | `for_each`/`generate` 的 move-only 右值可调用体（C++14 `MoveConstructible`） | 接受（右值 move） | C++98 目标档：**不可表达**（`&&`/移动语义缺失，探针 c98 语法失败）；C++14 语言档：接受 | **P1/B（移动语义族，登记 1.1.4）** | `moveonly_foreach_rvalue`/`moveonly_generate_rvalue`（std P / c98 F / c14 P） |
| 26 | move-only 比较器/谓词右值用于 `sort`/`count_if` | 拒绝（需 CopyConstructible） | 拒绝（三档 FAIL） | A（否定，与 std 同） | `moveonly_sort_rvalue`/`moveonly_countif_rvalue` |

## 5. P0 判定依据

- **删除/私有接口公开可调用**：算法模块无公开类；`_Temporary_buffer` 拷贝构造/赋值 private 未定义且外部拷贝被拒（§3 #1–#2）；C++14 弃用接口（`random_shuffle` 等）不提供（既有负向 11/11 PASS）。
- **move-only 可拷贝**：算法模块不定义对象类型；用户 move-only 比较器不会被算法「变成可拷贝」——按值传参在 C++14 需 CopyConstructible（`sort`/`count_if` 对 move-only 拒绝，§4.3 #26）；`for_each`/`generate` 的 MoveConstructible 右值用法为 C++98 语言边界（§4.3 #25，B）。
- **`=default` 改变 trivial/aggregate**：algorithm 无公开类；`_Temporary_buffer` 非聚合、不可默认构造（与 GCC 内部类同形）；用户 functor 的 trivial/aggregate 由用户定义，算法按值复制不改变其属性。
- **访问控制失效**：私有 `operator()`/拷贝构造/受保护拷贝/私有析构/`explicit` 拷贝均被拒（§4.2）；内部 `__` 保留名可见为既有政策（P2，与 libstdc++ 同策略）。
- **合法特殊成员形态可用**：引用成员、const 成员、删除拷贝赋值、无默认构造、非 const `operator()`、函数指针、右值比较器全部可用（§4.1）；C++14 标准要求的 CopyConstructible 形态无一缺失。
- **结论：P0 = 0；无需修改 `include/cxx14/algorithm/**`。**

## 6. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/algorithm/special_members_test.cpp` | 新增 | 比较器/谓词/生成器特殊成员与访问属性专项测试（11 TEST，纯 C++98，GLOB 自动注册，无 CMake 改动） |
| `docs/验证/1.1.3/algorithm.md` | 新增 | 本报告 |

`include/cxx14/algorithm/**` **无源码改动**（特殊成员/访问控制 P0 = 0）。

## 7. 验证记录（串行 `-j3`）

构建与测试（`/home/wpx/桌面/tmp/cxx14-113-build-algo`，g++ 15.2.0，Release，`-j3`）：

```text
cmake -S cxx14-113-worktrees/algo-bitset -B cxx14-113-build-algo -DCMAKE_BUILD_TYPE=Release  # OK
cmake --build cxx14-113-build-algo -j3                                                      # OK
ctest -j3 -R algorithm --output-on-failure                                                  # 20/20 PASS
ctest -j3                                                                                   # 288/288 PASS
```

门禁（worktree 根，只读检查）：

| 门禁 | 结果 |
|---|---|
| `python3 tools/test_purity.py --repo . --gate` | **PASS**（R1–R8 违规 0；新增 TU 仅聚合头、无平台/标准分支、无恒真断言） |
| `python3 tools/check_test_includes.py --repo .` | **PASS**（935 条 cxx14 include / 21 头，0 细头/detail） |
| `python3 tools/check_contract_refs.py --repo . --module algorithm` | **PASS**（契约行/标记对上；新增 TEST 带 `// CONTRACT:` 标记） |
| `python3 tools/run_negative_tests.py --repo . --module algorithm --jobs 2` | **11/11 PASS**（既有 D 类/不提供/越界等负向用例） |
| `python3 tools/check_license_headers.py --repo .` | **PASS**（803 文件，bad=0） |

属性探针（`/home/wpx/桌面/tmp/cxx14-113-probes/algorithm/`）：

```text
bash run_probes.sh   # SUMMARY fail=0（76/76 PASS；日志在 logs/）
```

探针要点：

- 25 个特殊成员/访问形态用例 × 3 档（std/C++14、cxx14/C++98、cxx14/C++14 档）
  按期望接受/拒绝，全部 PASS（已知 P2/B 差异以「当前观察行为」入表，若未来行为变化会报错提示复核）；
- 内部保留名 `cxx14::__lg(8)` 在 C++98 档可调用（P2 政策观察）；
- `_Temporary_buffer` 拷贝在 std 与 cxx14 三档均被拒（拷贝封印 A）。

## 8. 复现

```bash
# 构建与测试（桌面 tmp，串行 -j3）
cd /home/wpx/桌面/tmp
cmake -S cxx14-113-worktrees/algo-bitset -B cxx14-113-build-algo -DCMAKE_BUILD_TYPE=Release
cmake --build cxx14-113-build-algo -j3
ctest --test-dir cxx14-113-build-algo -j3 -R algorithm --output-on-failure
ctest --test-dir cxx14-113-build-algo -j3

# 属性探针（特殊成员/访问控制接受性矩阵三档 + 内部名观察）
cd /home/wpx/桌面/tmp/cxx14-113-probes/algorithm
bash run_probes.sh
```

## 9. 后续（写范围外）

1. **functional 模块（既有 B）**：`reference_wrapper::operator()` 弱结果类型（functional
   契约 #17）导致 `cxx14::ref(comp)` 对无 `result_type` 目标返回 void；算法侧按 B 登记，
   如需「`ref` 直接当比较器」需 functional 轮把弱结果替换为精确返回型（非本模块可修）。
2. **1.1.4（explicit/move-only 轮）**：`for_each`/`generate` 的 move-only 右值可调用体
   （§4.3 #25）随 tag 载体/移动语义统一处置。
3. 非 CopyConstructible 比较器的更宽松接受（§4.3 #23）属 C++14 要求 CopyConstructible
   之外的额外接受，可在 1.1.4「隐式转换/约束」轮评估是否收紧（当前不构成 P0）。
4. 本版无接口签名变化，无需重生成 `docs/API分析/api-surface/`。
