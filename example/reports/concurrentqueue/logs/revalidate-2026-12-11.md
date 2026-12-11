# ConcurrentQueue 移植复验证据（2026-12-11，main `fbe61649`）

- worktree：`/home/wpx/桌面/tmp/main-project/cxx14-ex-cq`（分支 `example/concurrentqueue`）
- 库基线：`fbe61649`（R1/R2/R3 后，含 `e681e296` R3 契约收口）
- 移植代码状态：`git diff eaa82dc4 fbe61649 -- example/concurrentqueue` = **空**（零改动）
- 工具链：`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2 (1ubuntu1)`
- 构建/日志根目录（仓库外）：`/home/wpx/桌面/tmp/.comment-clean/ex-cq/`
- 运行约束：≤3 核、严格串行、未用系统 `/tmp`

## 1. 构建矩阵（4/4，`-O1 -pthread`）

```bash
cd <worktree>/example/concurrentqueue
$CXX -std=<c++11|c++14> -O1 -pthread -I. -I<worktree>/include \
  tests/unittests/unittests.cpp tests/common/simplethread.cpp tests/common/systemtime.cpp \
  c_api/concurrentqueue.cpp c_api/blockingconcurrentqueue.cpp -o <build>/bin/unittests-<name>
```

| 组合 | 构建 | 构建耗时 | unittests |
|---|---|---|---|
| g++ c++11 | rc=0（0 warning） | 13 s | 45/45 |
| g++ c++14 | rc=0 | 12 s | 45/45 |
| clang++ c++11 | rc=0 | 12 s | 45/45 |
| clang++ c++14 | rc=0 | 11 s | 45/45 |

测试输出原文（4 组合均同）：

```
Running 1 iteration of all unit tests for moodycamel::ConcurrentQueue.
(Run unittests-<name> --help for other options.)
...
All tests passed.
```

（对应构建目录外日志 `<build>/logs/run-*-1.log`；每组合 45 条 `passed`。）

## 2. 并发压力（g++ c++11 `-O1`/`-O2` 8 轮；clang++ c++14 `-O2` 3 轮）

```
Running 8 iterations of all unit tests for moodycamel::ConcurrentQueue.
...
All tests passed.
```

| 运行 | 结果 | 耗时 |
|---|---|---|
| g++ c++11 `-O1` × 8 | 45 × 8 全过 | 5 s |
| g++ c++11 `-O2` × 8 | 45 × 8 全过 | 4 s |
| clang++ c++14 `-O2` × 3 | 45 × 3 全过 | 2 s |

宿主 std 基线（pristine `third_party/example/concurrentqueue`，g++ c++11 `-O2`）：构建 rc=0，
45/45 PASS，8 轮 `All tests passed.`（两次 4.386 s / 4.134 s）。

## 3. include 闭包（`g++ -std=c++11 -M`，三公开头同一 TU）

```
host-concurrency-headers=0          # /c++/{atomic,thread,mutex,condition_variable,chrono,memory,shared_mutex,future} 共 0 命中
cxx14-headers=140                   # include/cxx14/... 共 140 个
```

对照：同一命令在 `eaa82dc` 的 include 树上亦为 **140**。旧报告「139」为计数误差，与 R1–R3 无关。

## 4. 严格档告警

```
hdr g++    c++11 rc=0 warnlines=0
hdr g++    c++14 rc=0 warnlines=0
hdr clang++ c++11 rc=0 warnlines=0
hdr clang++ c++14 rc=0 warnlines=0
hdr clang++ -m32 (+ -Watomic-alignment) rc=0 warnlines=0
```

unittests 全量 `-Wall -Wextra -O2`（g++ c++11）：**恰 2 条**，均为基线自带故意自移动：

```
... warning: moving 't1' of type 'moodycamel::ProducerToken' to itself [-Wself-move]
... warning: moving 'a' of type 'Q' {aka 'moodycamel::BlockingConcurrentQueue<int, moodycamel::MallocTrackingTraits>'} to itself [-Wself-move]
```

## 5. TSan（clang++ c++11 `-O1 -g -fsanitize=thread`，`--iterations 1`）

- 构建：rc=0，0 warning
- 运行：**45/45 功能全过**，`ThreadSanitizer: reported 3 warnings`，进程 rc=66（按报告计）

```
SUMMARY: ThreadSanitizer: data race .../tests/unittests/unittests.cpp:4825:20 in ...core_thread_local()...
SUMMARY: ThreadSanitizer: data race .../tests/unittests/unittests.cpp:4892:19 in ...core_free_list()...
SUMMARY: ThreadSanitizer: data race .../tests/unittests/unittests.cpp:4949:19 in ...core_spmc_hash()...
All tests passed.
ThreadSanitizer: reported 3 warnings
```

3 条报告的访问点均为 `std::_Bit_reference::operator=`（`/usr/include/c++/15/bits/stl_bvector.h:115`），
堆块为 `std::vector<bool>`（测试脚手架并发位写）。队列/`cxx14::`/`portstd` 适配层数据竞争 **0 条**
（`cxx14::thread` 帧只出现在「线程启动 ancestry / 堆块分配栈」中，不是访问点）。

## 6. 最小复现（6/6 仍 REPRODUCED，`g++ -std=c++11 -I<include> -fsyntax-only`）

| 复现 | rc | 首条错误（原文摘录） |
|---|---|---|
| R01 | 1 | `error: static assertion failed: EXPECTED move constructible, but cxx14 says false` |
| R02 | 1 | `error: no matching function for call to 'User::User(cxx14::detail::minimal::enable_if<true, cxx14::tag<User> >::type)'` |
| R03 | 1 | `error: 'memory_order_relaxed' is not a member of 'cxx14'` |
| R04 | 1 | `error: 'uint32_t' is not a member of 'cxx14'; did you mean 'uint64_t'?` |
| R05 | 1 | `error: static assertion failed: EXPECTED true for int&&, cxx14 says false` |
| R06 | 1 | `error: no matching function for call to 'move(T)'` |

## 7. 特征探针（R01/A4、R05、R04）

```
cxx14 is_move_constructible<MoveOnly>                  = 0   (std=1)
cxx14 is_copy_constructible<MoveOnly>                  = 0
cxx14 is_constructible<MoveOnly, MoveOnly&&>           = 1
cxx14 is_move_constructible<std::unique_ptr<int>>      = 0   (std=1)
cxx14 is_constructible<std::unique_ptr<int>, std::unique_ptr<int>&&> = 1
cxx14 is_move_constructible<CopyOnly>                  = 1   (std=1)
cxx14 is_rvalue_reference<int&&>                       = 0
R04 公开别名可编译：size_t/int64_t/uint64_t/intptr_t/uintptr_t/intmax_t/uintmax_t/ptrdiff_t
R04 无公开路径（8 error）：uint32_t/int32_t/uint8_t/max_align_t
```

## 8. 性能（`-O2` 8 轮，交替配对，含两种先后顺序，共 8 对；构建机有其它负载 load≈3–6）

| 顺序 | 基线 ms（8 轮/次） | 移植 ms（8 轮/次） |
|---|---|---|
| 基线→移植，5 对 | 4145 / 4208 / 4219 / 4206 / 4183 | 4540 / 4476 / 4851 / 4714 / 4718 |
| 移植→基线，3 对 | 4122 / 4323 / 4277 | 4676 / 4510 / 4435 |
| **均值（8 次）** | **4210** | **4615** |
| 中位数（8 次） | 4207 | 4608 |

结论：移植 **+9.6%**（均值；中位 +9.5%；逐对 +4%~+15%，两种配对顺序方向一致）。旧报告「26.57 s vs 26.92 s，噪声内未见退化」的采样
处于多 agent 共享负载下，噪声远大于差异，该结论不成立；seq_cst 全序化有约一成可测代价。

## 9. 32 位附加冒烟（非四组合矩阵项）

```
g++ -m32 -std=c++11 -O2 ... rc=0 warnings=0
bin/unittests-g-c11-m32: ELF 32-bit LSB pie executable, Intel i386
Running 1 iteration of all unit tests for moodycamel::ConcurrentQueue.
All tests passed.
```

CQ 在 ILP32 上使用 `atomic<size_t/uint32_t/指针>`（≤4 字节），未实例化 8 字节原子，故该冒烟
不直接触发 R3 的 `atomic<uint64_t>` 对齐修复；仅作 32 位可移植性附加证据。clang++ `-m32`
严格档（含 `-Watomic-alignment`）三公开头 0 告警。

## 10. 其它

- `git diff eaa82dc4 fbe61649 -- example/concurrentqueue` = 空（移植代码零改动）。
- `git diff --stat 2303137c fbe61649 -- example/concurrentqueue`：
  `781 insertions(+) / 534 deletions(-)`（含新增 `internal/cxx14_compat.hpp` 262 行）。
- `wc -l internal/cxx14_compat.hpp` = 262。
