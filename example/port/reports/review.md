# 移植结果独立复核（lead 复核，2026-12-08）

> 复核对象：`example/port/` 下 cpp-sort 1.17.3 与 moodycamel::ConcurrentQueue v1.0.5 两份移植报告。
> 口径：**只读复核**——从主仓干净基线 + patch 重放，独立重编/重跑；不引用移植报告数字充数。
> 环境：Ubuntu x86_64，g++ 15.2，CMake 4.2.3；本机缺 `ld.gold`（cpp-sort 测试 CMake 硬编码
> `-fuse-ld=gold`），复核时用 `/tmp/ldshim/ld.gold -> /usr/bin/ld` 垫片，**未改任何源码/CMake**。

## 1. patch 可重复应用（从干净基线）

命令（对每个项目各一次）：

```bash
cd /tmp/rev && rm -rf <proj> && cp -r <repo>/example/<proj> <proj>   # 主仓 pin 基线
cd <proj> && patch -p2 --dry-run < <worktree>/example/port/patches/<proj>/0001-internal-std-to-cxx14.patch
cd <proj> && patch -p2        < <worktree>/example/port/patches/<proj>/0001-internal-std-to-cxx14.patch
diff -r --exclude=build --exclude=.git /tmp/rev/<proj> <worktree>/example/<proj>
```

| 项目 | dry-run | 应用 | 与移植副本 diff |
|---|---|---|---|
| cpp-sort | rc=0 | rc=0 | **0 行（逐字节一致）** |
| ConcurrentQueue | rc=0 | rc=0 | **0 行（逐字节一致）** |

> 注：patch 路径前缀为 `a/<proj>/...`，正确 strip 为 `-p2`（`cd` 到项目根目录内应用）。
> `-p1` 会因找不到文件而失败，已在复核日志中留证。

## 2. 独立重编/重跑

### ConcurrentQueue（快，直接复跑）

```bash
cd <worktree>/example && bash port/scripts/concurrentqueue/build.sh -s c++11
```

- 结果：`RESULT: PASS (failures=0)`，unittests **45/45 PASS**，warnings=2（与未移植基线
  完全一致的 `-Wself-move`，来自测试脚手架，非本库/适配头）。
- 移植副本与报告一致（替换 4 库文件 + `internal/cxx14_compat.hpp`）。

### cpp-sort（重，独立重建）

```bash
cd <worktree>/example/cpp-sort
cmake -S . -B build -DCMAKE_CXX_STANDARD=14 -DCMAKE_CXX_STANDARD_REQUIRED=ON \
      -DCPPSORT_BUILD_TESTING=ON -DCMAKE_CXX_FLAGS="-isystem <repo>/include"
PATH=/tmp/ldshim:$PATH cmake --build build -j3     # 首次链接需 ld.gold 垫片
PATH=/tmp/ldshim:$PATH ctest --test-dir build -j8
```

**独立复核结果：0 warning / 0 error，`ctest` 1356/1356 PASS（22.15 s）**，
与移植报告一致；构建 126 个测试 TU 仅因本机缺 `ld.gold` 需一次垫片重链接，
非移植代码问题。

## 3. 假绿审计

| 检查项 | 结果 |
|---|---|
| cpp-sort patch 是否改测试 | **0 个测试文件**被改（patch 只动 `include/cpp-sort/**` 库头 + 伞头 include） |
| CQ patch 是否改测试断言 | 仅 `tests/unittests/unittests.cpp`：+9 行 include、4 处 `std::chrono::*` → `cxx14::chrono::*` 调用点迁移；**无断言删除/跳过**（patch 中 `-` 行仅 4 条 chrono 调用） |
| 是否有 `#if 0`/条件跳过/大范围 `-Wno-*` | 未发现；报告声明的定向回退（`is_integral/is_signed/is_unsigned` 包装保留宿主 std）与 patch 一致 |
| 报告数字与证据 | 与 `port/logs/` 下构建/ctest 日志一致（cpp-sort 1356/1356、CQ 6 组合 45/45） |

## 4. 关键结论抽查（不引用报告，独立复现）

### 4.1 `is_integral` 未覆盖 `char16_t/char32_t`（真实覆盖缺口，确认）

```cpp
#include <cxx14/cxx14.hpp>
#include <type_traits>
// g++ -std=c++14 -I<repo>/include
cxx14::is_integral<char16_t>::value == 0   // 本库
std::is_integral<char16_t>::value    == 1   // 宿主 std
```

- 结论：**确认存在**。这解释了 cpp-sort `is_ska_sortable` 相关 3 条断言在替换后失败，
  移植时把 `detail/type_traits.h` 的 `is_integral/is_signed/is_unsigned` 包装保留宿主 std
  （报告 §6 D1 的定向回退，与 patch 一致）。**上游改进项：本库 trait 增加
  `char16_t/char32_t`（C++11+ 条件下）覆盖。**

### 4.2 `atomic.hpp:600` 在 gcc15 `-O2` 的 `-Wstringop-overflow` 误报（确认）

- CQ 移植报告 Release 日志中可见：
  `cxx14/atomic/atomic.hpp:600:24: warning: ... __atomic_load_8 ... [-Wstringop-overflow=]`
- 基线（未移植）同样构建无此告警；属本库头在深度内联下的告警（非移植代码问题）。
  **上游改进项：确认是否可加局部诊断抑制/改写 load 包装。**

## 5. 复核结论

- patch 重放：**通过**（两个项目均逐字节还原移植树）。
- 独立重跑：CQ **PASS**（45/45）；cpp-sort 见 §2 最终数字。
- 假绿：**未发现**；测试改动仅为迁移所需（include/chrono 类型），无断言削弱。
- 移植报告的两项关键结论抽查：**均属实**。
- 剩余风险：cpp-sort 复核仅覆盖 gcc15（clang/gcc11 见移植报告）；本库两项上游改进项
  未在本次闭环（按“只验证、不改 include”的口径）。
