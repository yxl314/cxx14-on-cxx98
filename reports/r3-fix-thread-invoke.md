# 第三轮 A 类修复：thread 不支持成员函数指针（INVOKE 语义缺失，A-THREAD-W2-001）

| 项 | 内容 |
|---|---|
| 任务 | task-215（第三轮 A 类能力缺陷 B6 / P2） |
| 工作树 / 分支 | `/home/wpx/桌面/tmp/cxx14/wt-r3-fix-thread` / `r3/fix-thread` |
| 基线 | v6 `79e493f`（与并发 hunter 的 task-213 隔离，不引入 e74badc 改动） |
| 改动 | `detail/platform/support/callable_invoke.hpp`（9 个 `_M_invoke` 改 INVOKE 分派）；新增 `thread_invoke_callable_test.cpp`（12 用例）+ `neg_thread_pmf_wrong_arg.cpp`；文档 2 处 |
| 判定 | **A 类缺陷已修**：修前 PMF/PMD thread 构造硬编译失败 → 修后 g++/clang/ASan/TSan 全绿；并发 24/24 TU PASS |

## 1. 缺陷与复现（红）

`std::thread` 按 [thread.thread.class] 30.3.1 等价于 `INVOKE(decay-copy(f), decay-copy(args)...)`；
INVOKE 必须支持函数指针、函数对象、`bind` 结果、`reference_wrapper`、**成员函数指针（PMF）**、
**成员数据指针（PMD）**。修复前实测矩阵（v6 `79e493f`，与 lead 独立复核一致）：

| 可调用对象形态 | std::thread | cxx14::thread（修前） |
|---|---|---|
| 函数指针 `&free_fn` | ✅ | ✅ |
| 函数对象 `functor` | ✅ | ✅ |
| `bind(&C::mf, &c)` 结果 | ✅ | ✅ |
| `ref(functor)` | ✅ | ✅ |
| **PMF `&C::mf` + `&c`** | ✅ | **❌ 编译失败** |
| **PMF 带参 `&C::mf1, &c, 3`** | ✅ | **❌** |
| **PMD `&C::data` + `&c`** | ✅ | **❌** |

修前最小复现（`g++ -std=c++98 -Wall -Wextra -pedantic`）：
```
$ g++ -std=c++98 -I src/include repro_pmf.cpp        # rc=1
src/include/cxx14/detail/platform/support/callable_invoke.hpp:90:11:
  error: expression cannot be used as a function
  required from cxx14::thread::_State_impl<_Bound>::_M_run()
    (thread.hpp:342) -> _M_bound._M_invoke();
```
内部不一致证据：`future`/`async`/`packaged_task`/`call_once` 走 `_M_invoke_result()` →
`cxx14::invoke(...)`，PMF 本就可用（实测 `async(&C::mf,&c)` ✅）；**只有 thread 复用
`_M_invoke()`**，而它直接调用 `_M_fn(args...)`。

**根因**：`callable_invoke.hpp` 中 `_Bound_call::_M_invoke()` 的 0~8 元共 9 个特化绕过
`cxx14::invoke`，对 PMF/PMD 直接 `_M_fn (...)` 调用 → 类型错误。契约 `concurrency.md` row 1
（thread 构造族）标 A 且无该边界登记 → **A 类（能力缺陷），非文档化 B 边界**。

## 2. 修复（9 个 `_M_invoke` 统一走 INVOKE）

`_M_invoke()` 与 `_M_invoke_result()` 统一分派：

```cpp
// 修前（0 元示例）: _M_invoke () { _M_fn (); }
// 修后（0..8 元全部）:
void _M_invoke () { cxx14::invoke (_M_fn); }                       // 0 元
void _M_invoke () { cxx14::invoke (_M_fn, _Unwrap_arg<...>::_M_get (_M_a0)); } // 1 元
... // 0..8 元共 9 个特化，实参解包方式与 _M_invoke_result 完全一致
```

- `cxx14::invoke`（`functional/invoke.hpp`，0..8 元重载）负责 INVOKE 分派：普通
  callable 直接调用；`reference_wrapper` 解引用；PMF 按 `(obj.*pmf)` / `(ptr->*pmf)` 分派；
  PMD 求值返回成员值；返回值丢弃（thread 语义）。
- **异常语义不变**：`_M_invoke()` 不捕获任何异常，线程例程（`thread.hpp` 的
  `execute_native_thread_routine`）捕获后 terminate —— 与修复前/`std::thread` 一致。
- 改动范围仅本头（thread 专用路径）；`future`/`function`/`bind` 未改。

## 3. 绿（修后证据）

| 检查 | 结果 |
|---|---|
| PMF/PMD 最小编译复现（g++15 `-std=c++98 -Wall -Wextra -pedantic`） | **rc=0，0 告警**；运行副作用正确（c.data==3） |
| clang++ 同口径 | rc=0，0 告警；运行 rc=0 |
| ASan（`detect_leaks=1`）同一复现 | **0 error / 0 leak** |
| TSan 干净复现（**每线程独立对象**避免探针自身竞态） | **0 TSan warning**，rc=0 |
| 新回归 `thread_invoke_callable_test`（12 用例） | **12/12 PASS** |
| 并发相关 `ctest -R concurrency`（24 个 TU，含 selfsuff/integration/atomic 相关） | **24/24 PASS** |
| 新增负向 `neg_thread_pmf_wrong_arg.cpp`（PMF 缺 int 实参） | 仍**编译失败**且错误匹配 NEG-EXPECT（不得被万能入口吞掉） |
| 全量负向套件 | **235/235 PASS**（v6 234 + 本任务新增 1） |
| 并发构建告警 | **0 warning** |

## 4. 新增回归

`src/tests/unit/concurrency/thread_invoke_callable_test.cpp`（12 用例，全部 join 后断言副作用，
基于 join 的 happens-before，无数据竞争）：
1. `FreeFunctionPointer` / `FreeFunctionPointerNoArgs`；2. `Functor`；3. `ReferenceWrapper`；
4. `BindResult`；5. `BindWithRefArgument`；6. `MemberFunctionPointer`；
7. `MemberFunctionPointerWithArgs`；8. `MemberFunctionPointerViaReferenceWrapper`；
9. `MemberDataPointer`（PMD 只读取不修改）；10. `MemberDataPointerViaReferenceWrapper`；
11. `AsyncMemberFunctionPointerUnchanged`（`_M_invoke_result` 路径重保真，无回归）。

`src/tests/negative/concurrency/neg_thread_pmf_wrong_arg.cpp`：PMF 参数不匹配仍拒绝（NEG-EXPECT 匹配）。

## 5. 文档同步

- `docs/test-contract/concurrency.md` row 1（thread 构造族）测试证据补
  `thread_invoke_callable_test.cpp`（INVOKE 全形态 + async 回归）；
- `docs/cxx14兼容说明.md` thread 行补「调用形态按 INVOKE 语义：函数指针/函数对象/bind/
  reference_wrapper/PMF/PMD 全支持」；
- `callable_invoke.hpp` 头注释说明 `_M_invoke` = INVOKE 丢弃返回值调用。

## 6. 结论

- **A-THREAD-W2-001 已修复**：`cxx14::thread` 构造现在与 `std::thread` 一致，支持
  INVOKE 全部可调用对象形态（含成员函数指针 / 成员数据指针）；仅 `_M_invoke()` 单点改动，
  future/async/function/bind 无回归；异常语义保持 terminate。
- 红→绿可复现：修前 PMF/PMD TU 编译失败（`expression cannot be used as a function`）
  → 修后 g++/clang/ASan/TSan 全绿，并发 24/24 TU + 负向 235/235 PASS。
- 工作树 `wt-r3-fix-thread` 基于 v6 `79e493f`，未引入 e74badc 等其它并发改动；不 push、不动 main。
