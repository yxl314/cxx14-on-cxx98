# ConcurrentQueue 移植复验证据（二轮：main `7fd6b228`）

- worktree：`/home/wpx/桌面/tmp/main-project/cxx14-ex-cq`（分支 `example/concurrentqueue`）
- 库基线：**`7fd6b228`**（`merge fix/iterator-range-tag`：B9/B6 `5700aa09` + N1 `19702b9f` pair/tuple swap 兜底修复）
- 合并：`git merge main` 无冲突，合并提交 **`0a3fa544`**（上一本地提交 `f375b7dd` = 一轮报告）
- 移植代码状态：`git diff eaa82dc4 7fd6b228 -- example/concurrentqueue` = **空**（零改动）
- 工具链：g++ 15.2.0、clang++ 22.1.2
- 构建/日志根目录（仓库外）：`/home/wpx/桌面/tmp/.comment-clean/ex-cq/`
- 运行约束：≤3 核、严格串行、未用系统 `/tmp`
- 说明：本文件只记录**二轮增量**；一轮（`fbe61649`）证据见 `logs/revalidate-2026-12-11.md`。

## 1. 结论

新库头（N1 + iterator B6/B9）下，CQ 移植**无回归**：4/4 构建、45/45×4、8 轮压力（O1/O2）、TSan（45/45 + 3 条脚手架）、6 最小复现、`-m32` 冒烟全部与一轮一致。

## 2. 构建矩阵（4/4，`-O1 -pthread`）

| 组合 | 构建 | unittests |
|---|---|---|
| g++ c++11 | rc=0（0 warning） | 45/45 |
| g++ c++14 | rc=0 | 45/45 |
| clang++ c++11 | rc=0（14 s） | 45/45 |
| clang++ c++14 | rc=0（10 s） | 45/45 |

```
Running 1 iteration of all unit tests for moodycamel::ConcurrentQueue.
...
All tests passed.
```

## 3. 并发压力

| 运行 | 结果 |
|---|---|
| g++ c++11 `-O1` × 8 | 45×8 全过（7 s，负载偏高） |
| g++ c++11 `-O2` × 8 | 45×8 全过（6 s） |
| clang++ c++14 `-O2` × 3 | 45×3 全过（2 s） |

## 4. 警告与 include 闭包

```
strict header warnings (3 public headers, -Wall -Wextra -Wpedantic -Wconversion):
  g++ c++11 = 0, g++ c++14 = 0, clang++ c++11 = 0, clang++ c++14 = 0
unittests -Wall -Wextra:
  2 warning，均为基线自带 -Wself-move（ProducerToken / BlockingConcurrentQueue<int,MallocTrackingTraits>）
include closure (g++ -std=c++11 -M):
  host-concurrency-headers=0
  cxx14-headers=140
```

## 5. TSan（clang++ c++11 `-O1 -g -fsanitize=thread`，`--iterations 1`）

```
build rc=0 warnings=0
run rc=66  passed=45  warnings=3
SUMMARY: ThreadSanitizer: data race .../tests/unittests/unittests.cpp:4825:20 in ...core_thread_local()...
SUMMARY: ThreadSanitizer: data race .../tests/unittests/unittests.cpp:4892:19 in ...core_free_list()...
SUMMARY: ThreadSanitizer: data race .../tests/unittests/unittests.cpp:4949:19 in ...core_spmc_hash()...
All tests passed.
ThreadSanitizer: reported 3 warnings
访问点含 cxx14:: 的帧数（#0 单行）= 0
```

与一轮逐条一致（3 条均为测试脚手架 `std::vector<bool>` 并发位写，队列/本库/适配层 0 条）。

## 6. 最小复现（6/6 仍 REPRODUCED，rc=1）

R01–R06 编译失败原样（`memory_order_relaxed is not a member of cxx14`、`is_move_constructible` 静态断言、
`no matching function for call to move(T)` 等），与一轮/初次移植逐字相同。

## 7. 附加：`-m32` 冒烟

```
g++ -m32 -std=c++11 -O2 ... rc=0 warnings=0
bin/unittests-g-c11-m32b: ELF 32-bit LSB executable, Intel i386
Running 1 iteration of all unit tests...
All tests passed.   # 45/45
```

## 8. 性能（本轮抽样不可用）

二轮重建后做了 2 对 `-O2` 8 轮交替抽样：`baseline 6359 ms / port 5754 ms`、`baseline 4933 ms / port 6695 ms`
——构建机当时有多个 agent 并发负载（load 波动大），两组方向相反，**不可用于结论**。
性能结论仍沿用一轮静载 8 对测量（基线均值 4210 ms、移植 4615 ms，+9.6%）；N1/iterator 改动不在 CQ 热路径，未重估。

## 9. 迁移评估相关探针（B13，只评估）

```
standalone #include "concurrentqueue.h"          rc=0
standalone #include "blockingconcurrentqueue.h"  rc=0（内部包含 concurrentqueue.h）
standalone #include "lightweightsemaphore.h"     rc=1 errors=13
    ./lightweightsemaphore.h:281: error: 'cxx14' in namespace '::' does not name a type
```

→ `lightweightsemaphore.h` 当前**不是单头自足**（使用 `::cxx14::make_signed/atomic` 但无任何 cxx14 include，
依赖 concurrentqueue.h 先包含伞头）——迁移时应顺带补 include（PORTING.md §11.3 M5；1.1.0 快照重排后编号，原 §14.3）。

B13 迁移站点统计（剥离注释后）：显式 `std::` 限定点 **108**（concurrentqueue.h 39 / blocking 5 /
lightweightsemaphore 12 / unittests.cpp 49 / systemtime.h 1 / systemtime.cpp 2），其中 `max_align_t` 2 处
暂缓（对齐阈值语义，见 PORTING.md §11.5（原 §14.5））；可机械替换 106 处 + 测试脚手架裸定宽 13 处。
详见 `PORTING.md` §11（B13 迁移；1.1.0 快照重排后编号，原 §14）。
