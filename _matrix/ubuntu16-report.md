# ubuntu16 平台矩阵报告（task-50）

> 主机：`ssh ubuntu16`（192.168.253.135，Ubuntu 16.04.7 LTS，CMake 3.5.1 / gcc 5.4.0 / clang 3.8.0 / Python 3.5.2 / 32 位 multilib 已装）
> 执行器：`_matrix/run_matrix.sh`（CMake 3.5 走 3.x 旧入口：`cd build && cmake .. && make -j2 && ctest`）
> 冻结快照：**两者同快照 `63239d6`**（= main `cd2740a` + 本任务 4 项修复：C++14 std::atomic 参考侧 libatomic 探测 / 老 clang pragma 兼容 / chrono oracle -m32 未用变量 / `run_matrix.sh` 可选 `-F` ssh 配置）。快照内容与最终 `test(platform)` 提交的改动文件一致；`git archive` 冻结构建，不受 main HEAD 滚动影响。
> 结果文件：`_matrix/results/ubuntu16-<cc>-<opt>-<arch>.txt`（16 个，逐配置单行 RESULT）。
> 环境探测细节见 `_matrix/ubuntu16.md`。

## 1. 结论

- **配置完成度 16/16**（gcc5.4 × Debug/O1/O2/O3 × 64/32 + clang3.8 × 同 8 档）。
- **gcc5.4：8/8 配置 PASS**，每配置 **319/319**，**0 warning**。
- **clang3.8：8/8 配置 PASS**，每配置 **320/320**，**0 warning**（修复后 clean 重跑）。
- **32 位 multilib 真实可跑**（gcc/clang `-m32` 编译运行 OK），16 配置无 N/A。
- CMake 3.5.1 configure 0 失败；旧入口 `cmake ..` 正常；Python 3.5.2 < 3.6 的 Python 门禁按设计 SKIP（§4，可审计）。
- 失败项均归因为**测试/平台基础设施缺陷**（非库缺陷），已在本任务内最小修复并 clean 重跑验证；无 allowlist/放行。

## 2. 矩阵表（16/16 全 PASS，0 warning）

| # | 配置 | configure | build | warning | ctest | 结果 |
|---|---|---|---|---|---|---|
| 1 | gcc-Debug-64 | OK（CMake 3.5 旧入口） | OK | **0** | **319/319** | ✅ PASS |
| 2 | gcc-Debug-32 | OK | OK | **0** | **319/319** | ✅ PASS |
| 3 | gcc-O1-64 | OK | OK | **0** | **319/319** | ✅ PASS |
| 4 | gcc-O1-32 | OK | OK | **0** | **319/319** | ✅ PASS |
| 5 | gcc-O2-64 | OK | OK | **0** | **319/319** | ✅ PASS |
| 6 | gcc-O2-32 | OK | OK | **0** | **319/319** | ✅ PASS |
| 7 | gcc-O3-64 | OK | OK | **0** | **319/319** | ✅ PASS |
| 8 | gcc-O3-32 | OK | OK | **0** | **319/319** | ✅ PASS |
| 9 | clang-Debug-64 | OK | OK | **0** | **320/320** | ✅ PASS |
| 10 | clang-Debug-32 | OK | OK | **0** | **320/320** | ✅ PASS |
| 11 | clang-O1-64 | OK | OK | **0** | **320/320** | ✅ PASS |
| 12 | clang-O1-32 | OK | OK | **0** | **320/320** | ✅ PASS |
| 13 | clang-O2-64 | OK | OK | **0** | **320/320** | ✅ PASS |
| 14 | clang-O2-32 | OK | OK | **0** | **320/320** | ✅ PASS |
| 15 | clang-O3-64 | OK | OK | **0** | **320/320** | ✅ PASS |
| 16 | clang-O3-32 | OK | OK | **0** | **320/320** | ✅ PASS |

> 计数差异：clang 比 gcc 多 1 项 = `cxx14_cross_compile_fail_repro_void_neg`
> （clang 拒绝 `void*` 裸指针构造 shared_ptr，gcc5.4 接受 → gcc SKIP）。
> 本地同快照全量 ctest = 343（含 Python 门禁可运行的 24 项 infra）；ubuntu16 Python 3.5 下
> 这些 infra 用例按设计 SKIP，故实跑 319/320。

## 3. 失败与修复（全部为测试/平台基础设施，非库缺陷）

### F1 clang<4：`atomic_types_test.cpp` 无 `__is_trivially_destructible` → build FAIL
- 现象：clang3.8 全配置 build 失败：`tests/unit/atomic/atomic_types_test.cpp:28-30: error: expected '(' for function-style cast or type construction`。
- 根因：trivially-destructible 编译期断言在 `#if defined(__clang__)` 分支使用 clang 4+ 才有的内建。
- 最小复现：`clang++ -std=c++98 -pedantic -Wall -Wextra -Iinclude -c tests/unit/atomic/atomic_types_test.cpp`（clang 3.8）。
- 修复：main `b9db8c4`（rev-consumer）改为 `#if defined(__clang__) && __clang_major__ >= 4`，clang<4 明确 SKIP 该断言（原子实现仍由 gcc/clang>=4/MSVC 断言锁定，非放行）。本矩阵在修复后快照验证 clang build 通过。

### F2 clang3.8：C++14 oracle 参考侧 `std::atomic::is_lock_free()` 链接缺 libatomic
- 现象：build 到 93% 时 `cxx14_test_unit_atomic_atomic_diff_test` 链接失败：`undefined reference to __atomic_is_lock_free`（来自 `libcxx14_oracle_unit_atomic_atomic_diff_test_std.a` 的 `std::__atomic_base<int>::is_lock_free()`）。
- 根因：clang3.8 无 `__atomic_is_lock_free` 内建，libstdc++ 5.4 的 `<atomic>` 头把它当外部函数 → **oracle std 参考侧**需要链接 libatomic（gcc 各版本/架构能内联，无需）。
- 最小复现（ubuntu16）：`clang++ -std=c++14` + `std::atomic<int> a; a.is_lock_free();` → 未加 `-latomic` 时 undefined reference；加后链接运行 OK。
- 修复（本任务）：根 `CMakeLists.txt` 增加 **C++14 std::atomic 参考侧 libatomic 能力探测**（编译+链接 `is_lock_free`/`fetch_add`/`compare_exchange`，不按编译器名/版本硬编码；gcc 64/32 判定无需即不加链接）；`tests/CMakeLists.txt` 仅对 **oracle/std 参考侧测试目标** 链接探测到的 libatomic。

### F3 clang3.8 -m32：chrono oracle 参考侧 `-Wunused-const-variable`（每配置 1 条）
- 现象：clang -m32 4 配置 build 通过但 1 条 warning：`tests/unit/chrono/oracle/oracle_contract_stdref.cpp:41: unused variable 'k_near_max'`。
- 根因：`k_near_max` 仅被 `__SIZEOF_INT128__` 宽中间量路径（`CHRONO_ORACLE_STD_WIDE_RATIO=1`）使用；clang3.8 -m32 无 `__int128` → 该路径编译为 golden 常量，变量悬空。
- 修复（本任务）：定义处加 `#if defined(__SIZEOF_INT128__)` 门控（64 位/有宽整数的平台行为不变）。

### F4 老 clang pragma 兼容（修复后 clang 告警 12–13 → 0）
- 现象：clang3.8 每配置 12–13 条 `unknown warning group '-Wself-assign-overloaded', ignored [-Wunknown-pragmas]`（container/error/functional 等 12 个测试 TU）。
- 根因：测试源用 `__has_warning("-Wself-assign-overloaded")` 门控 pragma，但 clang3.8 对未知 warning 组**误报为真**，随后 pragma 触发 unknown-pragmas。
- 修复（本任务）：根 `CMakeLists.txt` 增加**真实 pragma 能力探测**（`-Werror -Wunknown-pragmas` 编译含该 pragma 的 TU）；不支持时**仅测试 TU** 加 `-Wno-unknown-pragmas`（库头/真实代码告警不受影响；gcc 与 clang≥13 行为不变）。

## 4. SKIP 审计（319/320 与本地 343 的构成）

| SKIP 类 | 数量（gcc/clang） | 依据 | 备注 |
|---|---|---|---|
| Python 门禁（需 Python ≥3.6，当前 3.5.2） | 24 / 23 | `run_all` Python 门禁按设计 SKIP（cfg.log 审计） | 不降低严格性、不改脚本；现代平台全量执行 |
| `cxx14_cross_compile_fail_repro_void_neg` | 1 / 0 | gcc5.4 接受 `void*` 裸指针构造，负向用例不适用 → SKIP | clang 拒绝 → 注册并 PASS |
| **合计** | **343 − 319 = 24** / **343 − 320 = 23** | 全部为可审计 SKIP，非 allowlist | oracle 参考侧无 SKIP（gcc5.4/clang3.8 均支持 C++14） |

## 5. 可复跑入口

```bash
# 冻结快照 63239d6 内（本任务实测）
bash _wt/u16-frozen/_matrix/run_gcc_final.sh
bash _wt/u16-frozen/_matrix/run_clang_final.sh
bash _wt/u16-frozen/_matrix/run_clang32_final.sh

# 单配置（main 根目录）
bash _matrix/run_matrix.sh ubuntu16 ubuntu16-gcc-O2-64 gcc g++ O2 64
CXX14_SSH_CONFIG=/path/to/ssh_config bash _matrix/run_matrix.sh ubuntu16 ...   # 可选 -F
```

## 6. 交付改动

| 文件 | 内容 |
|---|---|
| `CMakeLists.txt` | C++14 std::atomic 参考侧 libatomic 能力探测；老 clang pragma 能力探测 |
| `tests/CMakeLists.txt` | oracle/std 参考侧目标按探测链接 libatomic；不支持 pragma 的老 clang 测试 TU 关闭 `-Wunknown-pragmas` |
| `tests/unit/chrono/oracle/oracle_contract_stdref.cpp` | `k_near_max` 按 `__SIZEOF_INT128__` 门控（-m32 clang 未用变量告警） |
| `_matrix/run_matrix.sh` | 可选 `CXX14_SSH_CONFIG`（`-F`）与 `CXX14_SSH_OPTS`，绕开受限 ssh_config |
| `_matrix/ubuntu16.md` / `_matrix/ubuntu16-report.md` / `_matrix/results/ubuntu16-*.txt` | 环境探测、矩阵报告、16 配置结果 |
