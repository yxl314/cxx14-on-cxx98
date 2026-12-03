# macOS 最终矩阵执行报告（8 组）

> **历史证据（非当前基线，不得作为豁免依据）**：本文是 `main = 1e2da92` 时点的 macOS 8 组
> **历史失败报告**（DEP-FAIL，0 个用例执行）；根因（原子头标识符与 macOS 预定义宏冲突）已在后续
> `a7ef49c` 修复。文末“临时诊断验证两个 Debug 组合 84/84 通过”只是**远端一次性暂存副本上的诊断数据，
> 不是当前基线结果**；当前 macOS 结果必须按新基线重跑矩阵后才有效。本文任何数字
> **不得引用为“已通过/可放行”依据**，也不构成 allowlist/baseline/skip 豁免口径。
> 历史快照统一索引见 [历史文档索引](历史文档索引.md)。

- 日期：2026-12-03
- 基线：`main = 1e2da92`；工作树 `/tmp/platform-team/p64`，分支 `platform/p64`
- 执行机：macOS 15.7.7（Darwin 24.6.0，x86_64，8 核）经 `ssh macos`
- 范围：macOS 2 工具链（Apple clang 17 / GNU g++-14）× 64 位 × 4 优化档 = **8 组**；32 位客观不存在
- 执行器：`tools/cross_matrix/drive_matrix.sh --only macos`（未改动），`run_group.py` 单进程串行
- 结果：**8/8 组在依赖编译阶段失败（DEP-FAIL libs.cpp），0 个用例被执行**；根因是库头
  标识符与 macOS 预定义宏冲突，与执行器/机器无关。修复后已用临时诊断验证两个 Debug 组合
  各 84/84 通过。

## 1. 执行命令与口径

```bash
# 先核对组表（不联网、不执行）
tools/cross_matrix/drive_matrix.sh --only macos --dry-run \
  --results /tmp/platform-team/final-matrix/macos
# → 理论 16，组表有效 8，P28 排除 0，组表未列 8（32 位结构性不存在，不伪造 UNSUPPORTED）

# 真实执行（一机一组合、run_group 单进程、--jobs 1）
tools/cross_matrix/drive_matrix.sh --only macos --jobs 1 \
  --results /tmp/platform-team/final-matrix/macos
```

- 工具链路径按矩阵清单：`/usr/bin/clang++`（Apple clang 17，链接需 `-lc++abi`，组表已带）、
  `/usr/local/bin/g++-14`；`python3` 为系统 3.9.6。
- 该执行路径为 `run_group.py` 直编（不依赖 CMake/ninja，P56 的 `/usr/local/bin/cmake` 口径
  在本路径不涉及）。
- 串行与机器锁证据：`/tmp/platform-team/final-matrix/macos/serial.log` 与 `macos.log` 的
  `LOCK-WAIT` / `LOCK-ACQUIRED`（mkdir 锁，macOS 无 flock）/ `GROUP-START` / `GROUP-END` /
  `HOST-DONE` UTC 时间戳；8 组依次串行，同机无并发。

## 2. 真实执行结果：8 组全部失败于依赖编译

设备日志（`/tmp/platform-team/final-matrix/macos/macos.log`）显示 8 组均在
`DEP-FAIL libs.cpp` 处终止，`rc=2`，无任何用例被执行：

| 组 | 优化档 | GROUP-END rc | 状态 | 执行用例数 |
| --- | --- | --- | --- | --- |
| macos-clang64 | Debug | 2 | DEP-FAIL libs.cpp | 0/84 |
| macos-clang64 | O1 | 2 | DEP-FAIL libs.cpp | 0/84 |
| macos-clang64 | O2 | 2 | DEP-FAIL libs.cpp | 0/84 |
| macos-clang64 | O3 | 2 | DEP-FAIL libs.cpp | 0/84 |
| macos-gnu-gcc14-64 | Debug | 2 | DEP-FAIL libs.cpp | 0/84 |
| macos-gnu-gcc14-64 | O1 | 2 | DEP-FAIL libs.cpp | 0/84 |
| macos-gnu-gcc14-64 | O2 | 2 | DEP-FAIL libs.cpp | 0/84 |
| macos-gnu-gcc14-64 | O3 | 2 | DEP-FAIL libs.cpp | 0/84 |

- 8 组的首个（也是唯一）编译错误相同：
  `cxx14/detail/platform/compiler/atomicity.hpp:155:10: error: expected expression` /
  `(void)__weak;`
- 因 `run_group.py` 在依赖编译失败时提前退出，未生成各组 JSON → `summary.tsv` 8 行均为
  `MISSING`（这是失败记录，不是通过）。
- 排除清单：`exclusions.tsv` 0 项（8 组即组表全部有效组合）。

## 3. 根因：库头标识符 `__weak` 与 macOS 预定义宏冲突

- Apple clang 预定义（`clang++ -dM -E` 实测）：
  `#define __weak __attribute__((objc_gc(weak)))`
- macOS GNU g++-14 预定义（实测）：`#define __weak`（展开为空）
- Linux 的 g++/clang++ 均**未**定义该宏（实测），故此前 Linux 矩阵未暴露。
- 库内 `__weak` 作为普通参数名/局部名，共 **8 处、2 个文件**（发起提交
  `b939383`「原子：原子计数和底层操作统一走同一套实现」）：
  - `src/include/cxx14/detail/platform/compiler/atomicity.hpp`：5 处
    （第 122/125 行 builtins 转发分支、第 152/155 行 fallback 分支，含 `(void)__weak;`）
  - `src/include/cxx14/atomic/atomic.hpp`：3 处
    （第 797/801 行 `__atomic_compare_exchange_n_shim` 参数与 `(void)__weak;`，第 800 行注释）
- 冲突后果：`bool __weak,` / `(void)__weak;` 被宏改写为 `bool ,` / `(void);` 或
  `(void)__attribute__((objc_gc(weak)));`，任一被编译的原子头入口都会编译失败。
  这是**库代码问题**（非测试、非环境、非执行器），阻塞 macOS 全部 8 组。

## 4. 临时诊断验证（不改仓库代码）

为确认“仅此一处阻塞、修后矩阵可跑通”，在 **macOS 远端一次性暂存副本**
（`/Users/wpx/cxx14-p7-matrix`，每次矩阵都会清空重建，不属于仓库）上把上述 8 处
`__weak` 临时改名为 `__weak_p`，然后手工单组运行（同一机器锁、单进程）：

| 诊断组合 | 结果 | 用时 | 警告 |
| --- | --- | --- | --- |
| diag-clang64-Debug（Apple clang 17） | **pass=84 fail=0 total=84** | 213.6s | 0 |
| diag-gcc14-Debug（GNU g++-14） | **pass=84 fail=0 total=84** | 209.4s | 169（基线 `-Wlong-long` 等） |

- JSON 证据：`/tmp/platform-team/final-matrix/macos/diag/diag-clang64-Debug.json`、
  `diag-gcc14-Debug.json`；运行日志 `/tmp/macos-diag.log`。
- 历史诊断结论：除 `__weak` 宏冲突外，macOS 当时 main（`1e2da92`）在 Debug 档没有其它用例级失败；
  该诊断不是当前基线结果，修复后 8 组需按新基线重跑才有效（每组约 3.5 分钟，8 组约 30 分钟）。

## 5. 修复建议（待库代码负责人处理）

1. 把两个文件中 8 处 `__weak` 统一改名为不冲突的合法名字（如 `__is_weak`；
   同时更新第 800 行注释），纯参数名/局部名改动，无公开接口或 ABI 语义变化。
2. 修复后重跑同一命令：
   ```bash
   tools/cross_matrix/drive_matrix.sh --only macos --jobs 1 \
     --results /tmp/platform-team/final-matrix/macos
   ```
   预期 8 组均 PASS，summary.tsv 产生真实 pass/fail 数字。
3. 可考虑在矩阵预检中加一条“库头不得使用 Darwin/ObjC 预定义宏名”的静态检查
   （本次全仓扫描仅 `__weak` 命中；`__block`/`__strong` 等其它 ObjC 宏名未出现）。

## 6. 边界与未执行项

- 只执行 macOS 本机 8 组；未跑其它设备、未跑全量 Linux/MSVC 矩阵。
- 同机无并发：8 组串行、单进程，机器锁获取/释放时间戳见 `serial.log` / `macos.log`。
- 未修改仓库任何源码或库头；第 4 节仅为远端一次性暂存副本上的诊断改名。
- 本次未跑测试用例（0/84×8），`summary.tsv` 的 MISSING 为真实失败记录；诊断数据单独标注。

## 7. 证据路径

- 驱动日志：`/tmp/platform-team/final-matrix/macos/macos.log`
- 串行/锁证据：`/tmp/platform-team/final-matrix/macos/serial.log`、`macos.console.log`
- 组计划与排除：`/tmp/platform-team/final-matrix/macos/plan/macos.tsv`、`exclusions.tsv`
- 汇总（本次全 MISSING）：`/tmp/platform-team/final-matrix/macos/summary.tsv`
- 诊断验证：`/tmp/platform-team/final-matrix/macos/diag/*.json`、`/tmp/macos-diag.log`
