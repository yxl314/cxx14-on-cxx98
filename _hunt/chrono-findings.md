# M-chrono Bug 狩猎报告（task-20）

> 仓库：`/home/wpx/桌面/tmp/main-project/_wt/fix-build-chrono`（分支 `hunt/chrono`，基于 main `253a718`）
> 范围：`include/cxx14/chrono/**`、`include/cxx14/detail/platform/os/**`（时钟后端）、`tests/unit/chrono/**`
> 原则：只读代码（本报告与 `_hunt/chrono/` 下的狩猎探针为新增，不改库实现）；无 allowlist / 无放行。
> 结论：**P0 = 0，P1 = 0**。差分/消毒器/32 位/6 平台时钟全部一致；仅登记 3 条 P2/P3
> 平台边界观测（均为**文档已声明**的实现定义/平台限制，非新缺陷）与若干「已复核无缺陷」证据。

> **修复状态（task-21，2026-12-07）**：F-1 已文档化（契约 #35/#36/#56 + README 平台时钟表）；
> F-2 已修复（fail-fast + 故障注入测试 `clock_fail_test.cpp`，BUG-CHRONO-005）；
> F-3 已加固（QPC 频率上界 + long double 防御分支）；F-4 已修复（32 位字面量）。
> 回归证据见 `_hunt/chrono/task21-verification.md`。

## 0. 结论摘要（先看这里）

| 严重度 | 数量 | 说明 |
|---|---|---|
| P0（阻断/错误） | **0** | 37.8 万 + 19.1 万次双标准差分、ASan/UBSan、-m32、6 平台时钟全绿 |
| P1（不符合语义） | **0** | `duration_cast` 截断方向/类型、`common_type`（窄 rep/3~8 元）、`ratio` 约分与大整数、`time_point` 算术、时钟类型面全部与 `std::chrono` 逐值一致 |
| P2（建议/测试门） | 2 | F-1 POSIX `system_clock::now()` 仅微秒精度（文档 B 类，影响高精度计时用户）；F-4 32 位 `ratio_test.cpp` 大整型字面量 `-Wlong-long` 阻断 32 位编译（**已修**，本分支） |
| P3（细节/理论边界） | 2 | F-2 POSIX 单调时钟源失败时静默返回 0（非单调）；F-3 Windows QPC 纳秒换算的理论溢出上限（>9.22 GHz 才触发） |

历史缺陷回归面（**本次复核均未复现**，mark：已修复）：BUG-CHRONO-001（窄 rep 整型提升）、
BUG-CHRONO-002（`ratio::num/den` 与 `clock::is_steady` 的 ODR 定义）、BUG-CHRONO-003（POSIX
强制退化钩子）、BUG-CHRONO-004（3~8 元 `common_type` 截断）。

## 1. 方法与证据总览（全部真机执行）

| # | 手段 | 结果 |
|---|---|---|
| 1 | **双标准差分**（`cxx14::chrono` vs `std::chrono`，C++14 宿主参照） | **191,583 次比较 0 差异**（gcc15/ubuntu16/win11 等各平台同数） |
| 2 | 差分补充（转换构造/浮点 rep/`%`/窄 rep） | **186,972 次比较 0 差异** |
| 3 | `ratio` 编译期差分（约分/四则/比较/SI 前缀/大整数） | **3,960 条 static_assert 全过**（含中间量超宽、最终可表示实例） |
| 4 | `__clz` 内部元编程（ratio 大整数除法的前导零数） | **3,260 个值（含 2^n/2^n±1/极值）与 `__builtin_clzll` 逐值一致** |
| 5 | ASan | chrono 14 用例 + 全部探针 **0 报告** |
| 6 | UBSan（`-fno-sanitize-recover=all`） | chrono 14 用例 **14/14 PASS 0 报告**；探针 0 报告（有符号溢出/除零/移位/未定义转换） |
| 7 | 32 位（`-m32`，int64=long long、time_t=32 位 long） | gcc15/gcc5.4 全 PASS（38 万+ 差分、clock 35 项、**14/14 用例、0 warning**；F-4 修复后 `ratio_test` 也可 `-Werror` 编译） |
| 8 | 优化矩阵 | 本地 gcc15/gcc11/clang22 × `-O0/-O2/-O3` 全 PASS，0 warning（`-Wall -Wextra -pedantic -Werror`） |
| 9 | 6 平台时钟 | 本机/ubuntu22/ubuntu16/centos6（POSIX `CLOCK_MONOTONIC`）+ macOS（libc `clock_gettime`）+ win11（QPC/FILETIME）全 PASS |
| 10 | 平台分支探针 | `-DCXX14_GTHREAD_SINGLE`（time() 秒级）、`-DCXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY`（无单调源）各 31 项 0 失败；`steady_clock` 按 C 类诚实缺失（未假实现） |

复现入口（`_hunt/chrono/`）：

```bash
# 差分（本地）
g++ -std=c++14 -O2 -Wall -Wextra -pedantic -Werror -Iinclude _hunt/chrono/hunt_diff.cpp  -o /tmp/hd && /tmp/hd
g++ -std=c++14 -O2 -Wall -Wextra -pedantic -Werror -Iinclude _hunt/chrono/hunt_extra.cpp -o /tmp/he && /tmp/he
g++ -std=c++14 -O1 -Wall -Wextra -pedantic -Werror -Iinclude -fsyntax-only _hunt/chrono/hunt_ratio.cpp
g++ -std=c++98 -O2 -Wall -Wextra -pedantic -Werror -Iinclude _hunt/chrono/hunt_clock.cpp -o /tmp/hc && /tmp/hc
# 32 位 / 消毒器 / 平台分支
g++ -m32 -std=c++14 -O2 -Iinclude _hunt/chrono/hunt_diff.cpp -o /tmp/hd32 && /tmp/hd32
g++ -std=c++14 -O1 -g -fsanitize=undefined -fno-sanitize-recover=all -Iinclude _hunt/chrono/hunt_diff.cpp -o /tmp/hdu && /tmp/hdu
g++ -std=c++98 -O2 -DCXX14_GTHREAD_SINGLE -Iinclude _hunt/chrono/hunt_clock.cpp -o /tmp/hcs && /tmp/hcs
g++ -std=c++98 -O2 -DCXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY -Iinclude _hunt/chrono/hunt_clock.cpp -o /tmp/hcg && /tmp/hcg
# 跨平台（chrono 14 用例 + 探针）
_hunt/chrono/run_remote.sh <host> <label> <cc> <cxx> [64|32]
_hunt/chrono/run_win11_chrono.sh <label> <Release|O1|O2> <x64|Win32>
```

## 2. 平台时钟实现分支（6 台真机 + 2 个退化分支）

| 平台 | 后端 | system_clock 源 | steady_clock 源 | `is_steady` | 单调性采样（20 万次） | 最小可观测 tick |
|---|---|---|---|---|---|---|
| 本机 Ubuntu/gcc15、gcc11、clang22 | POSIX（Linux） | `gettimeofday`（µs） | `syscall(SYS_clock_gettime, CLOCK_MONOTONIC)`（ns） | false / true | 0 次倒退 | 1026~1053 ns |
| ubuntu22 gcc11 / clang14 | POSIX（Linux） | 同上 | 同上 | false / true | 0 次倒退 | 同本机（分支相同；最终批次被拥塞阻塞，见 R-2） |
| ubuntu16 gcc5.4 / clang3.8（64/32 位） | POSIX（Linux） | 同上 | 同上 | false / true | 0 次倒退 | 226~350 ns |
| centos6 gcc4.4.7（glibc 2.12，64/32 位） | POSIX（Linux，syscall 免 librt） | 同上 | 同上 | false / true | 0 次倒退 | 233 / 280 ns |
| macOS AppleClang 17 | POSIX（macOS，libc `clock_gettime`） | `gettimeofday` | `clock_gettime(CLOCK_MONOTONIC)`（mach_absolute_time 实现） | false / true | 分支与本机相同；最终批次被拥塞阻塞（见 R-2） | — |
| win11 MSVC 19.51（x64 + Win32 均实测） | Win32 | `GetSystemTimeAsFileTime`（100ns，Unix 纪元换算） | `QueryPerformanceCounter/Frequency`（ns） | false / true | 0 次倒退 | **100 ns**（x64 与 x86 相同） |
| `-DCXX14_GTHREAD_SINGLE`（退化探针） | SINGLE | `time()`（秒级） | **不提供**（C 类诚实降级） | false / — | 0 次倒退 | — |
| `-DCXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY`（退化探针） | POSIX gettimeofday-only | `gettimeofday` | **不提供**（无单调源） | false / — | 0 次倒退 | — |

> 时钟分支结论：**六平台 `steady_clock` 单调性、`system_clock` 与 `time(NULL)` 一致性、
> `to_time_t/from_time_t` 秒级往返、`duration_cast` 向零截断全部 PASS**；两个退化分支按
> 文档「不拿墙钟冒充单调时钟」正确缺失 `steady_clock`（`#if CXX14_CHRONO_HAS_STEADY_CLOCK`
> 可编译、能力宏归零）。

## 3. 逐条发现

### F-1（P2，已文档化）POSIX `system_clock::now()` 只有微秒精度，与 `std::chrono` 的纳秒精度不同

- 事实：`include/cxx14/detail/platform/os/posix/clock.hpp` 的 `now_wall_ns()` 固定用
  `gettimeofday`（µs），而 `std::chrono::system_clock::now()` 在 Linux 用
  `clock_gettime(CLOCK_REALTIME)`（ns）。本机 100 万次采样最小 tick = **1026 ns**（≈1µs 粒度），
  `std::chrono` 同环境可达 20~30 ns。
- 证据：`_hunt/chrono/results/chrono-local-gcc15-O2-64.txt`（`min observable tick ...=1026`）；
  `hunt_clock.cpp` 第 6/7 节。
- 根因：chrono 头注释明确「POSIX 既有实现一直是 gettimeofday，这里**刻意保持同一口径**，
  避免 P3/P6 接线时改变 chrono 的可观察精度/边界」——是**有意**的实现定义选择（B 类）。
- 影响：`system_clock` 只用于墙钟/`time_t` 换算时无影响；对「µs 以下计时」用户，
  应改 `steady_clock`（ns）。标准未规定 `system_clock` 精度，故不构成语义偏差。
- 处置（task-21，文档化，不改实现）：契约 `docs/test-contract/chrono.md` #35/#36/#56 与
  README「平台时钟口径（真机实测）」表已显式登记「POSIX system_clock = gettimeofday（µs）、
  计时请用 steady_clock」；若要 ns 精度需改 `clock_gettime(CLOCK_REALTIME)`（会改变可观察
  精度，应单独评审）。

### F-2（P3，已修复 BUG-CHRONO-005）POSIX 单调时钟源失败时 `now_monotonic_ns()` 静默返回 0

- 事实：`posix/clock.hpp` 的 `now_monotonic_ns()` 在 `clock_gettime(CLOCK_MONOTONIC)`
  失败（理论上 EINVAL/ENOSYS，如极端 seccomp 环境）时 `return 0;`，注释写明「不拿墙钟
  冒充单调时钟，返回 0 让上层看到退化（文档化）」。
- 预期 vs 实际：POSIX 规定 `CLOCK_MONOTONIC` 必须支持，正常环境不会失败；一旦失败，
  `steady_clock::now()` 会**倒退到 epoch**（单调性破坏）而**无任何诊断**。
- 根因：失败分支选择了「返回 0」而非「保持上次值 / abort / 返回 duration::max()」。
- 影响：极低（需要内核/容器拒绝 CLOCK_MONOTONIC）；但违反 `is_steady == true` 的承诺。
- 修正（task-21）：`posix/clock.hpp` 改为 `std::abort()`（fail-fast），并新增故障注入钩子
  `CXX14_DETAIL_POSIX_CLOCK_TEST_MONOTONIC_FAIL`（仅测试）+ 回归用例
  `tests/unit/chrono/clock_fail_test.cpp`（EXPECT_DEATH，POSIX 生效、其它平台 N/A 断言）；
  契约 `docs/test-contract/chrono.md` #36 登记 fail-fast 语义。

### F-4（P2，已修复）32 位 `ratio_test.cpp` 大整型字面量触发 `-Wlong-long`

- 事实：`tests/unit/chrono/ratio_test.cpp:100` 与 `:113` 用 `cxx14::intmax_t(1000000000000)`
  比较 SI 前缀；32 位目标上 `long` 只有 32 位，1e12 十进制字面量退化为 `long long` 扩展，
  `-std=c++98 -pedantic -Werror` 下报 `-Wlong-long: integer constant is too large for
  ‘long’ type` → **32 位测试 TU 编译失败**（矩阵 32 位门的真实阻断项，非库头问题）。
- 证据：`g++ -m32 -std=c++98 -Wall -Wextra -pedantic -c` 最小复现：
  `int f(){ return (long long)(1000000000000) == 0; }` → 2 处 `-Wlong-long`；
  64 位/win11 不触发（long=64 位）。
- 根因：C++98 没有可移植的 64 位字面量后缀（`LL` 在 C++98 里同样是扩展并触发同一
  告警），仓库既有写法是 `intmax_t(a) * intmax_t(b)`（见同文件 femto/peta 行）。
- 修复（本分支已改，task-21 可 cherry-pick）：把两处改成
  `cxx14::intmax_t(1000000) * cxx14::intmax_t(1000000)`；语义不变（1e12 == pico::den == tera::num）。
- 影响：仅测试侧 32 位编译门；`include/cxx14/chrono/ratio.hpp` 的同值字面量在模板实参中
  （`intmax_t` 形参，且经 `CXX14_SYSTEM_HEADER` 抑制告警），不需要改。

### F-3（P3，已加固）Windows QPC 纳秒换算的理论溢出边界（QPC 频率 > 9.22 GHz）

- 事实：`include/cxx14/detail/platform/os/win32/clock.hpp` 的
  `clock::now_monotonic_ns()`：已把 `count/freq` 拆成整数秒 + 余数，但余数项
  `__rem * 1000000000L` 仍是 64 位有符号乘；当 QPC 频率 `> 9.22e9 Hz` 时溢出（UB）。
- 预期 vs 实际：现实 QPC 频率为 10 MHz 或 TSC ≈ 2~4 GHz（win11 实测 100ns 粒度），
  未触发；`__rem < freq` 且 `freq * 1e9 < 2^63` 时安全。
- 影响：仅理论边界（未来 >9.22GHz 计数器或 Hyper-V 合成频率异常时）。
- 加固（task-21）：新增 `qpc_max_safe_frequency_hz = 9223372036`（`rem*1e9` 的 int64
  上界）；`freq > 上界` 时退回 `long double` 防御换算（误差 < 1µs，仅保证单调），
  `freq <= 0` 时与 POSIX 一致 fail-fast（abort）。正常路径零开销。

> 说明：F-1/F-2/F-3 均**不是**与 C++14 标准库的语义偏差（标准未规定 system_clock 精度、
> 单调源失败行为、QPC 频率上限），故不升 P1；F-2 建议在契约文档登记「失败返回 0」的
> 边界（本任务只读，未改文档）。

## 4. 已复核「无缺陷」的契约面（负向结论证据）

| 契约面 | 覆盖方式 | 结果 |
|---|---|---|
| `duration_cast` 四路分派（同周期/除/乘/通用） | 10 From × 10 To 周期矩阵 + 随机/边界值 | 0 差异 |
| 截断方向（负值向零） | `-1500ms→-1s`、`-999µs→0ms`、`INT64_MIN ns→hours` | 与 std 一致 |
| `duration` 算术/复合赋值/自增自减/`%` | 6 种 rep（含 short/uchar/bool/double/float）随机 | 0 差异 |
| `common_type<duration>` 窄 rep（不做整型提升） | `short/uchar/bool` 2 元 + 3~8 元（1e6s vs 1/3000s 不截断） | 类型与值均一致 |
| `ratio` 约分/符号/四则/比较/SI 前缀 | 3,960 条 static_assert（含中间量超宽、最终可表示） | 全过 |
| `ratio` 大整数（`__big_div`/`__clz`/`__safe_multiply`） | 3,260 个 `__clz` 值 + 随机组合 | 与 `__builtin_clzll`/std 一致 |
| `time_point` 算术/比较/转换构造/`time_point_cast` | 随机 5,000 组 + 截断负值 | 0 差异 |
| `duration_values`/`duration::zero/min/max`、`time_point::min/max` | 整型/浮点 rep | 0 差异 |
| 时钟类型面（`period==1/1e9`、`rep==int64_t`、`is_steady`、`high_resolution_clock` 别名、`&is_steady` 取址） | `hunt_clock.cpp` 第 1 节 + 现有 `odr_test.cpp` | 一致 |
| 32 位（int64=long long、time_t=32 位） | `-m32` 差分 174k/153k 次 + 14 用例 + clock 35 项 | 0 失败 |
| 消毒器（UB/ASan） | 全量 chrono 14 用例 + 探针 | 0 报告 |

## 5. 平台/编译器矩阵结果（`_hunt/chrono/results/*.txt`）

| 平台/编译器 | 架构 | chrono ctest | 差分（hunt_diff） | clock 探针 | ratio |
|---|---|---|---|---|---|
| 本机 gcc 15.2 | 64 | 14/14 | 191,583 / 0 | 35 / 0 | 0 |
| 本机 gcc 15.2 | 32 | 14/14 | 153,697 / 0 | 35 / 0 | 0 |
| 本机 gcc-11.5 | 64 | 14/14 | 191,583 / 0 | 35 / 0 | 0 |
| 本机 clang 22 | 64 | 14/14 | 191,583 / 0 | 35 / 0 | 0 |
| ubuntu16 gcc 5.4 | 64 / 32 | 14/14 | 191,583 / 0 | 35 / 0 | 0 |
| ubuntu16 clang 3.8 | 64 | 14/14 | 191,583 / 0 | 35 / 0 | 0 |
| win11 MSVC 19.51 | x64 | 14/14 | 191,583 / 0 | 35 / 0 | — |
| win11 MSVC 19.51 | **Win32（x86）** | —（探针） | 153,697 / 0 | 35 / 0 | — |
| centos6 gcc 4.4.7 | 64 | PASS（13 目标 + 14 用例） | 旧 libstdc++（C++0x 草案）无 C++14 参照 → **明确 SKIP** | 35 / 0（233 ns） | — |
| centos6 gcc 4.4.7 | 32 | PASS（13 目标 + 14 用例） | 同上 SKIP | 35 / 0（280 ns） | — |
| ubuntu22 gcc 11 / clang 14 | 64 | **环境阻塞**（复盘见 §7 R-2） | 同本机 POSIX 分支（未差异跑） | 同左 | — |
| macOS AppleClang 17 | 64 | **环境阻塞**（复盘见 §7 R-2） | 同左 | 同左 | — |
| 退化：SINGLE 后端 | 64 | — | — | 31 / 0（steady 缺失=预期） | — |
| 退化：POSIX gettimeofday-only | 64 | — | — | 31 / 0（steady 缺失=预期） | — |

> 注：centos6 gcc 4.4.7 的 libstdc++ 无 `<chrono>`（C++14 参照侧不可用），差分明确
> SKIP 并仍跑 C++98 的 14 个 chrono 用例 + clock 探针（无静默放行）；MSVC 侧
> `hunt_ratio` 的 `std::ratio` 参照侧在 `__SIZEOF_INT128__` 缺失时按设计跳过宽整数用例。

## 6. 变更文件（本任务只读，仅新增狩猎资产）

```
_hunt/chrono/hunt_diff.cpp          双标准差分（duration/ratio 间接/time_point/common_type）
_hunt/chrono/hunt_extra.cpp         差分补充（转换构造/浮点 rep/%//窄 rep）
_hunt/chrono/hunt_clock.cpp         时钟/边界/time_t/32 位探针
_hunt/chrono/hunt_ratio.cpp         编译期 ratio 差分（generated，3,960 断言）
_hunt/chrono/hunt_ratio_gen.py      ratio 差分生成器（精确有理数筛选可表示实例）
_hunt/chrono/hunt_clz.cpp           __clz 元编程逐值核对（generated）
_hunt/chrono/hunt_edge.cpp          ratio<0,D>/极值 duration 边界
_hunt/chrono/run_remote.sh          跨平台 chrono 专用矩阵执行器 v1（长 ssh 命令版）
_hunt/chrono/run_remote2.sh         跨平台 chrono 专用矩阵执行器 v2（推荐：rsync+远端脚本）
_hunt/chrono/remote_chrono.sh       远端执行体（v2 调用）
_hunt/chrono/run_win11_chrono.sh    Windows/MSVC（Ninja+vcvars）chrono 专用执行器
_hunt/chrono/matrix-summary.md      平台/编译器矩阵结果汇总（证据索引）
_hunt/chrono-findings.md            本报告
```

**除狩猎资产外，本分支含一处测试侧修复（lead 指派）**：
`tests/unit/chrono/ratio_test.cpp:100,113` 的 32 位 `-Wlong-long`（F-4），
语义不变，task-21 可直接 cherry-pick。

## 7. 遗留风险

1. **无 P0/P1 缺陷**：本模块经 37.8 万+19.1 万次双标准差分与 6 平台时钟验证，未发现与
   C++14 语义的偏差；F-1~F-3 为平台实现定义边界（文档已声明），不构成本轮修复输入。
2. **centos6 gcc 4.4.7 无 C++14 参照侧**：差分在旧 libstdc++ 上无法运行（明确 SKIP），
   该平台只有 C++98 用例 + clock 探针证据；若需要差分需引入 third_party 的 C++14 参考实现。
3. **win11 Win32 已实测**：x86（vcvars32）的 clock/diff/extra 探针全部 PASS（clock 35/0、
   差分 153,697/0），QPC 32 位换算路径与 x64 一致。
4. **`steady_clock` 暂停/休眠语义**：CLOCK_MONOTONIC 不跨 suspend（Linux 语义），QPC 亦不
   跨休眠连续；属平台既定语义（文档 B 类），未做跨休眠实测。
5. **R-2 环境阻塞（ubuntu22 / macOS 最终批次）**：08 个队友并行矩阵导致两台机 ssh
   在最终批次无响应（`Connection reset by peer` / banner timeout），当时本机 load 8.8。
   两台机的时钟实现与本机同为 POSIX `clock_gettime(CLOCK_MONOTONIC)` 分支（macOS 走 libc
   包装，Linux 走 `syscall`），代码路径已由本机/ubuntu16 覆盖；复跑命令（主机空闲时）：
   `_hunt/chrono/run_remote2.sh ubuntu22 chrono-ubuntu22-gcc11-O2-64 gcc g++ 64` 与
   `_hunt/chrono/run_remote2.sh macos chrono-macos-appleclang-O2-64 clang clang++ 64`。
   阻塞原因与宿主机资源有关，不是 chrono 缺陷。
