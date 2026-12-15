# runtime 组 A 类接口复审与 bug 修复（1.0.7 / task-33）

> 范围：`atomic` / `chrono` / `concurrency` / `error` / `smart_ptr` 五模块的全部 A 类差异行。
> 基线：main `42e4c40e`（1.0.6 完成态）；工作分支 `feat/107-a-runtime`。
> 逐行结论见同目录 [`runtime.csv`](runtime.csv)（439 行 = A 行全集，每行 `review_result/action/evidence` 均非空）。
> 复审方式：以 C++14 标准 + GCC 6.4 参考头（`third_party/gcc-6.4`）为口径，用「编译探针 + std 同 TU/双编译对拍 + 边界/负向测试 + 既有 59 项 runtime CTest」四层证据复核；C++98 inherited/forwarded 行只核对转发与实体同一性。

## 1. 复审口径

| 维度 | 检查内容 |
|---|---|
| 命名/可见性 | 公开名拼写、命名空间、公开/私有封印、query 接口可见性 |
| 用法 | 构造形式（直接/拷贝/转换/allocator-extended/tag 载体）、调用形式、模板实参、重载选择 |
| 参数 | 类型、顺序、默认实参、SFINAE 约束、`const&` vs `&&` 形变 |
| 返回 | 返回类型（含 `future<T>::get` 的 `T`/`T&`/`void`、`const T&`）、返回值语义（旧值/新值/写入值） |
| 运行时效果 | 求值结果、回绕/截断/边界值、可见性、状态机（valid/broken/expired/owns_lock） |
| 异常 | 异常保证、`noexcept`→`throw()`、`terminate` 路径、`future_error` 错误码、抛出类型保持 |
| 并发/原子 | seq_cst 可见性、CAS 失败回写、互斥/条件变量握手、once 语义、引用计数 |
| 其他 | `const`/`volatile` 限定符、ODR（`ratio::num/den`、`clock::is_steady`）、`constexpr` 形变 |

判定：`PASS`（A 等价，无需动作）/ `FIXED`（发现实现 bug，修复后仍 A）/ `DOWNGRADE-B`（不能等价，降 B 并登记，不得继续标 A）。

## 2. 统计结论

A 行全集 **439** = `classification/runtime.csv` 的 438 条 `class=A` 行 + 1.0.5 升级行（runtime.csv 数据行 1126 `is_error_condition_enum`，b-actions `upgrade=是`）。

| 模块 | 复审 A 行 | PASS | FIXED | DOWNGRADE-B | 复审后 A | 复审后 B |
|---|---:|---:|---:|---:|---:|---:|
| atomic | 106 | 106 | 0 | 0 | 106 | 0 |
| chrono | 84 | 83 | 0 | 1 | 83 | 1 |
| concurrency | 114 | 95 | 6 | 13 | 101 | 13 |
| error | 91 | 91 | 0 | 0 | 91 | 0 |
| smart_ptr | 44 | 44 | 0 | 0 | 44 | 0 |
| **合计** | **439** | **419** | **6** | **14** | **425** | **14** |

- 覆盖率：439/439 行有 `review_result`；无未审行、无未知分类。
- 复审后 A 类从 439 → **425**（降 B 14 行）；B 类新增 14 行，全部有边界原因与可复现证据。
- 修复实现 bug 4 类（6 条 A 行受益），全部补负向测试锁定。

## 3. 发现并修复的 bug（concurrency 拷贝封印不完整，4 类 / 6 行）

1.0.3 分类对「reference `= delete` → 本库 private 未定义声明」的行统一判 A（编译期拒绝语义等价）。本轮复审用编译矩阵逐类验证时发现：**若类只封印了拷贝构造而未封印拷贝赋值，编译器仍会隐式生成公开拷贝赋值**（`using _Ops::operator=` 引入的 tag 赋值不属于拷贝赋值，不抑制隐式生成），于是 `a = b;` 可编译——与 C++14 std 的 `= delete` 不一致，且会静默共享状态/浅拷贝锁句柄。

| # | 类 | 修复前症状（本机 g++ 15.2 / `-std=c++98`） | 修复 | 负向测试 |
|---|---|---|---|---|
| BUG-CONCURRENCY-003 | `promise<T>` / `promise<T&>` / `promise<void>` | `promise<int> a, b; a = b;` 编译通过（隐式拷贝赋值复制两个 `shared_ptr`，两个 promise 共享共享状态）；std C++14 为 deleted | `include/cxx14/concurrency/future.hpp` 三形态补 `promise &operator=(const promise &);` private 未定义 | `tests/negative/concurrency/neg_promise_copy_assign.cpp`（PASS） |
| BUG-CONCURRENCY-004 | `packaged_task<R(Args...)>` 0~8 元九特化 | `packaged_task<int()> a, b; a = b;` 编译通过；std deleted | 九特化补 `packaged_task &operator=(const packaged_task &);` private 未定义 | `neg_packaged_task_copy_assign.cpp`（PASS） |
| BUG-CONCURRENCY-005 | `unique_lock<Mutex>` | `unique_lock<mutex> a(m), b(m); a = b;` 编译通过（浅拷贝 `_M_device`/`_M_owns`）；std deleted | `include/cxx14/concurrency/mutex.hpp` 补 `unique_lock &operator=(const unique_lock &);` private 未定义 | `neg_unique_lock_copy_assign.cpp`（PASS） |
| BUG-CONCURRENCY-006 | `shared_lock<Mutex>` | 同 unique_lock；std deleted | `include/cxx14/concurrency/shared_mutex.hpp` 补 `shared_lock &operator=(const shared_lock &);` private 未定义 | `neg_shared_lock_copy_assign.cpp`（PASS） |

- 影响 A 行：runtime.csv row 325、1109、1112、1191、1193、1194 —— 修复前这些行「private 封印 A 等价」的判据不成立，修复后成立（`review_result=FIXED`）。
- 回归证据：修复前后编译矩阵（`cxx14` 通过 → 拒绝；std 全程拒绝）；`tests/negative/concurrency` 由 21 条增至 **25 条，全部 PASS**；既有 runtime CTest 59 项全绿（见 §6）。
- 未改语义：tag 移动赋值/构造仍可用（`unit/concurrency/{promise,packaged_task,lock,thread}_test.cpp` 的 tag 移动/交换用例全绿）。

> 同类复核：`thread`/`mutex`/`condition_variable`/`once_flag`/`lock_guard`/`error_category`/`atomic*`/`unique_ptr`/`default_delete`/`shared_future`/`shared_ptr`/`weak_ptr`/`future` 的拷贝构造/赋值矩阵均已逐类验证（§5.3），其中 `future` 的「公开 auto_ptr 风格转移」是契约 #15 已登记的 B 边界（见 §4），非本次修复对象。

## 4. 降 B 登记（14 行，不得继续标 A）

| runtime.csv 行 | 模块 | 原判 | 降 B 理由 | 证据 |
|---|---|---|---|---|
| 1025 | chrono | A | `duration()` 默认构造：std `= default`（`rep` 不初始化，读取未定义），本库零初始化（`duration() : __r()`），属更确定的**非等价近似**；契约 chrono.md #11 早已登记 B | 探针 `duration<int> d; d.count()==0`；契约 #11 |
| 249 / 252 / 1065 | concurrency | A | future 拷贝构造：std `future(const future&) = delete`；本库是**公开 auto_ptr 风格转移**（`future.hpp:2423`），`future<int> b(a)` 编译并转移状态（C++98 return-by-value 需要）；契约 #15 B | 编译矩阵：`future<int>/<int&>/<void>` 拷贝 cxx14=OK / std=FAIL |
| 311 / 312 / 1103 | concurrency | A | future 拷贝赋值：std deleted；本库公开转移赋值（`future.hpp:2428`）；契约 #15 B | 编译矩阵：三种 future 形态拷贝赋值 cxx14=OK / std=FAIL |
| 294 / 298 / 300 / 302 | concurrency | A | `promise`/`packaged_task` allocator-extended **移动构造**（reference 形参 `&&`）：C++98 用 `const tag<...>&` 载体，源级需 `cxx14::move`、异常规范不同——b-actions runtime「concurrency-tag移动」既有 B 口径 | 探针：左值拷贝拒绝、仅 tag 形态可编译；b-actions/runtime.csv 家族 |
| 1061 | concurrency | A | `packaged_task<R(Args...)>` 变参类模板在 C++98 展开为 **0~8 元 9 个特化**（arity 上限 8），reference 无界变参，非等价；契约 #18 B、§9 arity 131 行 B 家族 | 头文件 9 个特化（`future.hpp:2915..`）；负向 `neg_packaged_task_nine_signature_args.cpp` |
| 888 | concurrency | A | `future::swap` 在 C++14 `[futures.unique_future]` **不存在**（GCC 6.4/ libstdc++ 15 均无，仅私有 `_M_swap`）；本库公开 `future::swap` 是非标准扩展（extra-audit 原「reference 漏采」判定有误） | `grep swap /usr/include/c++/15/future` 无 public member；`unit/concurrency/future_test.cpp:TagMoveSwapForms` 证明可用；按扩展保留 B |
| 897 | concurrency | A | `shared_future::swap` 在 C++14 `[futures.shared_future]` 同样不存在；本库公开 swap 为非标准扩展（同上，extra-audit 原判定有误） | `std::shared_future<int>` 无 swap（libstdc++ 15 编译失败实测）；按扩展保留 B |

> 降 B 后 `runtime.csv` 的 `class` 列标 B、`prior_class` 列保留原 A，便于 1.0.8 同步分类表与 b-actions。

## 5. 复审方法与对拍证据

### 5.1 编译探针（C++98 严格档：`-std=c++98 -pedantic-errors -Wall -Wextra -Werror -Wno-long-long -O2`）

| 探针 | 覆盖 | 结果 |
|---|---|---|
| `p_atomic.cpp` / `p_atomic2.cpp` | atomic 构造/默认零初始化/load/store/exchange/CAS 回写、fetch 返回旧值、`++/--`/复合赋值返回、bool/指针特化（含负增量、`const T*`）、`atomic_flag`、自由函数、43 别名、有符号回绕、`operator=` 返回值 | PASS |
| `p_chrono_tmpl.cpp` | C++98/C++14 双编译，54 行输出与 `std::chrono` **diff 为空**（ratio/duration 运算/比较/cast/转换/time_point/clock） | PASS |
| `p_chrono_diff.cpp` | 同一 TU 内 `std::chrono` vs `cxx14::chrono` 逐值对拍：8 组同 period 类型、6 组混合 period `common_type`、7 组 cast、ratio 四则、time_point | PASS |
| `p_odr.cpp` | `ratio::num/den`、`clock::is_steady` 取地址 ODR 链接 | PASS |
| `p_error_tmpl.cpp` | C++98/C++14 双编译输出 diff 为空（异常层级 catch/what、type_info、new_handler/nothrow、nested_exception、exception_ptr） | PASS |
| `p_error_diff.cpp` | 同一 TU 内对拍 78 个 errc 值/类别/消息、default_error_condition、code↔condition、`operator<`、exception_ptr | PASS |
| `p_sp_tmpl.cpp` | C++98/C++14 双编译输出 diff 为空（default_delete/unique_ptr/shared_ptr/weak_ptr/enable_shared_from_this/make/allocate/hash/owner_before/cast） | PASS |
| `p_conc_tmpl.cpp` | C++98/C++14 双编译运行输出一致（future/promise/shared_future/packaged_task/async/launch/uses_allocator/mutex/lock/cv/once_flag/thread，含 future_error 码值 3/4 与 category 名） | PASS（`future::swap` 为 cxx14 独有扩展，单独 cxx14 侧验证） |

> 探针位于 `/home/wpx/桌面/tmp/107a-probes/`（按纪律只使用桌面 tmp，不作为仓库资产；关键结论已固化到 §4/§6 的测试与契约）。

### 5.2 边界/负向

- 新增 4 条负向（§3）；`tests/negative/concurrency` 25/25 PASS，全仓负向见 §6。
- 编译期拒绝矩阵（C++98 vs C++14 std，逐类验证「该拒绝的必须拒绝」）：mutex 族/condition_variable 族/once_flag/thread/lock_guard/unique_lock/shared_lock/promise 三形态/packaged_task 九形态/atomic/atomic_flag/error_category/unique_ptr 拷贝与赋值——修复后与 std 全部一致；`future` 按契约 #15 为已登记 B（可拷贝转移）。
- 运行时边界：atomic 有符号回绕、chrono cast 负数截断/混合 period、error 全 errc 映射、smart_ptr 引用计数/别名/owner 序、concurrency 状态机（valid/broken/expired/owns_lock）与 future_error 错误码。

### 5.3 运行时效果对拍

- 探针输出与 std 逐行 diff 为空（§5.1）；concurrency 双编译运行输出一致（除 `hw_concurrency` 与 cxx14 独有 `future::swap`）。
- `future_error` 错误码/类别名与 std 一致：`no_state=3`、`broken_promise=4`、`future` category。

## 6. 测试与门禁

| 门禁 | 命令 | 结果 |
|---|---|---|
| runtime CTest（unit/regression/integration + C++14 模式自足） | `ctest -j2 -R 'cxx14_test_(unit_(atomic|chrono|concurrency|error|smart_ptr)_|integration_(chrono_thread|daily_error_chain|error_future|xintegration_chrono_atomic|xintegration_error_future)|regression_(concurrency|error|smart_ptr)_|unit_cxx14_selfsuff_test_(atomic|chrono|concurrency|error|smart_ptr))'` | **59/59 PASS**（修复前后各一次；含 4 项 cxx14_timing 单线程口径） |
| 负向用例（全仓） | `python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 1 --gate` | **281/281 PASS**（FAIL 0） |
| 契约对账 | `python3 tools/check_contract_refs.py --repo .` | **PASS**（23 项，FAIL 0；无幽灵标记） |
| tools pytest | `python3 -m pytest tools/tests -q` | **1309 passed** |
| tools 覆盖率 100% | `python3 -m pytest tools/tests --cov=tools --cov-branch --cov-config=tools/tests/coverage.ini --cov-fail-under=100` | **100%（行 7894/7894、分支 2938/2938，Missing 0）** |
| tools_audit | `python3 tools/tools_audit.py --repo . --gate` / `--profile tests --gate` | **PASS ×2**（PMD-lite 0 违规、CPD 0 重复块、例外 0） |
| 布局/纯度/平台/层 | `tools/check_layout.py`、`tools/check_test_includes.py`、`tools/test_purity.py --gate`、`tools/platform_guard.py --gate`、`tools/layer_guard.py --gate` | **全部 PASS**（158 头布局；834 include/21 允许头；8/10/10 项 FAIL 0；层违规 0/悬空 0） |
| API 清单完整性 | `python3 tools/api_inventory_gate.py --repo . --out-dir <tmp>` | **GATE PASS**（私有新增声明不影响公开面清单） |
| 全量 cmake build + ctest | `cmake --build <build> -j2` + `ctest -j2` | **构建 241/241 目标成功；ctest 241/241 PASS** |
| 三机验证（ubuntu26/win11/macarm） | 由 task-13/task-6 统一执行 | 本任务不含三机范围 |

## 7. 契约与文档更新

- `docs/test-contract/concurrency.md`：§3 负向清单 17→**25 条**（补齐 arity/公开面收缩 6 条 + 新增 4 条拷贝赋值封印）；新增 **§10 1.0.7 A 类复审修复**（4 类 bug 的症状/修复/负向证据 + copy 封印与 tag 移动 B 口径）。
- `docs/test-contract/{atomic,chrono,error,smart_ptr}.md`：新增 1.0.7 A 复审小节（结论/对拍证据/无代码改动），chrono 标注 row 1025 降 B 与契约 #11 对齐。
- 分类表 `classification/runtime.csv` 为 1.0.3 冻结口径，本任务**未改动**；1.0.7 的复核结论以本目录 `runtime.csv` 为准，建议 1.0.8 同步分类表/b-actions（14 行 A→B、6 行 FIXED 证据），并在 extra-audit 更正 `future::swap`/`shared_future::swap` 的「标准成员」判定。

## 8. 复现

```bash
# 1) 构建并运行 runtime 测试（-j2，串行执行）
cmake -S . -B /home/wpx/桌面/tmp/107a-build -DCMAKE_BUILD_TYPE=Release
cmake --build /home/wpx/桌面/tmp/107a-build -j2
ctest --test-dir /home/wpx/桌面/tmp/107a-build -j2 -R 'cxx14_test_(unit_(atomic|chrono|concurrency|error|smart_ptr)_|...)'

# 2) 负向用例
python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 1 --gate

# 3) 契约/布局/纯度/平台/层/tools 门禁
python3 tools/check_contract_refs.py --repo .
python3 tools/check_layout.py --repo .
python3 tools/check_test_includes.py --repo .
python3 tools/test_purity.py --repo . --gate
python3 tools/platform_guard.py --repo . --gate
python3 tools/layer_guard.py --repo . --gate
python3 -m pytest tools/tests -q
python3 tools/tools_audit.py --repo . --gate
```

## 9. 结论

- runtime 组 439 条 A 行全部完成逐行复审并给出证据；**425 条保持 A**（其中 6 条在修复实现 bug 后成立），**14 条依法降 B**（future 拷贝转移 6、tag 移动 4、packaged_task 变参 1、future/shared_future 扩展 swap 2、duration 默认构造 1）。
- 发现并修复 4 类真实实现 bug（concurrency 拷贝赋值封印缺失），全部补负向测试锁定；未发现 atomic/chrono/error/smart_ptr 实现 bug。
- 未修改 1.0.4/1.0.5 已实现的 A 语义；未把近似项继续标 A。
