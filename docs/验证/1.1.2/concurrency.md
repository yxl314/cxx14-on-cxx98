# concurrency 模块 · 1.1.2 属性审计报告（ref 限定 / 左右值调用）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.2 / **ref 限定（`&`/`&&`、const&/const&& 边界）** |
| 模块 | `concurrency`（`include/cxx14/concurrency/**` + `tests/unit/concurrency/**`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-112-worktrees/concurrency` / `ver112/concurrency`（基于 1.1.1 tag） |
| 基线 | 1.1.1（`b232d8dd`） |
| 参考 | vendored GCC 6.4 `<thread>`/`<mutex>`/`<condition_variable>`/`<future>`/`<shared_mutex>`（C++14 分支）；本库 move/tag/rvalue 载体契约（docs/test-contract/move.md） |
| 结论 | **P0 = 1（已修复）**：`future` 的 const 左值/const 右值可被转移（C++14 `future(const future&)=delete` 明确禁止）。改用 auto_ptr_ref 惯用法后 **const future 转移在编译期拒绝**，同时 `future<int> f = p.get_future();`（return-by-value）保持可用。P1/B = 5 项登记；P2 = 2 项（契约/文档同步、测试口径） |
| 验证 | 全量构建 + `ctest -j4` **268/268 通过**（新增 `concurrency_ref_test` 6 TEST；1.1.1 `const_test` 相关断言按新边界更新）；负向 concurrency 26/26 PASS；g++/clang++ 严格档 0 告警 |

## 1. 审计口径与关键事实

- **C++14 std 并发套件没有 `&`/`&&` ref-qualified 成员**：逐头 grep vendored GCC 6.4 `<thread>`/`<mutex>`/`bits/std_mutex.h`/`<condition_variable>`/`<future>`/`<shared_mutex>`，ref-qualified 成员数为 **0**。因此本模块不存在“ref 限定被忽略”的声明缺失（N/A）；本轮的 ref 语义全部落在**C++98 载体（tag/rvalue）映射下的左/右值调用边界**。
- C++14 的 const&/const&& 边界在并发套件里体现为：`future` 不可拷贝/不可从 const 转移、`shared_future` 可拷贝（const&/const&& 都走拷贝）、其余 move-only 类型（thread/锁/promise/packaged_task）const 源不可构造。1.1.2 之前只有 `future` 偏离该边界。
- 方法：
  1. 逐类比对 C++14 语义与 cxx14 载体：`x = p.get_future()`（prvalue）、`return future(...)`、`T x(cxx14::move(y))`、`x = cxx14::move(y)`、`const T&`/`cxx14::move(const T&)`；
  2. 探针矩阵：同一用例分别以 C++14 std（oracle）与 cxx14（`-std=c++98`）编译；对照 1.1.1 与 1.1.2 两个 worktree；
  3. 编译期边界用 `is_constructible/is_copy_constructible` 对拍 std；
  4. 运行探针验证转移语义（源 invalid、目标 get、shared_future 多次 get）。
- 探针（只读资产，桌面 tmp）：`/home/wpx/桌面/tmp/cxx14-probe-reports/probes/1.1.2-concurrency/`（`cases/*`、`run_matrix.sh`、`out/ref_matrix.txt`、`fut_after.cpp`）。

## 2. P0（已修复）：`future` 的 const 左值 / const 右值可被转移

- 位置：`include/cxx14/concurrency/future.hpp`（`future<_Res>` 构造函数族）。
- C++14 属性：`future(const future&) = delete`；`future(future&&)` 只能绑定非 const 右值 ⇒ **const future 既不可拷贝也不可移动**（`future<int> g(cf)`、`future<int> g(std::move(cf))` 均 ill-formed）。
- 1.1.1 现状（缺陷）：为满足 C++98 return-by-value，`future` 保留了公开 `future(const future&)` auto_ptr 风格转移 ⇒ `const future` 左值/`const&&` 均可转移（C++14 明确禁止但 cxx14 可调用 → P0）。
- 修复（auto_ptr_ref 惯用法，GCC 老 auto_ptr 同法）：
  - 删除 `future(const future&)`；改为公开 `future(future&)`（**非 const 左值**的 auto_ptr 风格转移，B 保留）；
  - 新增载体 `future::_Future_ref` + 非 const `operator _Future_ref()` + `future(_Future_ref)` 构造：prvalue/return-by-value 经该载体转移共享状态；
  - const 对象没有可用的转换/构造 ⇒ const 左值、const 右值（`cxx14::move(cf)` 的 const 降级入口）全部编译失败，与 std 边界一致；1.1.1 的 mutable 逻辑状态（`_M_state`）与 `const _M_clear_state()` 保留。
- 影响面：
  - `future<int> f = p.get_future();`、`future<int> f(p.get_future());`、`return future<T>(state);`、`cxx14::move(f)`/tag 赋值、`future → shared_future` 载体转换均保持可用（`fut_after.cpp` 运行 probe + `ref_test.cpp` 覆盖）；
  - `is_copy_constructible<future>` 由 **true（B）→ false**、`is_constructible<future, const future&>` 由 true → false ⇒ 与 std 一致（B 收紧）；
  - **B 回归（登记）**：`future<int> g = cxx14::move(f);`（copy-init 载体）在 1.1.1 依赖公开 const& 拷贝偶然可用，1.1.2 起与其它 move-only 类型统一要求 direct-init（`future<int> g(cxx14::move(f));`），详见 §3 B2。

### P0 修复矩阵（`cases/*`，1.1.1 vs 1.1.2 vs std14）

```text
CASE                             std14      cxx98_111  cxx98_112
p0_const_future_copy             REJECTED   COMPILED   REJECTED     <- P0 修复
p0_const_future_move             REJECTED   COMPILED   REJECTED     <- P0 修复
pos_future_prvalue_init          COMPILED   COMPILED   COMPILED     <- return-by-value 保持
```

### 编译期 trait 对拍（C++14 std oracle vs cxx98 1.1.1 / 1.1.2）

```text
future: copy_ctor / const& / nonconst& / copy_assign
  std14        : 0 0 0 0
  cxx98 1.1.1  : 1 1 1 0      <- const 可转移（P0）
  cxx98 1.1.2  : 0 0 1 0      <- 与 std 对齐；仅非 const 左值转移保留（B）
shared_future: copy_ctor / copy_assign = 1 1（三档一致）
thread/unique_lock/shared_lock/promise/packaged_task 的 const& 构造 = 0 0 0 0 0（三档一致）
```

## 3. P1 / B 登记（C++98 载体结构边界，不判 P0）

| # | 边界 | C++14 std | cxx14 现状 | 处置 |
|---|---|---|---|---|
| B1 | move-only 类型 const 源构造 | 拒绝（std 语义） | 拒绝（private 拷贝构造） | 一致，无动作 |
| B2 | `T x = cxx14::move(y)`（copy-init 载体） | `T x = std::move(y);` 可用 | 对 thread/unique_lock/shared_lock/promise/packaged_task **及 future（1.1.2 起）** 均拒绝；须 `T x(cxx14::move(y));` direct-init | B：tag 载体消费点统一 direct-init（move 模块既定契约）；1.1.2 使 future 与其它 move-only 类型口径一致（1.1.1 的 future 可用属偶然） |
| B3 | 右值临时量的移动/转换 | `shared_future sf(p.get_future());`、`cxx14::move(p.get_future())`、`f = p.get_future()` 均可用 | 均 ill-formed：`cxx14::move` 需要非 const 左值（C++98 无右值引用），须先落成具名 future 再 `cxx14::move` | B：C++98 结构性边界；报告登记，不修 |
| B4 | `tag` 载体的 const 消费 | 等价动作（从 const 对象移动）禁止 | `const cxx14::tag<future>&` 仍可被 `future(const tag<future>&)` 消费（`b_const_tag_consumption`：std 等价 REJECTED / cxx14 COMPILED） | B：`tag` 是本库扩展载体，C++98 只能以 `const tag&` 接住 `cxx14::move` 的临时量；建议由 move 模块（1.1.2 task-59）评估 `rvalue<T>` 收口 |
| B5 | `future` 非 const 左值拷贝 = 转移 | `= delete` | 公开 `future(future&)` auto_ptr 风格转移（源 invalid） | B 保留（C++98 return-by-value 结构约束；transfer 载体已与 const 边界分离） |
| B6 | 右值对象上的非 ref-qualified 成员 | 可调用（无 ref 限定） | 可调用（`p.get_future().valid()`、`p.get_future().wait_for()`） | 一致 |

## 4. P2（契约/文档同步，汇总轮处理；本任务写范围外）

1. `docs/test-contract/concurrency.md` 行 329（future 拷贝构造 B 行）与 §7 表：需从“公开 auto_ptr 风格转移、拷贝构造可访问”更新为 **1.1.2 起 const 源不可转移；return-by-value 由 `_Future_ref` 载体承担；`is_copy_constructible<future>` 为 false（与 std 一致）**。
2. 1.1.1 `tests/unit/concurrency/const_test.cpp` 中两个“const future 可转移”回归用例（`CopyFromConstFutureIsWellDefinedTransfer`、`ClearedConstFutureThrowsNoState`）已按 1.1.2 新边界改写为 `ConstFutureTransferIsRejected` / `TransferredFutureThrowsNoState`（写范围内，已完成）。

## 5. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/concurrency/future.hpp` | 修改 | P0 修复：`_Future_ref` 载体 + 非 const `operator _Future_ref` + `future(future&)` / `future(_Future_ref)`；删除 const& 拷贝构造 |
| `tests/unit/concurrency/ref_test.cpp` | 新增 | 1.1.2 ref/左右值边界回归（6 TEST） |
| `tests/unit/concurrency/const_test.cpp` | 修改 | 1.1.1 const 边界回归按 1.1.2 新语义更新（const future 转移 → 编译期拒绝；非 const 转移保留） |
| `docs/验证/1.1.2/concurrency.md` | 新增 | 本报告 |

新增 `ref_test.cpp` 覆盖：prvalue/return-by-value 初始化 + const 只读 API；future const 边界 trait 矩阵（`is_copy_constructible`=false、const&=false、非 const&=true B、tag 构造可用）；非 const 左值转移语义（源 invalid、等待抛 no_state、目标 get）；shared_future 可拷贝（const&/const&&）；thread/两把锁/promise/packaged_task 的 const 边界 + 载体 direct-init/tag 赋值；const&& 只读调用与临时量成员调用。

## 6. 构建与验证（串行，`-j4`）

```bash
cmake -S /home/wpx/桌面/tmp/cxx14-112-worktrees/concurrency \
      -B /home/wpx/桌面/tmp/cxx14-112-build-concurrency -G Ninja -DCMAKE_BUILD_TYPE=
cmake --build /home/wpx/桌面/tmp/cxx14-112-build-concurrency -j4
ctest --test-dir /home/wpx/桌面/tmp/cxx14-112-build-concurrency -j4
# 100% tests passed, 0 tests failed out of 268
#   cxx14_test_unit_concurrency_ref_test ...... Passed（新增 6 TEST）
#   cxx14_test_unit_concurrency_const_test .... Passed（按新边界更新）
#   cxx14_test_unit_concurrency_future_test ... Passed
```

负向用例与门禁：

```text
$ python3 tools/run_negative_tests.py --repo . --filter concurrency --jobs 4
26 项，FAIL 0 项（含 neg_future_copy_assign / neg_promise_copy_* / neg_packaged_task_copy_* 等）
$ python3 tools/test_purity.py / check_test_includes.py / check_license_headers.py / check_contract_refs.py --module concurrency
全部 PASS
```

严格档（GCC 15 / Clang 22；cxx14 头 + prvalue/direct-init 载体示例）：

```text
$ g++/clang++ -std=c++98 -pedantic-errors -Wall -Wextra -Werror ...  -> 0 warning
$ g++/clang++ -std=c++14 ...                                       -> 0 warning
```

## 7. 后续轮次交接

- 汇总轮：§4 契约行更新（future 拷贝构造 B → const 拒绝 + `_Future_ref` 载体）。
- move 模块（1.1.2 task-59）：`tag<T>`/`rvalue<T>` 载体的 const 消费边界（B4）与 copy-init 载体口径（B2）若可收口，可回带简化本模块用例。
- 1.1.3（特殊成员）：`future(future&)` 公开 auto_ptr 转移与 `_Future_ref` 载体可作为“move-only + C++98 return-by-value”的统一样板（对比 `= delete` 的可观察语义差异登记 B）。
