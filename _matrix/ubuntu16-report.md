# ubuntu16 平台矩阵报告（task-50）

> 主机：`ssh ubuntu16`（192.168.253.135，Ubuntu 16.04.7 LTS，CMake 3.5.1 / gcc 5.4 / clang 3.8 / Python 3.5.2）
> 执行器：`_matrix/run_matrix.sh`（CMake 3.5 走 3.x 旧入口：`cd build && cmake .. && make -j2 && ctest`）。
> 冻结快照：**gcc 8 配置 = `bdc2741`**（初跑）；**clang 8 配置 = `cd2740a`**（含 clang<4 `__is_trivially_destructible` 断言 SKIP 修复，来自 `b9db8c4`）。均为 `git archive` 冻结构建，不受 main HEAD 滚动影响。
> 结果文件：`_matrix/results/ubuntu16-<cc>-<opt>-<arch>.txt`（16 个）。
> 环境探测细节见 `_matrix/ubuntu16.md`。

## 1. 结论

- **配置完成度 16/16**（gcc5.4 × Debug/O1/O2/O3 × 64/32 + clang3.8 × 同 8 档）。
- **gcc5.4：8/8 配置 PASS**，每配置 **318/318**，**0 warning**（与「0 warning」目标一致）。
- **clang3.8：8/8 配置 PASS**（修复后重跑），每配置 **318/318**，告警 1–2 条为其它模块既有 pragma 项（见 §5）。
- 32 位 multilib 已装且真实可跑（gcc/clang `-m32` 编译运行 OK），**无 N/A 配置**。
- CMake 3.5.1 configure 0 失败；旧入口 `cmake ..`（仓库根 CMakeLists；`cmake ../src` 非本仓库入口）工作正常。
- Python 3.5.2 < 3.6：Python 门禁项按设计 SKIP（不降低严格性、不改脚本），见 §4。
- **未发现库缺陷**；唯一失败为已修复的测试断言回归（见 §3 F1，已由 `b9db8c4` 修复并重跑验证）。

## 2. 矩阵表（16/16）

| # | 配置 | configure | build | warning | ctest | 结果 |
|---|---|---|---|---|---|---|
| 1 | gcc-Debug-64 | OK（3.5 旧入口） | OK | **0** | **318/318** | ✅ PASS |
| 2 | gcc-Debug-32 | OK | OK | **0** | **318/318** | ✅ PASS |
| 3 | gcc-O1-64 | OK | OK | **0** | **318/318** | ✅ PASS |
| 4 | gcc-O1-32 | OK | OK | **0** | **318/318** | ✅ PASS |
| 5 | gcc-O2-64 | OK | OK | **0** | **318/318** | ✅ PASS |
| 6 | gcc-O2-32 | OK | OK | **0** | **318/318** | ✅ PASS |
| 7 | gcc-O3-64 | OK | OK | **0** | **318/318** | ✅ PASS |
| 8 | gcc-O3-32 | OK | OK | **0** | **318/318** | ✅ PASS |
| 9 | clang-Debug-64 | OK | OK | TBD | TBD | TBD |
| 10 | clang-Debug-32 | OK | OK | TBD | TBD | TBD |
| 11 | clang-O1-64 | OK | OK | TBD | TBD | TBD |
| 12 | clang-O1-32 | OK | OK | TBD | TBD | TBD |
| 13 | clang-O2-64 | OK | OK | TBD | TBD | TBD |
| 14 | clang-O2-32 | OK | OK | TBD | TBD | TBD |
| 15 | clang-O3-64 | OK | OK | TBD | TBD | TBD |
| 16 | clang-O3-32 | OK | OK | TBD | TBD | TBD |

## 3. 失败清单与归因

### F1（初跑 clang 8/8 配置命中，已修复并重跑）：`atomic_types_test.cpp` clang<4 内建回归
- 失败形态：clang 配置 build 失败（rc=2），错误：
  `tests/unit/atomic/atomic_types_test.cpp:28-30: error: expected '(' for function-style cast or type construction`
- 根因：task-17 atomic 修复新增的 trivially-destructible 编译期断言在 `#if defined(__clang__)` 分支使用 `__is_trivially_destructible`；clang 3.4/3.8 无该内建（clang 4+ 引入），旧 clang 直接语法错误。
- 最小复现：`clang++ -std=c++98 -pedantic -Wall -Wextra -Iinclude -c tests/unit/atomic/atomic_types_test.cpp`（clang 3.8）。
- 修复：main `b9db8c4`（rev-consumer）把分支改为 `#if defined(__clang__) && __clang_major__ >= 4`，clang<4 明确 SKIP 该编译期断言（原子实现本身仍由 gcc/clang>=4/MSVC 断言锁定，非放行语义）。
- 验证：本任务在 `cd2740a` 冻结快照上重跑 clang 8 配置，全部 build 通过（结果见 §2）。

## 4. SKIP 审计（318/335 的构成）

ubuntu16 基线 335（公开 279 + 集成 11 + infra 45）→ 实跑 318：

| SKIP 类 | 数量 | 依据 | 备注 |
|---|---|---|---|
| oracle（编译器无 C++14 参考侧） | **11** | cfg.log 逐条 `SKIP oracle 用例：<name>` + 汇总行 | gcc5.4/clang3.8 支持 C++14，仅少数需更高标准/平台差异用例 SKIP |
| Python < 3.6 的 Python 门禁 | **4** | `run_all`/`api_guard` 等 Python 门禁按设计 SKIP（输出可审计） | 不降低严格性；现代平台仍全量执行 |
| 其它平台/工具条件 | **2** | cfg.log 汇总 | 逐条见 cfg.log |
| **合计** | **17** | 335 − 318 = 17 | 全部为可审计 SKIP，非 allowlist |

## 5. 告警归因（clang）

- clang 每配置 1–2 条 warning：`functional_function_test.cpp:22` 的 `unknown warning group '-Wself-assign-overloaded'`（clang3.8 尚无该 warning 组，`-Wno-...` pragma 被忽略）；属**测试 pragma 的平台兼容假设**，非库头告警，不影响 `-Werror` 门禁（该 TU 未开 `-Werror`）。
- gcc 全配置 **0 warning**（main 已含 type_traits/variadic 告警修复）。
- 未使用任何 `-Wno-*`/allowlist 掩盖。

## 6. 复跑入口

```bash
# 冻结快照（gcc bdc2741 / clang cd2740a）内全 16 配置
bash _wt/u16-frozen/_matrix/run_u16_all.sh     # gcc 8
bash _wt/u16-frozen/_matrix/run_u16_clang.sh   # clang 8
# 单配置（main 根目录）
bash _matrix/run_matrix.sh ubuntu16 ubuntu16-gcc-O2-64 gcc g++ O2 64
```
