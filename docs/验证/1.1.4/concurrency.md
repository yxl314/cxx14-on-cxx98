# concurrency 模块 · 1.1.4 属性审计报告（explicit / safe-bool / 隐式转换 / move-only）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.4 / **explicit 构造与转换、safe-bool、禁止错误隐式转换、move-only** |
| 模块 | `concurrency`（`include/cxx14/concurrency/**` + `tests/unit/concurrency/**`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-114-worktrees/concurrency` / `ver114/concurrency`（基于 1.1.3 tag `4a0f6002`） |
| 参考 | C++14 [futures.async]/[futures.errors]/[thread.lock]/[thread.once]；**vendored GCC 6.4 `<future>/<mutex>/<thread>`（C++14 真参考）** 与 GCC 15 std oracle 双列对拍；GCC 15 编译器 |
| 结论 | **P0 = 1（已修复）**：`launch` 位运算的枚举实参重载缺失/二义 —— C++14 合法拼写 `launch::async ^ launch::deferred`（结果赋给 `launch`）、`~launch::async`、`const launch ^ enum`、`enum | launch`、`enum & launch` 等在 1.1.3 编译失败（穷举 52 组合中 **14 个失败**；1.1.1 报告 P1-2 已登记、本轮修复）。补 6 个 `_enum` 参与重载后 **52/52 通过**、std 30/30 通过。**B = 3 组（共 21 项矩阵偏离，均为 C++98 结构性近似，不可无损修复）**：rvalue 载体/隐式移动转换 14 项、safe-bool 3 项、作用域枚举泄漏 4 项；**oracle 差异 1 项**（`future_error(error_code)`：C++14/GCC6.4 公开 explicit，GCC15 改 private；cxx14 与 C++14 一致）。显式单参构造 trait 与 std **全部一致**；move-only 左值不可隐式转换保持 |
| 验证 | 全量构建（`-j3`）+ `ctest -j3` **308/308 通过**（新增 `concurrency_explicit_test` 5 TEST）；负向 concurrency 26/26 PASS；g++/clang++ 严格档 0 告警；对拍矩阵见 §2 |

## 1. 审计口径与关键事实

- 1.1.4 判级指向：`explicit` 单参构造/转换、safe-bool、C++14 禁止的隐式转换、move-only 隐式/拷贝路径。
- 参考选择：本轮同时跑 **GCC 6.4 头（`-nostdinc++ -I third_party/gcc-6.4/include/c++/6 …`，C++14 真参考）** 与 GCC 15 std；两者不一致时以 C++14 标准/GCC 6.4 为准并登记 oracle 差异。
- 方法：
  1. **行为矩阵**：69 个表达式/声明 case × 3 列（std15 / std64 / cxx14），覆盖 launch 位运算与转换、cv_status/future_status/future_errc 转换、显式单参构造、safe-bool、move-only 拷贝/移动初始化与赋值、async 结果转换；
  2. **trait 矩阵**：38 项 `is_convertible` / `is_constructible` × 3 列（std15 / std64 / cxx14）；
  3. **launch 穷举**：52 个 cxx14 组合（操作数 ∈ {`_enum`, `launch`, 非 const 左值, `const launch`} × `& | ^ ~`）与 30 个 std 组合；
  4. 运行探针 + 新增 gtest（5 TEST）+ 全量 ctest/负向/门禁/严格档。
- 探针（只读资产）：`/home/wpx/桌面/tmp/cxx14-probe-reports/probes/1.1.4-concurrency/`（`run_matrix_all.py`、`out/matrix_all.txt`、`traits_probe.py`、`out/traits.txt`、`launch_probe.py`、`launch_strict.cpp`）。

## 2. 对拍结果

### 2.1 P0：launch 位运算（`out/matrix_all.txt` + `launch_probe.py`）

| 拼写（C++14 合法） | std15/std64 | 1.1.3 cxx14 | 1.1.4 cxx14 |
|---|---|---|---|
| `launch r = ~launch::async;` | C/C | **R** | C |
| `launch r = launch::async ^ launch::deferred;`（赋给 launch） | C/C | **R** | C |
| `launch::async ^ w`、`w ^ launch::async`、`launch::async ^ cw`、`cw ^ launch::async` | C/C | **R** | C |
| `launch::async & w`、`launch::async | w`、`launch::async & cw`、`launch::async | cw` | C/C | **R** | C |
| `w | cw`、`w & cw`、`w ^ cw`、`~w`、`~cw` | C/C | C | C |
| 复合赋值 `|= &= ^=`、比较 `== !=`、`async(launch::async/cw/const launch, F)` | C/C | C | C |

- 穷举：1.1.3 时 cxx14 **52 组合中 14 个失败**（`&`/`|` 的 `(_enum, launch)` 6 个；`^` 的 `(launch,_enum)/(_enum,launch)/(_enum,_enum)` 7 个；`~(_enum)` 1 个）；修复后 **52/52 通过**（std 30/30 通过）。
- 说明：`launch::async ^ launch::deferred` 裸表达式在 1.1.3 之所以“能编译”是退化为内建 `int ^ int`（结果 `int`，不能赋给 `launch`）；`~launch::async` 同理退化为 `~int`。作为 `launch` 值使用时才暴露缺重载/二义。

### 2.2 显式构造 / safe-bool / 隐式转换矩阵（69 case；47 项三列一致，21 项 B 类偏离，1 项 oracle 差异）

**三列一致（A）的关键项**：
- 显式单参构造拒绝：`unique_lock/lock_guard/shared_lock = mutex&`、`thread = callable`、`packaged_task = callable`、`thread::id = int`、`future_error = error_code`（隐式）全部 REJECTED；直接初始化全部 COMPILED。
- `future_error(future_errc::no_state)` 直接初始化、`error_code ec = future_errc::no_state`、`ec == future_errc::no_state`、`future_error` 拷贝：COMPILED。
- move-only 左值拷贝/隐式转换：`is_convertible<future&,future>`/`<const future&,future>`/`<thread&,thread>`/`<unique_lock&,unique_lock>` 等全 0（与 std 一致）；tag 载体直接初始化、prvalue 初始化（`future f = p.get_future()`、`future f = async(...)`）、tag 移动赋值、`shared_future` 拷贝/载体拷贝初始化全部 COMPILED。
- safe-bool 可用面：`if (lk)`、`!lk`、`&&`/`||`、三目、`static_cast<bool>`、直接初始化 `bool b(lk)`、const 锁、shared_lock 全部 COMPILED 且运行语义正确；`int i = lk`、`void*`/`double` 目标 REJECTED（`is_convertible` 0）。
- `launch::async`/包装/`const launch` 传 `async`、`launch l = 1` 拒绝、`launch l = launch::async` 可用。

**21 项 B 类偏离 + 1 项 oracle 差异**见 §4。

### 2.3 trait 矩阵（38 项，`out/traits.txt`）

- 与 std 一致（0 偏离）：所有显式单参构造的 `is_convertible=0` / `is_constructible=1`（`unique_lock/lock_guard/shared_lock/thread/packaged_task/thread::id/future_error`）；`is_convertible<future&,future>`、`<const future&,future>`、`<future&,shared_future>`、`<thread&,thread>`、`<thread,bool>`、`<future,bool>`、`<shared_future,bool>`、`<unique_lock,int/void*/double>` 全 0；`is_constructible<bool, unique_lock>`=1。
- 偏离（B，见 §4）：`is_convertible<unique_lock,bool>`/`<shared_lock,bool>` std=0/cxx=1；`is_convertible<future,shared_future>` std=1/cxx=0；`is_convertible<launch/cv_status/future_status/future_errc, int/bool>` std=0/cxx=1。
- oracle 差异：`is_constructible<future_error, error_code>` std15=0（private）/ std64=1（public explicit）/ cxx=1 —— cxx 与 C++14/GCC6.4 一致。

## 3. P0（已修复）：`launch` 位运算枚举实参重载缺失/二义

- 位置：`include/cxx14/concurrency/future.hpp`（`struct launch` 后的运算符重载区）。
- 根因：`launch` 在 C++98 以“struct + 未命名 enum `_enum` + 隐式转换”模拟 C++14 枚举；1.1.1 只补了 `(launch, _enum)` 与 `(_enum, _enum)` 的 `&`/`|` 两个重载，缺：
  - `&`/`|` 的 `(_enum, launch)`（`launch::async & w`、`launch::deferred | cw` 等）；
  - `^` 的 `(launch, _enum)`、`(_enum, launch)`、`(_enum, _enum)`（枚举实参参与 `^` 时与内建 `int ^ int` 二义或返回 `int`）；
  - `~(_enum)`（`~launch::async` 退化为 `~int`，赋给 `launch` 失败）。
- 修复：新增 6 个 `_enum` 参与的重载（`&(_enum,launch)`、`|(_enum,launch)`、`^(launch,_enum)`、`^(_enum,launch)`、`^(_enum,_enum)`、`~(_enum)`），实现复用既有 `(launch,launch)`/`(launch)` 重载，位运算逻辑不重复。
- 结果：52/52 组合通过；既有 307 测试无回归；新增回归测试 `ConcurrencyExplicit.LaunchBitwiseOperatorsComplete`（枚举/包装/const/混合全组合、复合赋值、比较、async 策略实参运行验证）。
- 1.1.1 报告 P1-2（“launch 运算 `^`/`~` 与 const 混用”）**本轮关闭**。

## 4. P1 / B 登记（C++98 结构性近似，均不可无损修复）

| # | 组 | 偏离项（std / cxx14） | 原因与判定 | 处置 |
|---|---|---|---|---|
| B1 | **rvalue 载体 / 隐式移动转换**（14 项） | `T x = cxx14::move(y)`（thread/unique_lock/shared_lock/future/promise/packaged_task）std C / cxx R；`T x = T()`（thread/promise/packaged_task/unique_lock）std C / cxx R；`shared_future sf = p.get_future()`、`shared_future sf = async(...)`、`future f; f = async(...)`、`shared_future sf; sf = async(...)` std C / cxx R；`is_convertible<future, shared_future>` std 1 / cxx 0 | C++98 无右值引用/移动构造；本库以 tag 载体（`cxx14::move`）+ `_Future_ref` 模拟移动。拷贝初始化（`= move`、`= T()`、隐式转换）会选中 private 拷贝构造或需要“可隐式接受 lvalue”的转换；若为可用性增加隐式转换，会使左值转移变为可隐式（std 禁止、更严重过松） | **B / P1**：保持“直接初始化可用、左值不可隐式转换”的安全边界；文档化（契约 #15/#16/#25/#26）；1.1.2/1.1.3 已登记，本轮补全清单 |
| B2 | **safe-bool 近似**（3 项 + trait） | `bool b = lk;`、`lk == 0`、`lk1 == lk2`、`is_convertible<lock,bool>` std R / cxx C | C++98 无 `explicit operator bool`/contextual conversion；成员指针 safe-bool 是标准惯用法：所有 bool 语境（`if/!/&&/||/三目/static_cast<bool>/直接初始化 bool/const`）正确，非 bool 目标（int/void*/double）拒绝；但成员指针→bool 的标准转换使拷贝初始化/与 0、锁间比较过松 | **B / P1**：保持 safe-bool（失去它将使 `if (lk)` 失效）；契约 #25/#26 已文档化 |
| B3 | **作用域枚举模拟泄漏**（4 项 + trait） | `int i = launch::async;`、`int i = launch_wrapper;`、`int i = cv_status::timeout;`、`bool b = future_status::ready;`、`is_convertible<launch/cv_status/future_status/future_errc, int/bool>` std R / cxx C | C++98 无 `enum class`；本库以 struct+未命名 enum+转换运算符模拟，`switch`/比较/赋值/与 error_code 互操作均正确；未命名 enum 的整型提升造成向 int/bool 泄漏 | **B / P1**：`launch`/`cv_status`/`future_status`/`future_errc` 契约 #20/#21/#22 已登记；`int→包装` 不可隐式转换（与 std 同向） |
| B4 | **oracle 差异（非缺陷）** | `future_error(error_code)` 直接初始化：std15 R / std64 C / cxx C；`is_constructible<future_error, error_code>` std15 0 / std64 1 / cxx 1 | C++14 [futures.errors] 为 `explicit future_error(error_code ec)`（GCC 6.4 公开实现）；GCC 15 按后续 DR 改为 private + `future_error(future_errc)`；cxx14 与 C++14/GCC6.4 一致 | **A（oracle 注记）**；`future_error(future_errc::no_state)` 在 cxx14 经 `error_code` 转换亦可用（矩阵 C/C/C） |

## 5. P2（文档/契约同步，汇总轮处理；本任务写范围外）

1. `docs/test-contract/concurrency.md`：新增 1.1.4 测试证据（`explicit_test.cpp`：`ConcurrencyExplicit.*` 5 TEST）；契约行 #20/#21/#22 的 launch 运算符面可补注“1.1.4 补齐 `^`/`~`/混合与 const 组合”；#25/#26 safe-bool 与 #15/#16 载体 B 清单引用本报告。
2. `docs/验证/1.1.1/concurrency.md` 的 P1-2（launch 运算）可标注“1.1.4 已修复”；1.1.4 报告为最终口径。
3. `docs/API分析/02-concurrency.md`（若含 launch 运算/隐式转换条目）同步 P0 修复与 B 组说明。

## 6. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/concurrency/future.hpp` | 修改 | 1.1.4 P0：`launch` 位运算新增 6 个 `_enum` 参与重载（`&`/`|` 的 `(_enum,launch)`；`^` 的 `(launch,_enum)`/`(_enum,launch)`/`(_enum,_enum)`；`~(_enum)`） |
| `tests/unit/concurrency/explicit_test.cpp` | 新增 | 1.1.4 explicit/safe-bool/隐式转换/move-only/launch 位运算回归（5 TEST） |
| `docs/验证/1.1.4/concurrency.md` | 新增 | 本报告 |

## 7. 构建与验证（串行，`-j3`）

```bash
cmake -S /home/wpx/桌面/tmp/cxx14-114-worktrees/concurrency \
      -B /home/wpx/桌面/tmp/cxx14-114-build-concurrency -G Ninja -DCMAKE_BUILD_TYPE=
cmake --build /home/wpx/桌面/tmp/cxx14-114-build-concurrency -j3
ctest --test-dir /home/wpx/桌面/tmp/cxx14-114-build-concurrency -j3
# 100% tests passed, 0 tests failed out of 308
#   cxx14_test_unit_concurrency_explicit_test ... Passed（新增 5 TEST）
#   既有 concurrency 16 TU（future/promise/async/lock/shared_mutex/thread/const/ref/
#   special_members 等）全过
$ python3 tools/run_negative_tests.py --repo . --filter concurrency --jobs 3
26 项，FAIL 0 项
$ python3 tools/test_purity.py / check_test_includes.py / check_license_headers.py / check_contract_refs.py --module concurrency
全部 PASS
```

严格档（GCC 15 / Clang 22 × `-std=c++98` / `-std=c++14`，`-pedantic-errors -Wall -Wextra -Werror`，含 launch 位运算 + async 运行探针）：0 告警、运行通过。

对拍矩阵与探针：
- `out/matrix_all.txt`：69 case × (std15/std64/cxx14)，DIFF 21 项（B1 14 + B2 3 + B3 4），oracle 差异 1 项（B4），其余 47 项三列一致；
- `out/traits.txt`：38 trait × 3 列，偏离均为 B1–B3；
- `launch_probe.py`：cxx14 52/52、std 30/30。

## 8. 后续轮次交接

- 汇总轮：§5 文档/契约同步。
- 1.1.5（noexcept/throw）：safe-bool 成员指针转换、移动/swap、`future_error` 析构/what 异常规范与 `is_nothrow_*` 一致性；B1–B3 的异常规范面。
- 1.1.6 及以后：B1（rvalue 载体）为全库移动协议限制，非 concurrency 单独可解；若未来引入 C++11 编译档再评估精确 move 语义。
