# tools/cross_matrix —— 跨系统矩阵执行器（串行锁 + 串行测试）

> **历史计划/工具说明（非当前基线，不得作为矩阵通过依据）**：本目录记录 P28/P37 时点的矩阵执行器口径与计划；
> **92+2 组矩阵（92 组 `run_group.py` + MSVC 2 组）尚未按当前基线重跑**，文中历史预检/计数/工具链数据仅作历史证据。
> 排除的 20 组是**客观不存在的组合**（由预检证明，不是放行、不是通过）；有效组 ≠ 已执行 ≠ 已通过。
> 当前 main 处于零容忍整改期，白名单/allowlist/跳过/已知差异口径全部拆除，**门禁在违规清零前应 FAIL**；
> 历史 PASS/矩阵结论一律不得作为当前验收依据，执行前必须按当前基线重新预检并重跑门禁与矩阵。
> 统一历史口径见 `docs/历史文档索引.md`（已归档删除，`git log -- docs/历史文档索引.md` 可追溯）。

本目录提供最终全设备矩阵（task-26 B 节）使用的两个执行器，以及它们在
**每台机器同一时间只跑一个组合、组合内测试串行** 方面的实现说明：

| 文件 | 作用 |
|---|---|
| `run_group.py` | 目标机上的单组运行器：指定编译器/位数/优化级别 → 编译并串行运行 `tests/unit|integration` 的 C++98 gtest 用例，输出逐用例状态、`RESULT` 行与 JSON。 |
| `drive_matrix.sh` | Linux 侧驱动：打包源码 → 同步到各目标机 → 每台机器加机器锁后逐组串行执行 → 回收 JSON/日志 → 汇总 `summary.tsv`。 |
| `../msvc/run_matrix.sh` | 独立的 MSVC（cl 19.51 x64/x86）矩阵编排：同样带机器锁、`--dry-run`、串行逐用例 batch。 |

## 1. 组合口径（task-26 B1/B3）

- 维度：`{gcc, clang} × {64 位, 32 位} × {Debug, O1, O2, O3}`，每台机器理论
  **16** 个组合；7 台设备理论合计 **112** 个组合。
- 理论组合数、有效组合数、排除项必须同时清楚：驱动 `--dry-run` 会打印
  `理论 / 组表有效 / P28 排除 / 组表未列` 四个数字。
- **编排器没有任何阶段跳过开关**（历史阶段跳过参数已删除，传入即按未知参数
  退出 2，绝不静默跳过）。**排除≠放行、未执行≠通过**：`--exclude`/组表未列
  的组合只写入 `exclusions.tsv`，不产生 PASS 证据；退出码 0 仅表示组表内每个
  组合都真实执行且 PASS，验收时必须同时核对排除项为零或逐条审批。
- **不存在的组合不伪造 UNSUPPORTED**：组表（`LINUX_GROUPS`/`MAC_GROUPS`/
  `WIN_GROUPS`/`HONOR_GROUPS`）只列真实存在的工具链；预检（P28）进一步剔除
  位数/优化级别不可用的组合，以排除清单文件提供：
  ```text
  # host|label|opt|reason   （host 可用 * 匹配所有机器）
  macos|clang64|Debug|macOS 无 32 位运行时（示例）
  ```
  由 `drive_matrix.sh --exclude FILE` 读取，被剔除项写入
  `<results>/exclusions.tsv`，不执行、不伪造结论。
- 优化级别在 `run_group.py --opt` 显式生效并记录真实 flags：
  `Debug → -O0 -g`，`O1/O2/O3 → -O1/-O2/-O3`；32 位由 `--extra-flags=-m32`
  （MinGW 用 32 位工具链本身）传入，完整命令写入日志与失败复现文件。

## 2. 串行保证（task-26 B2，硬性）

1. **每台机器同一时间只跑一个矩阵进程**：`drive_matrix.sh` 为每台机器生成一个
   执行脚本，脚本启动即对机器锁加锁：本机锁在
   `<CXX14_MATRIX_WORK>/locks/<host>.lock`；远程锁在该机持久 root 旁的
   `<root>.<host>.lock`（root 同步前会被 `rm -rf`，所以锁不能放进 root 内）。
   优先 `flock -w <timeout>`，无 `flock` 时退化为 `mkdir` 原子锁；同一台机器
   两个矩阵进程会串行等待，不同机器可并行。MSVC 编排使用其自身的
   `MSVC_LOCK_FILE`（见 `tools/msvc/run_matrix.sh`，本驱动不改该编排）。
2. **机器内部逐组串行**：生成脚本用 `for` 循环依次执行
   `组 × 优化级别`，组与组之间没有 `&`/并行 job。
3. **组合内测试串行**：`run_group.py` 是单进程实现——顺序编译依赖，再逐 TU
   “编译 → 链接 → 运行”，一次只有一个编译器/测试进程；`--jobs` 仅为兼容旧
   命令行而接受、**不生效**（也不会传给任何并行设施）。MSVC 的
   `run_one.bat` 同样在单 cmd 进程内 `call :one_test` 逐用例串行。
4. **证据（时间戳）**：锁等待/获取/释放、每组开始/结束都打印 UTC 时间戳：
   ```text
   [2026-12-03T01:19:54Z] LOCK-WAIT host=ubuntu26 lock=$CXX14_MATRIX_WORK/locks/ubuntu26.lock ...
   [2026-12-03T01:19:57Z] LOCK-ACQUIRED host=ubuntu26 ... mode=flock pid=...
   [..] GROUP-START host=... label=... opt=... cxx=... flags=...
   [..] GROUP-END host=... label=... opt=... rc=0
   [..] HOST-DONE host=... combos=N fail=0
   ```
   证据文件：`<results>/serial.log`（驱动侧 LAUNCH/DONE）与各
   `<results>/<host>.log`（锁与每组时间戳）。
5. 构建阶段也不并发多个组合：驱动按机器串行组循环；honor 设备（只允许 2 核）
   在生成脚本中导出 `CMAKE_BUILD_PARALLEL_LEVEL=2`、`MAKEFLAGS=-j2`，且本
   运行器编译本身为单进程（≤2 核，更严格）。

> 说明：本套跨系统运行器**不使用 ctest**（老系统无 CMake）。task-26 B 节要求
> 的“组合内 ctest 串行 `-j1`”对应本机门禁路径（`ctest --test-dir build -j1`），
> 由最终矩阵的“本机完整门禁”步骤执行；跨系统运行器的等价保证是上述
> “一次只有一个编译/测试进程”。

## 3. 用法

```bash
# 工作目录必须在持久磁盘（默认 /home/wpx/桌面/tmp/cxx14-matrix-work）
WORK="${CXX14_MATRIX_WORK:-/home/wpx/桌面/tmp/cxx14-matrix-work}"

# 0) 只看计划（不打包/不联网/不跑测试）：打印每台机器组合数与生成脚本
tools/cross_matrix/drive_matrix.sh --dry-run --results "$WORK/dryrun"

# 1) 全设备矩阵（默认 7 台设备 × 16 组合；P28 预检后传 --exclude）
tools/cross_matrix/drive_matrix.sh --exclude "$WORK/p28-exclusions.tsv" \
    --results "$WORK/final-matrix"

# 2) 只跑部分机器 / 部分优化级别
tools/cross_matrix/drive_matrix.sh --only ubuntu26,ubuntu16 --opts "Debug O3" ...

# 3) 单组运行器（目标机上也可单独用；--dry-run 只打印命令）
python3 tools/cross_matrix/run_group.py --repo . --cxx g++ --opt Debug \
    --extra-flags='-m32' --label ubuntu26-gcc32-Debug --dry-run
```

> `--opts ""`（显式空串）视为使用默认四档 `Debug O1 O2 O3`，便于快速做“按设备/单机”
> 计划自检；正常矩阵请显式传四档或子集。

环境变量：

| 变量 | 默认 | 说明 |
|---|---|---|
| `CXX14_MATRIX_WORK` | `/home/wpx/桌面/tmp/cxx14-matrix-work` | 本机 stage/lock/生成脚本/results 根（必须持久磁盘；不静默回退系统临时目录） |
| `CXX14_MATRIX_OPTS` | `Debug O1 O2 O3` | 优化级别列表 |
| `CXX14_MATRIX_JOBS` | `1` | 兼容参数（`run_group.py` 忽略并串行执行；>1 也不会并发） |
| `CXX14_MATRIX_LOCK_TIMEOUT` | `21600` | 机器锁等待秒数（超时退出 75） |
| `CXX14_UBUNTU26_LOCAL` | `1` | 本机即 Ubuntu 26.04（不走 ssh） |
| `HONOR_SSH` / `HONOR_ROOT` / `HONOR_PY` | `honor@192.168.5.30` / `/home/wpx/cxx14-matrix-work` / `python3` | honor 设备连接参数（P28/P53 预检确认；构建与结果只放 honor 持久磁盘根，不写仓库；锁为 `<HONOR_ROOT>.honor.lock`，root 同步不清锁） |
| `HONOR_GROUPS` | `gcc64\|g++\|` / `clang64\|clang++\|`（仅 64 位） | honor 工具链组；aarch64 无 32 位，对应 P28 排除的 8 组 |
| `MSVC_SSH` / `MSVC_REMOTE_ROOT` / `MSVC_LOCK_FILE` / `MSVC_LOCK_TIMEOUT` | win11 / 见 `--help` | MSVC 编排参数 |

## 4. 结果目录与退出码

```text
<results>/
├── summary.tsv          # host label opt pass fail total warnings elapsed status
├── serial.log           # 每台机器 LAUNCH/DONE（UTC 时间戳）
├── exclusions.tsv       # P28 被剔除组合（host label opt reason）
├── plan/<host>.tsv      # 该机器实际执行的 label/opt 计划
├── <host>.log           # 机器级日志：LOCK-*/GROUP-START/GROUP-END/HOST-DONE
├── <host>.console.log   # 驱动侧该机器调度日志
└── <host>/<host>-<label>-<opt>.json
    ├── .log             # run_group 完整 stdout（含逐用例状态）
    └── .fail.log        # 失败用例 + 完整复现命令（固定路径）
```

退出码（不吞错）：`0` = 所有目标机完成且**组表内**每个组合 pass/fail 计数存在、无失败；
`1` = 有机器失败/锁超时/组合结果缺失或任一组合 `fail>0`；`2` = 参数错误
（如 `--exclude` 文件不存在、传入了已删除的阶段跳过开关）。`run_group.py`：
`0` 全 PASS、`1` 有失败、`2` 环境/参数错误。注意：退出码 0 **只覆盖组表内
组合**，不代表被排除/组表未列组合已执行或已通过；排除≠放行、未执行≠通过；
92+2 组矩阵尚未重跑。

## 5. 清单与执行器一致性（matrix_plan）

`tools/cross_matrix/matrix_plan.json` / `matrix_plan.md` 是 92 组有效矩阵的
执行清单，已按当时执行器（P37 起：`drive_matrix.sh` 在目标机统一用
`run_group.py` 逐组单进程编译+运行；**不使用 CMake/ctest**；MSVC 2 组由
`tools/msvc/run_matrix.sh` 单列）对齐：

- 92 组命令均为 `run_group.py --opt <Debug|O1|O2|O3> --extra-flags <位宽flags> --jobs 1 ...`；
  优化档显式走 `--opt`（真实 flags 记录进 JSON），不再用 `--extra-flags` 传 `-O*`；
- 每台机器用 `host_lock_file` 生成的持久锁（本机 `$CXX14_MATRIX_WORK/locks/<host>.lock`，
  远程 `<root>.<host>.lock`），`flock -w ${CXX14_MATRIX_LOCK_TIMEOUT:-21600}`
  （默认 21600 s，超时 exit 75），串行证据写 `serial.log` / `<host>.log`；
- `run_group.py` 恒单进程（`--jobs` 为兼容参数，默认 1）；honor 只允许 2 核
  （drive 导出 `CMAKE_BUILD_PARALLEL_LEVEL=2`/`MAKEFLAGS=-j2` 策略口径）；
- MSVC 2 组单列，命令为 `run_matrix.sh --arch {x64,x86} --out ...`，机器锁与 92 组隔离。

```bash
python3 tools/cross_matrix/validate_matrix_plan.py   # dry-run：92/20/2 + 命令模板与执行器参数一致性
```

## 6. 历史已知边界（非当前基线；执行前必须按当前基线重新确认）

- P28 排除清单已固化：`tools/cross_matrix/matrix_plan.json` 的 `excluded` 共 **20 组**
  （Win11 clang32×4、macOS clang32/gcc32×8、honor gcc32/clang32×8）。这 20 组是**组表未声明
  的客观不存在组合**：驱动组表本身不列它们，`--dry-run` 以“组表未列 20”报出，不执行、不生成
  假结果、不伪造 UNSUPPORTED；最终矩阵以 `matrix_plan.json` 的 `excluded` 为排除口径权威清单。
  `--exclude host|label|opt|reason` 只作用于**组表内**组合（用于“工具链存在但预检失败”的组合），
  对结构性不存在的 20 组不适用。
- honor 设备（P28/P53/P55 历史记录）：ssh 目标 `honor@192.168.5.30`（当时曾为密码登录，后续已配置
  免密 key；**当前连通性以真实探测为准**，不得据历史记录当作已就绪/已通过）；
  远端根 `/home/wpx/cxx14-matrix-work`（持久磁盘，不写仓库；可用 `HONOR_ROOT` 覆盖）；`python3` 3.12.3、`cmake` 3.28.3、
  `ninja` 1.11.1、aarch64 `g++` 13.3.0 / `clang++` 18.1.3；`flock` 可用。
  `--only honor --opts "" --dry-run` 应列出 **8 组**（gcc64/clang64 × Debug/O1/O2/O3）；
  报出的“组表未列 8”即 aarch64 32 位（P28 排除口径，不伪造 UNSUPPORTED）。
- Windows MSYS2 的 `flock` 可用性未在最终矩阵中验证；脚本已内置 `mkdir` 原子锁
  退化路径（逻辑审查通过，未在 Windows 真机执行）。
- `run_group.py` 按当前树实际发现 18 个公开模块的 `unit|integration` 运行时用例；**跨系统
  Linux/macOS/MinGW 不写死用例数**，以运行器当次发现/CMake 公开 C++98 注册为准（旧计数已不是
  当前口径，不得作为通过依据）。
- MSVC 编排当前 staged **86** 个公开 C++98 运行时用例 = **native 76 + win32-emulation 10**；
  该 86 是 MSVC harness 口径（`CANONICAL_TESTS=86`），不是跨系统驱动用例数；win32-emulation
  仅 MSVC/test-only POSIX shim，单列且不计入 `public_matrix_pass`。树变化时以实际注册结果为准。

## 附：32 位 C++14 参考侧环境与第二轮矩阵驱动（Round-2 新增）

### 为什么需要
老机器（centos6/7）的 `devtoolset-9` 只装 x86_64，其 `.../gcc/x86_64-redhat-linux/9/32/`
下的 `libstdc++.a`、`libstdc++fs.a`、`libstdc++_nonshared.a` 是指向不存在的
`i686-redhat-linux/9/` 的**断链** → `g++-9 -m32 -std=c++14` 只能编译、不能链接，
导致 oracle 差分测试的 std C++14 参考侧在 32 位组无法编译（矩阵 SKIP-ENV）。

### 工具
| 文件 | 作用 |
|---|---|
| `build_gcc9_m32.sh` | 在 EL6/EL7 本机构建 GCC 9.3.0 的 32 位 libgcc+libstdc++（`--without-isl`，in-tree gmp/mpfr/mpc，用 devtoolset g++ 作 host） |
| `install_gcc9_m32_into_devtoolset.sh` | 把 32 位产物补进 devtoolset `9/32/`（替换断链 + `libstdc++.so` 直连 `.so.6`），含自检 |
| `probe_stdref36.sh` | 统计 36 个 `oracle/*_stdref.cpp` 在指定编译器/位数下能否编译通过 |
| `run_matrix_r3.sh` | 第二轮四机矩阵驱动（32 位组的 stdref 编译器走 `--stdref-cxx=/usr/local/bin/g++-9`） |

### 关键事实（实测）
- multilib 安装产物：**32 位在 `<prefix>/lib/`，64 位在 `<prefix>/lib64/`**；target triple 是 `x86_64-pc-linux-gnu`
- 必须在**目标机本机构建**：centos7 上构建的 32 位 libstdc++ 依赖 `aligned_alloc@GLIBC_2.16` / `clock_gettime@GLIBC_2.17`，拷到 centos6（glibc 2.12）会链接失败
- 快捷替代方案（用系统旧 libstdc++ 链接）**不可行**：实测 36 个 stdref 只有 24 个能链上（缺 sized delete、`__throw_out_of_range_fmt`、`_V2::system_category`、`__cxx11` 等新符号）
- 完成后 `g++-9 -m32 -std=c++14` 静态链接（`-static-libstdc++`）即可编译+运行，36 个 stdref 全部通过，32 位组 SKIP-ENV 归零
