# concurrency 模块 · 1.1.1 属性审计报告（const / volatile / mutable）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.1 / **const / volatile / mutable** |
| 模块 | `concurrency`（`include/cxx14/concurrency/**` + `tests/unit/concurrency/**`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-111-worktrees/concurrency` / `ver111/concurrency` |
| 基线 | `11c465f3 cxx14_on_cxx98 1.1.0` |
| 参考 | vendored GCC 6.4 `<thread>`、`<mutex>`、`bits/std_mutex.h`、`<condition_variable>`、`<future>`、`<shared_mutex>`；仓库 API 面 `/docs/API分析/api-surface/{reference,target}.csv` |
| 结论 | **P0 = 1（已修复）**；P1 = 2（登记 B，后续轮次处置）；P2 = 2（文档/契约同步项）；const 对象 API、const 成员、const 参数绑定、mutable 语义审计完成 |
| 验证 | 全量构建 537 目标 + `ctest -j4` **248/248 通过**（含新增 const 回归 10 TEST）；g++/clang++ 严格档 `-std=c++98/-std=c++14 -pedantic-errors -Wall -Wextra -Werror` 0 告警 |

## 1. 范围与方法

- 审计对象：`thread`、`thread::id`、`this_thread`、四族 mutex、`lock_guard`/`unique_lock`/锁标签/`lock`/`try_lock`、`once_flag`/`call_once`、`condition_variable(_any)`、`shared_timed_mutex`/`shared_lock`、`future`/`shared_future`/`promise`/`packaged_task`/`async`、`future_error`/`future_errc`/`future_status`/`launch`/`cv_status`。
- 方法：
  1. 逐成员比较 const/volatile/`mutable` 与 const 形参/返回类型：vendored GCC 6.4 头 + 仓库 `api-surface/reference.csv`（std）vs `target.csv`（cxx14），归一化后做 qualifier/参数 const 差量；
  2. 正向编译探针：C++14 std 与 cxx14 各编译同一份「const 对象/const 引用必须可调用」矩阵；
  3. 正向运行探针：const 对象 API 的真实线程/共享状态语义；
  4. `mutable` 语义：全模块 grep `mutable`/`const_cast`，逐个 const 成员检查是否修改成员；
  5. 修复后补回归测试并跑全量 ctest。
- 探针（只读资产，位于桌面 tmp）：`/home/wpx/桌面/tmp/cxx14-probe-reports/probes/1.1.1-concurrency/`（`const_positive_*.{cpp,inc}`、`const_runtime_cxx98.cpp`、`out/`）。

## 2. 属性矩阵（const 对象 API）

| API / 位置 | C++14 属性 | C++98 现状 | 等级 | 证据 |
|---|---|---|---|---|
| `future<T>::valid/wait/wait_for/wait_until`（future.hpp `__basic_future`） | `const`（[futures.unique_future]） | 一致：`const` | — | 探针 `const_positive_cxx98.cpp` 编译通过；`const_runtime_cxx98` 运行通过 |
| `shared_future<T>::get() const`、`valid/wait/wait_for/wait_until const`（future.hpp） | `get() const` 返回 `const T&`（`T&` 形态返回 `T&`） | 一致（`_Shared_future_get_result` 保 const） | — | 同上；`ConstSharedFutureGetAndWait` |
| `thread::joinable()/get_id() const`（thread.hpp:356/366） | `const noexcept`（[thread.thread.member]） | 一致 `const` | — | `ConstThreadAndId` |
| `thread::id` 六比较 + `hash<thread::id>::operator() const`（thread.hpp） | 自由函数按值 + `operator() const noexcept` | 一致 | — | `ConstThreadAndId`（比较/哈希） |
| `unique_lock::owns_lock()/mutex()/operator bool const`（mutex.hpp:627-637） | 三者为 `const noexcept` | 一致（安全 bool 载体亦 `const`） | — | `ConstLocks`；std/cxx14 编译对拍 |
| `shared_lock::owns_lock()/mutex()/operator bool const`（shared_mutex.hpp:432-442） | 同上 | 一致 | — | `ConstLocks` |
| `packaged_task::valid() const`（future.hpp `_Packaged_task_ops`） | `const noexcept`（[futures.task]） | 一致 | — | `ConstPackagedTaskValid` |
| `future_error::code()/what() const`（future.hpp:189/194） | `const noexcept`（[futures.errors]） | 一致 | — | `ConstFutureErrorAccessors` |
| `cv_status`/`future_status`/`launch`/`future_errc` 的 `operator _enum() const` | C++14 为 scoped enum（无成员函数） | 模拟类型：转换运算符 `const`，const 对象可比较/可作 switch 条件 | — | `ConstEnumWrappers`（switch/比较/位或） |
| `const` mutex 四族 / `condition_variable(_any)` / `promise` / `once_flag` | std 无 const 成员（加锁/通知/设置/执行均非 const） | 一致——const 对象可声明/析构，无可调用 API 缺失 | — | 源码对照 + 探针（无可调用 const API，不构成缺失） |
| const/non-const 重载对 | C++14 std 并发套件**无** const/non-const 对（不含引用返回的重载族） | 无缺失 | — | reference/target qualifier 差量为 0（§6.1） |
| 形参 const 绑定（`const&` 可绑定临时/const 实参） | 见 §1 对比 | 一致（`wait_for/until` 时间参数、`swap`、`async` 实参均 `const&`） | — | `const_positive_*` 编译通过；API 面 params 差量均为 C++11→C++98 载体替换，无 const 丢失 |
| `volatile` 成员/成员函数 | C++14 并发套件**无** volatile 限定接口 | cxx14 同样无；未发现需 `volatile` 的 const 成员 | — | 全模块 grep：无 `volatile` 成员函数；平台层 volatile 仅 atomic 实现（他模块） |
| `mutable` 成员 | 仅 `future` 拷贝转移需要逻辑 const 修改（见 P0） | 1.1.1 前用 `const_cast` 写回 const 源；已改为 `mutable __state_type _M_state` + `const _M_clear_state()` | **P0（已修）** | §3、§6.2 |

## 3. P0（已修复）：`future(const future&)` 通过 `const_cast` 写入 const 源对象（未定义行为）

- 位置：`include/cxx14/concurrency/future.hpp`
  - `__basic_future::_M_state`（原 `private: __state_type _M_state;`）
  - `__basic_future::_M_clear_state()`（原非 const）
  - `future<T>::future(const future&)`（原 `const_cast<future &>(__uf)._M_clear_state();`）
- C++14 属性：`future(const future&) = delete`（唯一 future 不可拷贝）。C++98 target 为 B 边界：`return-by-value`（`future<T> f = p.get_future();`）要求可访问 const& 拷贝构造，故保留“公开 auto_ptr 风格转移”（契约 `docs/test-contract/concurrency.md` 行 329）。
- 缺陷：转移动作（清空源共享状态）在 `const future&` 上进行，原实现用 `const_cast` 去掉 const 后写成员。源对象是**真 const 对象**时（例如 `const cxx14::future<int> cf(cxx14::move(f)); cxx14::future<int> g(cf);`）该写入是 UB；且 `const` 对象被“拷贝”时状态被修改，const 语义不自洽。
- 修复：把共享状态指针声明为 `mutable`（句柄交出所有权的**逻辑 const 修改**，C++98 表达 C++11 移动语义的唯一标准途径），`_M_clear_state()` 改 `const`，拷贝构造直接调用 `__uf._M_clear_state();`，删除 `const_cast`。
- 影响面：非 const 源的拷贝仍选同一构造并转移（既有契约/测试 `Future.CopyTransfersStateForCxx98Return` 不变）；const 源拷贝行为由“UB”变为“定义良好的逻辑转移（源 invalid）”，语义仍是 B 边界（std 为 deleted）。
- 回归：`tests/unit/concurrency/const_test.cpp`
  - `TEST(ConstConcurrency, CopyFromConstFutureIsWellDefinedTransfer)`
  - `TEST(ConstConcurrency, ClearedConstFutureThrowsNoState)`

## 4. P1 登记（B 边界 / 后续轮次处置，本轮不扩大改动）

| # | 问题 | 位置 | C++14 属性 | 现状 | 处置 |
|---|---|---|---|---|---|
| P1-1 | `future<T>` 拷贝构造公开可调用 | future.hpp:2426 | `= delete`（std 不可拷贝） | 公开 const&“转移”拷贝（C++98 return-by-value 约束；契约行 329 已登记 B） | **保留 B**；1.1.1 已消除其 const UB；移交 1.1.3（特殊成员/delete）与 1.1.4（move-only）评估是否可进一步收窄 |
| P1-2 | `launch` 位运算符对枚举值实参不完整：`~launch::async`、`launch::async ^ launch::deferred` 编译失败；`const launch l; l ^ launch::deferred` 二义 | future.hpp:210-281 | C++14 `enum class launch` + `operator&/\|/^/~(launch,launch)`（[futures.async]） | `launch::_enum` 到 int 的提升使内建候选胜出/二义；`&`/`\|` 有 `_enum` 追加重载，`^`/`~` 缺失 | 登记；属 1.1.4 explicit/隐式转换轮修复，本轮不越轮改动（证据 §6.3） |

## 5. P2（文档/契约同步，lead 汇总处理）

| # | 项 | 说明 |
|---|---|---|
| P2-1 | 契约行 329 的 const 侧补充 | `docs/test-contract/concurrency.md` 行 329 现写“拷贝转移、源变 invalid”，未区分 const 源；1.1.1 起 const 源拷贝同样定义良好地转移（mutable 逻辑状态）。契约文件不在本任务写范围，需汇总轮同步一句说明 |
| P2-2 | `mutable` 逻辑状态的契约可见性 | 头注释已写清（future.hpp `_M_state` 注释 + 拷贝构造注释）；`sizeof`/布局不变（`mutable` 不改变类型布局），`is_copy_constructible<future>` 仍为 true（B），需在 1.1.3 全库口径中统一表述 |

## 6. 证据

### 6.1 API 面对拍（const/volatile/ref 差量为 0）

对 `docs/API分析/api-surface/{reference,target}.csv` 的 concurrency 行按 qualname 归一并比较 `qualifiers`/`params` 的 `const`/`volatile`/`&`/`&&` token：

```text
reference 353 行 / target 431 行；qualifier 差量 39 行，
全部为 noexcept / constexpr / =default / =delete / C++11 右值引用→tag 载体差异；
const / volatile / & / && 差量 = 0。
```

结论：cxx14 的 **const 成员函数集合、const 形参集合与 vendored GCC 6.4 / C++14 std 完全一致**；本轮 P0 属实现内部 const 正确性，而非声明缺失。

### 6.2 const 正向编译/运行探针

```text
$ g++ -std=c++98 -I <worktree>/include -pthread -c -o /dev/null const_positive_cxx98.cpp   # 40 行 const API 矩阵
PASS（0 error）
$ g++ -std=c++14 -pthread -c -o /dev/null const_positive_std14.cpp                        # 同一矩阵 std oracle
PASS（0 error）
$ g++ -std=c++98 -I <worktree>/include -pthread -Wall -Wextra const_runtime_cxx98.cpp && ./a.out
const_runtime_cxx98: ALL PASS
```

覆盖：const `future` 等待族（值/`T&`/void）、const `shared_future` get 多次/引用形态、const `thread`/`thread::id`、const `unique_lock`/`shared_lock`（owns_lock/safe-bool/mutex）、const `packaged_task::valid`、const `future_error`、const 枚举模拟类型。

### 6.3 `launch` 运算符缺口（P1-2 证据）

```text
$ g++ -std=c++98 -I <worktree>/include -c lc2.cpp   # launch::async ^ launch::deferred
error: invalid conversion from 'int' to 'cxx14::launch::_enum' [-fpermissive]
$ g++ -std=c++98 -I <worktree>/include -c lc.cpp    # const launch l; l ^ launch::deferred
error: ambiguous overload for 'operator^' (operand types are 'const cxx14::launch' and 'cxx14::launch::_enum')
$ g++ -std=c++98 -I <worktree>/include -c lc.cpp    # ~launch::async
error: invalid conversion from 'int' to 'cxx14::launch::_enum' [-fpermissive]
```

C++14 std 侧两者合法（`std::launch` 是 scoped enum，内建 `^`/`~` 不参与）。

### 6.4 mutable/const_cast 审计

```text
$ grep -rn 'const_cast' include/cxx14/concurrency   # 修复后：0 处
$ grep -rn 'mutable'    include/cxx14/concurrency   # 1 处：__basic_future::_M_state（本轮新增）
```

所有 const 成员核对：`future::valid/wait*/_M_get_result`（只读 `_M_state` 句柄；pointee 非 const 与 GCC 6.4 同形）、`shared_future::get`、`hash<thread::id>::operator()`、两把锁的 const 成员、`thread::joinable/get_id`、`future_error::code/what`、枚举模拟类型 `operator _enum` —— 除已修 P0 外无 const 成员修改成员。

## 7. 新增测试（`tests/unit/concurrency/const_test.cpp`，10 TEST）

| TEST | 覆盖 |
|---|---|
| `ConstFutureWaitFamily` | const future valid/wait/wait_for/wait_until |
| `ConstFutureRefAndVoidWaitFamily` | const `future<T&>`/`future<void>` 等待族与引用返回 |
| `ConstSharedFutureGetAndWait` | const shared_future get 多次、`<T&>` 可写引用 |
| `ConstThreadAndId` | const thread joinable/get_id；const thread::id 六比较 + hash |
| `ConstLocks` | const unique_lock/shared_lock owns_lock/safe-bool/mutex |
| `ConstPackagedTaskValid` | const packaged_task::valid |
| `ConstFutureErrorAccessors` | const future_error::code/what（broken_promise） |
| `ConstEnumWrappers` | const future_status/cv_status/launch/future_errc：比较、switch、位或/位与 |
| `CopyFromConstFutureIsWellDefinedTransfer` | **P0 回归**：真 const future 拷贝合法转移 |
| `ClearedConstFutureThrowsNoState` | 转移后 const 源 invalid，wait 族抛 `future_error(no_state)` |

## 8. 验证结果（Ubuntu，g++ 15.2）

```text
$ cmake -S <worktree> -B /home/wpx/桌面/tmp/cxx14-111-build-concurrency -G Ninja -DCMAKE_BUILD_TYPE=
$ cmake --build /home/wpx/桌面/tmp/cxx14-111-build-concurrency -j4
[537/537] Linking CXX executable ...
$ ctest --test-dir /home/wpx/桌面/tmp/cxx14-111-build-concurrency -j4
100% tests passed, 0 tests failed out of 248
  cxx14_test_unit_concurrency_const_test ........................ Passed
  cxx14_test_unit_concurrency_future_test ....................... Passed
（cxx14_module_concurrency 17 tests 全通过）
```

严格档（GCC 与 Clang，cxx14 头 + 本模块）：

```text
$ g++     -std=c++98  -pedantic-errors -Wall -Wextra -Werror -I include -pthread -c strict.cpp  # 0 warning
$ g++     -std=c++14  -pedantic-errors -Wall -Wextra -Werror -I include -pthread -c strict.cpp  # 0 warning
$ clang++ -std=c++98  ...（同上）0 warning
$ clang++ -std=c++14  ...（同上）0 warning
```

## 9. 后续轮次交接

- 1.1.3（特殊成员/delete/访问控制）：`future` 拷贝构造公开性（B，返回语义所迫）与契约 329 的最终表述。
- 1.1.4（explicit/隐式转换）：`launch` 位运算符枚举实参缺口（P1-2）及 scoped-enum 模拟的隐式 int 转换边界。
- 1.1.5（noexcept/throw）：本模块 noexcept 现状与 vendored GCC 6.4 一致（含 `condition_variable::wait` 等 GCC 参考实现自身的 noexcept 口径），本轮未改。
