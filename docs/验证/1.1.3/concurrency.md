# concurrency 模块 · 1.1.3 属性审计报告（特殊成员 / delete-default / 析构 / 访问控制）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.3 / **特殊成员（move-only 拷贝封印、delete/default、析构）、访问控制** |
| 模块 | `concurrency`（`include/cxx14/concurrency/**` + `tests/unit/concurrency/**`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-113-worktrees/concurrency` / `ver113/concurrency`（基于 1.1.2 tag `53e99d18`） |
| 参考 | C++14 [thread]/[futures]/[thread.once] 特殊成员与访问控制；vendored GCC 6.4 `<thread>/<mutex>/<future>`；GCC 15 std oracle |
| 结论 | **P0 = 1（已修复）**：`future` 仍可从非 const 左值拷贝（1.1.2 保留的 auto_ptr 风格公开转移，B 边界）⇒ 按 1.1.3 判级“move-only 变成可拷贝”。1.1.3 将 `future(future&)` 改为 private 未定义封印，`future` 与 std 一致成为 move-only，prvalue/return-by-value 经 `_Future_ref` 载体保持可用。另修复 2 项访问控制偏差（P2→已修）：`future` 共享状态构造收 private、`once_flag` 内部状态移入 private。P1/B = 3 项登记；P2 = 2 项（契约/文档同步） |
| 验证 | 全量构建（`-j3`）+ `ctest -j3` **288/288 通过**（新增 `concurrency_special_members_test` 6 TEST；受影响 3 个既有测试按新语义更新）；负向 concurrency 26/26 PASS；g++/clang++ 严格档 0 告警；与 std 对拍矩阵见 §2 |

## 1. 审计口径与关键事实

- 1.1.3 判级口径（`接口属性审查范围.md` §5）：**move-only 变成可拷贝 = P0**；`=delete` 失效 = P0；访问控制/内部实现泄漏 = P2。
- 1.1.2 阶段对 `future` 的 const 边界做了 auto_ptr_ref 改造（const 源已拒绝），但**非 const 左值拷贝构造 `future(future&)`** 仍是公开可调用的 auto_ptr 风格转移（`is_constructible<future, future&>` = true，std 为 false）——这正是 1.1.3 的 P0。
- 方法：
  1. 特殊成员 trait 矩阵：19 个 move-only 类型 × {copy ctor, copy assign, ctor from T&/const T&, default ctor, dtor}，std C++14 vs cxx14 逐项对拍；
  2. P0/访问控制编译矩阵（std14 / 1.1.2 / 1.1.3 三档）：左值拷贝、copy-init、tag 移动、prvalue 初始化、future 状态构造、once_flag 内部状态访问；
  3. 运行探针 + gtest：封印后 return-by-value/tag 移动语义、默认构造-析构全家族、call_once 功能；
  4. 全量 ctest + 负向 + 门禁 + 严格档。
- 探针（只读资产）：`/home/wpx/桌面/tmp/cxx14-probe-reports/probes/1.1.3-concurrency/`（`traits_*`、`cases/`、`out/p0_matrix.txt`、`out/tr_*.txt`、`pos.cpp`、`async_probe.cpp`）。

## 2. 对拍结果

### 2.1 P0 / 访问控制三档矩阵（`out/p0_matrix.txt`）

```text
CASE                 std14      cxx98_112    cxx98_113
lvalue_copy          REJECTED   COMPILED     REJECTED     <- P0 修复
copyinit_lvalue      REJECTED   COMPILED     REJECTED     <- P0 修复
pos_tag_move         COMPILED   COMPILED     COMPILED     <- 保持
pos_prvalue          COMPILED   COMPILED     COMPILED     <- 保持
state_ctor           REJECTED   COMPILED     REJECTED     <- 访问控制修复（std private）
once_internal        REJECTED   COMPILED     REJECTED     <- 访问控制修复（std private）
```

### 2.2 特殊成员 trait 矩阵（std C++14 vs cxx14 1.1.3）

```text
（std 基线，cxx14 除以下两点外逐列相同）
thread / mutex / recursive_mutex / timed_mutex / recursive_timed_mutex /
shared_timed_mutex / condition_variable / condition_variable_any / once_flag /
unique_lock / shared_lock / future<int/int&/void> / promise<int/void> /
packaged_task<int()>:   cc=0 ca=0 ctor_lv=0 ctor_clv=0 dc=1
shared_future<int>:     cc=1 ca=1 ctor_lv=1 ctor_clv=1 dc=1
```

- **已对齐**：`future` 的 `ctor_lv` 由 1.1.2 的 1 → 1.1.3 的 **0**（与 std 相同）；所有 move-only 类型 cc/ca/ctor_lv/ctor_clv 全 0；`shared_future` 可拷贝；默认构造矩阵一致。
- **残余差异（非本模块）**：`is_destructible` 列 cxx14 全 0 vs std 1 —— 这是 type_traits 在 C++98 档的 `__has_trivial_destructor` 近似（1.1.3 type_traits 任务范围），不是 concurrency 析构可访问性问题（运行期构造-析构全家族通过，`DefaultConstructibilityAndDestructors`）。
- **B（type_traits 口径）**：C++98 档 `is_move_constructible` 与 copy 同值（`future` 等为 0）；移动经 cxx14 tag 载体，非 C++11 move ctor。

## 3. P0（已修复）：`future` 仍可从非 const 左值拷贝（move-only 变成可拷贝）

- 位置：`include/cxx14/concurrency/future.hpp` → `future<_Res>` 的特殊成员。
- C++14 属性：`future` 是 move-only —— `future(const future&) = delete`、`future(future&) = delete`、move ctor/assign 仅绑非 const 右值；任何左值拷贝均 ill-formed。
- 1.1.2 现状：const 源已拒绝，但公开 `future(future &__uf)`（auto_ptr 风格转移）使 `future<int> g(f);`、`future<int> g = f;` 仍可编译（std 均 REJECTED）；`is_constructible<future, future&>` = true。
- 修复：
  - 删除公开 `future(future&)` 定义，改为 private 未定义声明（C++98 的 `= delete` 等价形态）；
  - return-by-value / prvalue 初始化继续由 1.1.2 的 `_Future_ref` 载体（非 const `operator _Future_ref()` + `future(_Future_ref)`）承担，不再依赖公开拷贝构造；
  - 用户侧转移只保留 `cxx14::move(f)` 的 tag 构造/赋值（C++11 `std::move` 的 C++98 对应物）。
- 结果：`is_constructible<future, future&>` 1→0、`is_copy_constructible<future>` 保持 0、`is_convertible<future&, future>` 0；`lvalue_copy` / `copyinit_lvalue` 由 COMPILED → REJECTED；`pos_tag_move` / `pos_prvalue` 保持 COMPILED（运行探针 `pos.cpp`、`async_probe.cpp` 全部正常）。
- 连带测试更新（均为契约行测试，按新语义收口）：
  - `unit/concurrency/future_test.cpp::Future.CopyTransfersStateForCxx98Return`：改为“载体构造 + 左值拷贝 trait 拒绝 + tag 移动/赋值”；
  - `unit/concurrency/const_test.cpp::ConstFutureTransferIsRejected` / `TransferredFutureThrowsNoState`：非 const 左值转移断言改为拒绝、转移改用 tag；
  - `unit/concurrency/ref_test.cpp::FutureConstBoundaryTraits` / `FutureLvalueCopyIsSealed`：同步；
  - 新增 `unit/concurrency/special_members_test.cpp`（6 TEST）：move-only 全家族 trait 矩阵、可拷贝对照、默认构造/析构、future return-by-value 与 tag 移动、访问控制、future 拷贝路径全封。

## 4. 访问控制（P2 偏差，已修复）

| 项 | C++14 std | 1.1.2 现状 | 1.1.3 修复 | 证据 |
|---|---|---|---|---|
| `future` 共享状态构造 `future(const __state_type&)` | **private**（promise/packaged_task/async 为 friend；GCC 15 `future:812-813` 位于 `public:` 之前） | **public**（头注释：“async 实现只需该公开构造”）——用户可用内部状态类型构造 future | 收进 private；promise/packaged_task 为既有 friend 直接构造；async 各重载（9 处）与 `_Packaged_task_ops::get_future` 统一走内部工厂 `__make_future_from_state`（future 的 friend 模板） | 编译矩阵：`state_ctor` std REJECTED / 1.1.2 COMPILED / 1.1.3 REJECTED；`special_members_test.AccessControlOfInternalState` |
| `once_flag` 内部数据（`_M_mutex/_M_cond/_M_state`）与 `__native_type` | **private**（GCC 6.4 `once_flag` 数据在 `private:` 区） | **public**（struct 公开区，用户可读写状态机内部字段破坏不变量） | 移入 `private:`；`call_once` 重载为既有 friend，三态机 `__once_detail::_M_run` 增加 friend 前置声明与 friend 关系 | 编译矩阵：`once_internal` std REJECTED / 1.1.2 COMPILED / 1.1.3 REJECTED；`call_once` 全量测试通过 |

> 说明：`once_flag` 的 `_M_state` 三态机实现保持原样（异常回滚/并发语义不变）；本次仅改访问级别与 friend 连接。

## 5. P1 / B 登记

| # | 边界 | 说明 | 处置 |
|---|---|---|---|
| B1 | `future::_Future_ref` 仍为 public 嵌套类型 | 供非 const `operator _Future_ref()` 与 `future(_Future_ref)` 返回/接受；C++98 转换机制需类型在调用点可见（老编译器兼容性保守起见未改 private）。用户无法凭空构造（ctor private、friend future），只能经非 const future 显式提取 | B/P2：登记；若后续确认全矩阵老编译器支持，可再收紧为 private nested |
| B2 | 内部工厂名 `cxx14::__make_future_from_state` 位于公开命名空间（`__` 前缀实现名） | 与 std 内部名同性质（std 用 `__future_base`/`__async_result_of` 等）；非公开 API 承诺 | B：命名空间内实现名，非契约公开面 |
| B3 | `__future_base` 及其嵌套状态类位于公开 `cxx14` 命名空间（`__` 前缀） | 与 GCC 6.4 libstdc++（`std::__future_base`）同形；承载 `_State_base` 等内部类型（`future` 构造现已 private，用户无法借此构造 future） | B：与参考实现同形，不收紧（否则需大规模内部命名空间重构） |
| B4 | C++98 档 `is_destructible<T>` 为 type_traits 近似（`__has_trivial_destructor`） | 非本模块析构可访问性缺陷；1.1.3 type_traits 任务范围；1.1.5 再补 `throw()` 析构规格 | 交 type_traits / 1.1.5 |
| B5 | move-only 类型的 move 语义仍为 tag 载体（`is_move_constructible` 在 C++98 档 = copy） | 既定全库移动协议（move 模块）；1.1.3 只封拷贝，不引入 C++11 move ctor | B（既有契约） |

## 6. P2（文档/契约同步，汇总轮处理；本任务写范围外）

1. `docs/test-contract/concurrency.md` 行 15/329 与 §7 表、`docs/验证/1.1.2/concurrency.md`：`future` 的“公开 auto_ptr 风格转移（B）”表述需更新为 **1.1.3：拷贝构造/赋值全部 private 封印，move-only 对齐 std；return-by-value 经 `_Future_ref` 载体；用户移动用 `cxx14::move(f)`**。
2. 建议新增负向门禁用例 `tests/negative/concurrency/neg_future_copy_ctor.cpp`（`future<int> g(f)` 必须诊断命中 `private|cannot be copied`）。`tests/negative/` 不在本轮写范围（只允许 `include/cxx14/concurrency`、`tests/unit/concurrency`、`docs/验证/1.1.3`），故未提交；当前以 `special_members_test.cpp` 的 `is_constructible` trait 断言 + 桌面探针 `cases/lvalue_copy_*.cpp` 作为等价证据，请 lead 决定是否补入负向目录。
3. `docs/test-contract/atomic.md` 等其它模块文档由对应 agent 处理，不在本报告范围。

## 7. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/concurrency/future.hpp` | 修改 | P0：`future(future&)` 改 private 未定义；访问控制：状态构造收 private + `__make_future_from_state` 工厂（async 9 处 + packaged_task ops 改用工厂） |
| `include/cxx14/concurrency/mutex.hpp` | 修改 | 访问控制：`once_flag` 内部数据/typedef 移入 private，三态机 `_M_run` 增 friend |
| `tests/unit/concurrency/special_members_test.cpp` | 新增 | 1.1.3 特殊成员/访问控制回归（6 TEST） |
| `tests/unit/concurrency/future_test.cpp` | 修改 | `Future.CopyTransfersStateForCxx98Return` 按 move-only 新语义收口 |
| `tests/unit/concurrency/const_test.cpp` | 修改 | 非 const 左值转移断言改拒绝；转移改 tag 载体 |
| `tests/unit/concurrency/ref_test.cpp` | 修改 | `FutureConstBoundaryTraits` / `FutureLvalueCopyIsSealed` 同步 |
| `docs/验证/1.1.3/concurrency.md` | 新增 | 本报告 |

## 8. 构建与验证（串行，`-j3`）

```bash
cmake -S /home/wpx/桌面/tmp/cxx14-113-worktrees/concurrency \
      -B /home/wpx/桌面/tmp/cxx14-113-build-concurrency -G Ninja -DCMAKE_BUILD_TYPE=
cmake --build /home/wpx/桌面/tmp/cxx14-113-build-concurrency -j3
ctest --test-dir /home/wpx/桌面/tmp/cxx14-113-build-concurrency -j3
# 100% tests passed, 0 tests failed out of 288
#   cxx14_test_unit_concurrency_special_members_test ... Passed（新增 6 TEST）
#   concurrency future_test / const_test / ref_test / async_test / promise_test 等全过
$ python3 tools/run_negative_tests.py --repo . --filter concurrency --jobs 3
26 项，FAIL 0 项
$ python3 tools/test_purity.py / check_test_includes.py / check_license_headers.py / check_contract_refs.py --module concurrency
全部 PASS
```

严格档（GCC 15 / Clang 22；cxx14 头 + future 载体/async/once_flag 探针）：

```text
$ g++/clang++ -std=c++98 -pedantic-errors -Wall -Wextra -Werror ...  -> 0 warning
$ g++/clang++ -std=c++14 ...                                       -> 0 warning
```

## 9. 后续轮次交接

- 汇总轮：§6 契约行与 1.1.2 报告口径更新；决定是否补 `neg_future_copy_ctor.cpp` 负向用例。
- 1.1.5（noexcept/throw）：析构/移动/swap 的 `throw()` 规格与 `is_nothrow_*` 一致性（本报告 B4 的异常规范部分）。
- 1.1.3 其它模块：`is_destructible` 近似（type_traits）、atomic `CXX14_ATOMIC_BASE` 基类 volatile 拷贝赋值封印（atomic 任务）。
