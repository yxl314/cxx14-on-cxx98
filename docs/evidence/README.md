# 门禁与静态审计证据（Win32 / 全模块编译）

本目录是 task-104 / task-107 的**证据**，不是放行/豁免入口；它证明 `api_guard`
`win32_time_api` 规则不是空转、全模块公开头可独立严格编译，并保留未覆盖/缺工具时
FAIL 的输出。

| 文件 | 内容 |
|---|---|
| `api_guard_selftest_win32_positive.log` | `python3 src/tools/api_guard.py --repo src --selftest` 完整输出；含 Win32 正向 fixture：公共模块 3 条 raw 调用违规、platform/win32 owner 3 条不误报、Linux 未覆盖与缺 clang-query 均 FAIL；15/15 PASS |
| `api_guard_win32_fixture.log` | 独立 mingw-w64 头 + Windows target AST fixture 输出：`win32_time_api` 命中 6 / 违规 3 / owner 内 3 条 allowed |
| `api_guard_win32_fixture.json` | 同一 fixture 的完整 JSON（`platform=windows`、`violations=3`、owner/violation 明细） |

## 全模块公开头静态编译审计（task-107）

- [`module_header_compile_audit.md`](module_header_compile_audit.md)：审计报告（19 个 TU，
  严格 C++98 告警，g++/clang++，含 32 位语法检查）；
- [`module_header_compile_audit.log`](module_header_compile_audit.log)：190/190 编译、
  0 失败的完整结果；
- [`module_header_compile_audit.json`](module_header_compile_audit.json)：逐 TU 的
  compiler/arch/header/mode/rc/command/诊断明细；
- [`module_header_compile_audit.py`](module_header_compile_audit.py)：可复现脚本
  （只读仓库，不修改库代码）。

```bash
python3 docs/evidence/module_header_compile_audit.py --repo . \
    --json docs/evidence/module_header_compile_audit.json \
    --log docs/evidence/module_header_compile_audit.log
# 期望 rc=0；"190/190 ... all compiles passed"
```

## 32 位公开头链接/运行冒烟（task-112）

- [`32bit_link_run_smoke.md`](32bit_link_run_smoke.md)：审计报告（19 个 TU，g++/clang++
  `-m32` 真实编译+链接+运行，含 multilib 探针与 ELF 类型）；
- [`32bit_link_run_smoke.log`](32bit_link_run_smoke.log)：38/38 链接、38/38 运行
  `run_rc=0` 的完整结果；
- [`32bit_link_run_smoke.json`](32bit_link_run_smoke.json)：逐 TU 的
  compiler/header/link_rc/run_rc/ELF 类型/命令/输出明细；
- [`32bit_link_run_smoke.py`](32bit_link_run_smoke.py)：可复现脚本（只读仓库）。

```bash
python3 docs/evidence/32bit_link_run_smoke.py --repo . \
    --json docs/evidence/32bit_link_run_smoke.json \
    --log docs/evidence/32bit_link_run_smoke.log
# 期望 rc=0；"all 32-bit link+run passed (19 TUs x 2 compilers)"
```

## 32 位公开 API 语义冒烟（task-115）

- [`32bit_api_semantics_smoke.md`](32bit_api_semantics_smoke.md)：报告（atomic /
  shared_ptr / vector/deque/map/unordered_map / thread+mutex+condvar / chrono）；
- [`32bit_api_semantics_smoke.log`](32bit_api_semantics_smoke.log)：10/10 构建、
  10/10 运行 rc=0 的完整输出；
- [`32bit_api_semantics_smoke.json`](32bit_api_semantics_smoke.json)：逐 TU
  compiler/link_rc/run_rc/ELF 类型/命令明细；
- [`32bit_api_semantics_smoke.py`](32bit_api_semantics_smoke.py)：可复现脚本；
- [`fixtures/32bit_api_smoke/`](fixtures/32bit_api_smoke/)：5 个独立小 TU 源码。

```bash
python3 docs/evidence/32bit_api_semantics_smoke.py --repo . \
    --json docs/evidence/32bit_api_semantics_smoke.json \
    --log docs/evidence/32bit_api_semantics_smoke.log
# 期望 rc=0；"all 32-bit API semantics smoke passed (5 TUs x 2 compilers)"
```

## 64 位公开 API 语义冒烟（task-118）

- [`64bit_api_semantics_smoke.md`](64bit_api_semantics_smoke.md)：报告（复用
  task-115 的 5 个 TU：atomic / shared_ptr / vector/deque/map/unordered_map /
  thread+mutex+condvar / chrono，宿主默认 64 位目标）；
- [`64bit_api_semantics_smoke.log`](64bit_api_semantics_smoke.log)：10/10 构建、
  10/10 ELF64、10/10 运行 rc=0 的完整输出；
- [`64bit_api_semantics_smoke.json`](64bit_api_semantics_smoke.json)：逐 TU
  compiler/link_rc/ELF 类型/run_rc/命令明细；
- [`64bit_api_semantics_smoke.py`](64bit_api_semantics_smoke.py)：可复现脚本
  （`--workdir` 可指定非 tmpfs 工作目录）；
- 源码 TU 复用 [`fixtures/32bit_api_smoke/`](fixtures/32bit_api_smoke/)。

```bash
python3 docs/evidence/64bit_api_semantics_smoke.py --repo . \
    --workdir "$HOME/tmp/cxx14-64bit-api" \
    --json docs/evidence/64bit_api_semantics_smoke.json \
    --log docs/evidence/64bit_api_semantics_smoke.log
# 期望 rc=0；"all 64-bit API semantics smoke passed (5 TUs x 2 compilers)"
```

## Windows 主机 api_guard 真实验证（task-119）

- [`api_guard_windows_host.md`](api_guard_windows_host.md)：Windows 主机
  `api_guard --platform windows` 报告；基线 `7f04bd1`；
- [`api_guard_windows_host.stdout.log`](api_guard_windows_host.stdout.log)：
  rc=0、`小结：PASS` 完整 stdout；
- [`api_guard_windows_host.json`](api_guard_windows_host.json)：JSON
  `platform=windows`、`status=PASS`、`violations=0`、`uncovered_platform_rules=[]`；
- [`api_guard_windows_host.env.log`](api_guard_windows_host.env.log)：Windows /
  PowerShell / Python / clang-query 环境；
- [`api_guard_windows_host.script_attempt.stderr.log`](api_guard_windows_host.script_attempt.stderr.log)：
  wrapper 在当前 SSH 调用下 rc=1 的真实错误（等价直接命令已 PASS）。

## 公开契约 ABI/布局与多标准编译（task-117）

- [`public_contract_abi_layout.md`](public_contract_abi_layout.md)：报告（P102
  container/atomic/functional 契约使用；18 个关键类型 sizeof/alignof 与
  `eeacab3^` 对照；C++98/11/14/17 × g++/clang++）；
- [`public_contract_abi_layout.log`](public_contract_abi_layout.log)：8/8 契约
  编译+链接+运行、8/8 布局与 P102 前一致的完整输出；
- [`public_contract_abi_layout.json`](public_contract_abi_layout.json)：逐构建
  compiler/std/rc/布局 baseline/current 结构化数据；
- [`public_contract_abi_layout.py`](public_contract_abi_layout.py)：可复现脚本
  （临时目录只在 worktree 内）；
- [`fixtures/public_contract_abi/`](fixtures/public_contract_abi/)：两个独立小 TU
  （契约使用 + ABI 布局探针）。

```bash
python3 docs/evidence/public_contract_abi_layout.py --repo . \
    --json docs/evidence/public_contract_abi_layout.json \
    --log docs/evidence/public_contract_abi_layout.log
# 期望 rc=0；"SUMMARY contract_builds=8/8 layout_equal_to_pre_p102=8/8 failures=0"
```
## Windows api_guard 包装脚本修复与双证据（task-121）

- [`api_guard_windows_host_wrapper_fix.md`](api_guard_windows_host_wrapper_fix.md)：
  根因（UTF-8 无 BOM 导致 PowerShell 5.1 ANSI 解码）、修复与双 PASS 报告；
- [`api_guard_windows_host_wrapper.stdout.log`](api_guard_windows_host_wrapper.stdout.log)
  / [`api_guard_windows_host_wrapper.json`](api_guard_windows_host_wrapper.json)：
  修复后 wrapper（ssh 非交互原样运行）rc=0 / PASS 证据；
- [`api_guard_windows_host_direct.stdout.log`](api_guard_windows_host_direct.stdout.log)
  / [`api_guard_windows_host_direct.json`](api_guard_windows_host_direct.json)：
  直接 api_guard 命令独立复跑 rc=0 / PASS 证据；
- [`api_guard_windows_host.script_attempt.stderr.log`](api_guard_windows_host.script_attempt.stderr.log)：
  修复前 wrapper 失败证据（保留，不掩盖）。

## 当前 main Windows 主机 api_guard 复验（task-123）

- [`api_guard_windows_host_current_main.md`](api_guard_windows_host_current_main.md)：
  基线 `main=89ec62e`，干净同步后 wrapper 无参数运行 rc=0 / PASS / `uncovered=[]`；
- [`api_guard_windows_host_current_main.stdout.log`](api_guard_windows_host_current_main.stdout.log)
  / [`api_guard_windows_host_current_main.json`](api_guard_windows_host_current_main.json)：
  完整 stdout 与 JSON；
- [`api_guard_windows_host_current_main.env.log`](api_guard_windows_host_current_main.env.log)：
  Windows/PowerShell/Python/clang-query 环境、同步 tar hash、wrapper 命令/rc。

## MSVC / clang-cl 真实编译 Windows 平台头（task-125）

- [`msvc_atomic_windows_compile.md`](msvc_atomic_windows_compile.md)：基线
  `main=7471d7a`；真实 MSVC 19.51 x64 与 clang-cl 23.1.5 单独编译 4 头，
  `/utf-8` 下全部 rc=0/0 告警，`msvc_atomic` 的 `_MSC_VER` 分支真实命中；
- [`msvc_atomic_windows_compile.stdout.log`](msvc_atomic_windows_compile.stdout.log)：
  正式日志（4 头 × 2 编译器）；
- [`msvc_atomic_windows_compile.env.log`](msvc_atomic_windows_compile.env.log)：
  真实编译器版本/路径/tar hash/对象列表；
- [`msvc_atomic_windows_compile.no_utf8_all_headers.log`](msvc_atomic_windows_compile.no_utf8_all_headers.log)：
  无 `/utf-8` 的编码诊断错误（保留，非库缺陷）；
- [`msvc_atomic_windows_compile.cxx98_flag_attempt.stderr.log`](msvc_atomic_windows_compile.cxx98_flag_attempt.stderr.log)：
  clang-cl 不支持 `-std=c++98/-pedantic` 的驱动告警。

## 最终 main Windows 主机 api_guard 复验（task-128）

- [`api_guard_windows_host_main_9b5e7e5.md`](api_guard_windows_host_main_9b5e7e5.md)：
  最终静态验收基线 `main=9b5e7e5`（含 task-81 变更）干净同步后，wrapper
  无额外参数运行 rc=0 / PASS / `uncovered=[]`；
- [`api_guard_windows_host_main_9b5e7e5.stdout.log`](api_guard_windows_host_main_9b5e7e5.stdout.log)
  / [`api_guard_windows_host_main_9b5e7e5.json`](api_guard_windows_host_main_9b5e7e5.json)：
  完整 stdout 与 JSON；
- [`api_guard_windows_host_main_9b5e7e5.env.log`](api_guard_windows_host_main_9b5e7e5.env.log)：
  Windows/PowerShell/Python/clang-query 环境、tar hash、wrapper 命令/rc。

## Ubuntu26 最终矩阵 16 组（task-60）

- [`docs/final_matrix_ubuntu26.md`](../final_matrix_ubuntu26.md)：库/测试基线
  `2937b68` + summary 工具 `0902fa2`；16/16 组 PASS，每组 86/86，共 1376/1376；
- [`final_matrix_ubuntu26_summary.tsv`](final_matrix_ubuntu26_summary.tsv)：
  16 行真实 summary；
- [`final_matrix_ubuntu26_serial.log`](final_matrix_ubuntu26_serial.log)：
  LAUNCH/DONE 串行证据；
- [`final_matrix_ubuntu26_run_meta.txt`](final_matrix_ubuntu26_run_meta.txt) /
  [`final_matrix_ubuntu26_exit.txt`](final_matrix_ubuntu26_exit.txt)：
  原始 summary bug EXIT=1 与 summarize-only 后 EXIT=0 记录。

## 复现

### 1. 纯合成 selftest（无需 Windows 主机/头）

```bash
python3 src/tools/api_guard.py --repo src --selftest
# 期望 rc=0；输出含 Win32 正向 fixture PASS、Win32 fixture owner/违规 3/3、
# Linux 未覆盖 FAIL、缺 clang-query rc2 等用例。
```

### 2. 真实 mingw Win32 target AST fixture

fixture：`tools/msvc/fixtures/api_guard_win32/`（非库代码，不参与构建）。

```bash
WIN_INC=/path/to/x86_64-w64-mingw32/include
cat > /tmp/api_guard_win32_cdb.json <<JSON
[
  {
    "directory": "/tmp",
    "file": "/tmp/api_guard_win32_probe.cpp",
    "command": "clang++ --target=x86_64-w64-mingw32 -std=c++98 -I $(pwd)/tools/msvc/fixtures/api_guard_win32/src/include -isystem $WIN_INC -fsyntax-only /tmp/api_guard_win32_probe.cpp"
  }
]
JSON
python3 src/tools/api_guard.py \
  --repo tools/msvc/fixtures/api_guard_win32/src \
  --rules config/api_rules.json --platform windows \
  --compile-db /tmp/api_guard_win32_cdb.json \
  --json /tmp/api_guard_win32_fixture.json
# 期望 rc=1（fixture 故意含公共模块违规）：win32_time_api 命中 6、违规 3；
# owner 内 3 条 owned=true，公共 bad_win32.hpp 3 条在 violation_details。
```

## 边界

- fixture 是**规则自检**，不是库代码/测试，不参与 CMake/CTest；
- Linux 原生平台仍须因 `win32_time_api` 未覆盖而 FAIL；Windows 主机 job 仍按
  task-100 的权威入口单独执行，本目录不替代 Windows 主机验收；
- 无 allowlist/baseline/skip；合成 fixture 的违规是预期的规则捕获，不是库缺陷。

## probe 平台未验证项真实验证（task-113）

- [`probe_platform_verification.md`](probe_platform_verification.md)：S10 libc++
  交叉编译/运行冒烟（PASS）与 S11b mingw-w64 实际编译 4 个 Windows 专属头
  （msvc_atomic 未验证=FAIL；clock/gthread/wait_address 编译通过但 C++98
  `-pedantic` 告警未清零=FAIL）的报告与复现命令；
- [`probe_platform_verification.log`](probe_platform_verification.log)：完整
  `probe_std_deps.py --repo . --link-check --hostile` 输出（probe_rc=1）。

```bash
# 依赖在桌面解包（见 md 第 1 节），不写 /tmp
CXX14_LIBCXX_ROOT=/home/wpx/桌面/tmp/r113-deps/libcxx CXX14_MINGW_GXX=/home/wpx/桌面/tmp/r113-deps/mingw/usr/bin/x86_64-w64-mingw32-g++-posix CXX14_MINGW_FLAGS="..." python3 src/tools/probe_std_deps.py --repo . --link-check --hostile
```
## 静态门禁最终验收（task-74）

- [`static_gate_acceptance.md`](static_gate_acceptance.md)：当前 main 的静态门禁
  汇总（POSIX 8/9 + Windows API 真实 PASS、无 allowlist/baseline/waiver、未包含矩阵）。

## 最终矩阵设备与工具链预检（task-122）

- [`final_matrix_preflight.md`](final_matrix_preflight.md)：7 台设备（ubuntu26/22/16、centos6、
  win11、macOS、honor）可达性/OS/架构/核数/gcc+clang/32 位 multilib/python3/CMake 只读实测，
  矩阵清单 112/92/20/2 核对（`validate_matrix_plan.py` 4873 项 PASS、`drive_matrix.sh --dry-run`
  理论 112/有效 92/未列 20、MSVC 单列 2），20 组排除依据与未验证/风险清单；
- 口径：只做 `--version`/`--dry-run`/只读探测，未编译、未跑测试/矩阵，未写 `/tmp`。

## 最终矩阵 Ubuntu 16.04（task-62）

- [`final_matrix_ubuntu16.md`](final_matrix_ubuntu16.md)：main=2937b68 上
  Ubuntu16 全 16 组真实结果（16/16 PASS，每组 86/86 tests，老编译器告警记录
  不判失败，0 排除）；结果目录 `/home/wpx/桌面/tmp/final-matrix/ubuntu16/`。
  CentOS6 已拆到 task-131。汇总器 `summary.tsv` quirk 与逐组 JSON 证据说明见报告。

## 最终矩阵进度（task-26）

- [`final_matrix_progress.md`](final_matrix_progress.md)：全设备最终矩阵 interim 进度快照
  （逐设备 summary/EXIT/JSON/串行证据路径、真实 pass 数字、进行中/待补项；未完成不写 PASS）；
- 对应闭环报告草稿：`docs/底层穿透与重复造轮子收敛报告.md`（最终矩阵版·收尾中）。
>>>>>>> bc06352 (文档：更新最终收敛报告与矩阵进度快照)

## 最终 main 门禁复跑与矩阵最终摘要（task-26 收尾）

- [`final_gate_4313179.md`](final_gate_4313179.md)：最终 main `4313179` 的 `run_all.py` +
  `--selftest` + Windows `api_guard` wrapper 真实复跑结果（rc/日志/零容忍口径）。
- [`final_gate_4313179/`](final_gate_4313179/)：上述门禁原始 stdout/stderr/JSON 日志。
- [`final_matrix_final_summaries/`](final_matrix_final_summaries/)：全设备最终矩阵
  summary.tsv/EXIT/serial.log（honor 含 honor.log）的仓库内副本，供任务产出目录清理后复核。
