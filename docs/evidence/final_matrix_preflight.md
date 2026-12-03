# 最终矩阵设备与工具链预检（只读，不跑测试）

> **基线**：`main = d91de27`（工作树 `/home/wpx/桌面/tmp/platform-team/r106`，分支 `platform/r106`）。
> **预检时间**：2026-12-03 12:00 +0800（UTC 04:00）。
> **口径**：只做 `--version` / `--dry-run` / 只读探测；**未编译、未链接、未跑任何测试/矩阵**；
> 未写 `/tmp`（dry-run 的临时结果目录在 worktree 内生成后即删除）。
> 无法访问或未能验证的能力如实标为“未验证”，不得计为通过。

## 1. 结论摘要

- **7 台设备全部可达**（macOS 的 SSH 会话间歇性 banner 超时，重试后可完成只读探测；正式矩阵执行前必须复测）。
- **92 个有效组合可执行**：`矩阵清单校验器`（4873 项）PASS，`drive_matrix.sh --dry-run` 输出
  **理论 112 = 组表有效 92 + 组表未列 20**；**MSVC 单列 2**（x64/x86）不混入 92。
- **20 个排除组合客观成立**：win11 clang32×4、macOS gcc32×4 + clang32×4、honor gcc32×4 + clang32×4
  （详见 §3）。排除不是放行：被排除组合不得计入通过证据。
- **32 位能力**：ubuntu26/22/16/centos6 的 `g++ -m32` 预检/CRT/libstdc++ 就绪；win11 有
  `/mingw32/bin/g++.exe`（32 位 MinGW gcc）但 **无 32 位 clang**；macOS SDK 无 i386 目标；honor 无 `-m32`。
- **MSVC cl 19.51.36260（x64/x86）真实可用**（VS 2026 / MSVC 14.51 工具集）。
- **发现 1 项计数漂移（不阻塞执行）**：`tools/msvc/run_matrix.sh` 的 `CANONICAL_TESTS=84`，
  当前树公开 C++98 测试已 86（main 新增 2 个公开回归用例），dry-run 只打印 NOTE 不中止；
  正式 MSVC 矩阵前应同步该常量（属于矩阵 harness 维护项，不在本次只读预检改动范围）。
- **发现 1 项清单措辞小偏差**：win11 的 gcc32 组实际编译器为 `/mingw32/bin/g++.exe`（16.2.0），
  清单 `compiler_version` 标注为 “MinGW gcc 16.2.0 (ucrt64)”，括号里的运行时前缀不准确（版本正确）。

## 2. 逐设备能力（实测）

| 设备 | 可达性 | OS / 内核 | 架构 | 核数 | gcc | clang | 32 位 multilib / 加载器 | python3 | CMake |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| ubuntu26（本机，127.0.0.1） | 本地 | Ubuntu 26.04.1 LTS / 7.0.0-31-generic | x86_64 | 8 | 15.2.0 | 22.1.2 | **OK**：`-m32` 预处理通过；`/usr/lib32` 下 crt1/crti/crtn、libstdc++、libc、ld-linux.so.2 全在 | 3.14.4 | 4.2.3 |
| ubuntu22（192.168.253.128） | SSH 免密 OK | Ubuntu 22.04.5 LTS / 6.8.0-136 | x86_64 | 4 | 11.4.0 | 14.0.0 | **OK**：`-m32` 预处理通过；crt1/crti/crtn、libstdc++、libc、ld-linux.so.2 全在 | 3.10.12 | 3.22.1 |
| ubuntu16（192.168.253.135） | SSH 免密 OK | Ubuntu 16.04.7 LTS / 4.15.0-142 | x86_64 | 4 | 5.4.0 | 3.8.0 | **OK**：`-m32` 预处理通过；crt1/crti/crtn、libstdc++、libc 可解析；`/lib/ld-linux.so.2` 与 `/lib32/ld-linux.so.2` 在（`/usr/lib32/libc.so.6` 路径不存在，但 g++ 解析 libc 成功） | 3.5.2 | 3.5.1 |
| centos6（192.168.253.130） | SSH 免密 OK | CentOS 6.10 / 2.6.32-754 | x86_64 | 4 | 4.4.7 | 3.4.2 | **OK**：`-m32` 预处理通过；crt1/crti/crtn、libstdc++、libc 可解析；`/lib/ld-linux.so.2` 在（multilib 布局在 `/lib`、无 `/usr/lib32`） | 3.4.10（默认）/ **3.11.18**（`/usr/local/bin/python3.11`，矩阵使用） | 无（run_group.py 不需要） |
| win11（192.168.253.1） | SSH 免密 OK | Windows 11 专业版 10.0.26300（MSYS2） | x86_64 | 20 | 16.2.0（`/ucrt64/bin/g++.exe`、`/mingw32/bin/g++.exe` 均 16.2.0） | 23.1.5（`/ucrt64/bin/clang++.exe`） | gcc32 有 `/mingw32/bin/g++.exe`；**clang32 不存在**（`/mingw32/bin/clang*.exe` 缺失） | 3.14.10（`/ucrt64/bin/python3`） | 4.5.1 |
| macos（192.168.253.131） | **间歇可达**（ping 0.7ms；SSH banner 多次超时，重试后成功） | macOS 15.7.7 / Darwin 24.6.0 | x86_64 | 8 | GNU gcc 14.4.0（`/usr/local/bin/g++-14 → /Users/wpx/gcc-14.4.0/bin/g++`） | Apple clang 17.0.0（clang-1700.0.13.5，`/usr/bin/clang++`） | **无 i386 目标**（SDK 15 已确认；32 位组合按清单排除） | 3.9.6（`/usr/bin/python3`） | 无（run_group.py 不需要） |
| honor（honor@192.168.5.30） | SSH 免密 OK | Ubuntu 24.04.5 LTS（PRoot aarch64）/ 6.2.1-PRoot-Distro | aarch64 | 8（PRoot 宿主核数；**策略只允许 2 核**，drive 导出 `CMAKE_BUILD_PARALLEL_LEVEL=2`/`MAKEFLAGS=-j2`） | 13.3.0 | 18.1.3 | **无 `-m32`**（`g++: unrecognized command-line option '-m32'`），32 位组合按清单排除 | 3.12.3 | 3.28.3 |

补充实测：

- MSVC：`vcvarsall.bat x64` / `x86` 均解析到 **cl 19.51.36260**（VS 2026，MSVC 14.51 工具集）；
  MSYS2 bash 位于 `D:\Program Files\msys2\usr\bin\bash.exe`（drive 的 win 路径假设成立）。
- 所有 Linux 设备 `g++ -m32 -E -x c++ /dev/null` 均返回 0（32 位预处理可用）；
  honor 同命令返回非 0（确认 32 位不可用，与排除清单一致）。
- 各设备编译器版本与 `matrix_plan.json` 的 `compiler_version` **逐项一致**
  （ubuntu26 15.2.0/22.1.2、ubuntu22 11.4.0/14.0.0、ubuntu16 5.4.0/3.8.0、centos6 4.4.7/3.4.2、
  win11 16.2.0/23.1.5、macOS 14.4.0/17.0.0、honor 13.3.0/18.1.3）。

## 3. 矩阵清单核对（112 / 92 / 20 / 2）

`python3 tools/cross_matrix/validate_matrix_plan.py`（只读校验，未构建/未跑测试）：

```text
== 矩阵清单 dry-run 校验 ==
理论 112 = 有效 92 + 排除 20（MSVC 单列 2，不混入）
执行方式：run_group.py 92 组（drive_matrix.sh 统一单进程；无 CMake/ctest）
各设备有效组合：ubuntu26=16，ubuntu22=16，ubuntu16=16，centos6=16，win11=12，macos=8，honor=8
校验项 4873，失败 0
PASS：数字自洽、92 组命令模板与当前 run_group.py 执行器一致、锁/串行/honor -j2/MSVC 单列口径完整（未构建/未跑测试）
```

`tools/cross_matrix/drive_matrix.sh --dry-run`（不 ssh/scp/tar，不执行测试）：

```text
== dry-run：opts=[Debug O1 O2 O3] hosts=[ubuntu26 ubuntu22 ubuntu16 centos6 macos win11 honor] jobs=1 lock_timeout=21600s
== dry-run：理论 112，组表有效 92，P28 排除 0，组表未列 20（未列项=组表未声明的结构性排除，口径见 matrix_plan.json；不在执行器伪造 UNSUPPORTED）
RC=0
```

逐设备有效组合：ubuntu26=16（gcc/clang × 32/64 × 4 优化档）、ubuntu22=16、ubuntu16=16、centos6=16、
win11=12（mingw-gcc64/mingw-gcc32/mingw-clang64 × 4）、macos=8（clang64/gnu-gcc14-64 × 4）、honor=8（gcc64/clang64 × 4）。

**排除 20 组（客观不存在，不是放行）**：

| 设备 | 排除组合 | 数量 | 实测依据 |
| --- | --- | --- | --- |
| win11 | clang 32 位 × {Debug,O1,O2,O3} | 4 | `/mingw32` 无 clang++；ucrt64 clang 无 32 位目标库 |
| macos | gcc 32 位 × 4 + clang 32 位 × 4 | 8 | macOS 15 SDK 无 i386 slice / 32 位运行库 |
| honor | gcc 32 位 × 4 + clang 32 位 × 4 | 8 | aarch64 `-m32` 不被 g++ 接受，clang 缺 32 位 ARM crt |

**MSVC 单列 2**：win11 MSVC cl 19.51 × {x64,x86} 由 `tools/msvc/run_matrix.sh` 独立驱动，
单一构建选项、无 4 优化档，**不混入 92**；`run_matrix.sh --dry-run` 返回 0（archs=[x64 x86]，
tests=86，机器锁 `/tmp/cxx14-matrix-win11-msvc.lock`，未 ssh/scp/tar、未执行）。

## 4. 未验证 / 风险清单（不等于通过）

1. **macOS SSH 稳定性**：多次出现 `Connection timed out during banner exchange`（同一时段重试可成功）。
   最终矩阵执行前必须复测 SSH 可用性；矩阵执行中若出现 banner 超时按 FAIL 记录，不得当通过。
2. **macOS i386 slice**：按清单判定“无 32 位目标”排除；本次未直接复验 SDK i386 slice
   （SDK 版本 15.5 已确认；i386 切片检查因 SSH 间歇失败未取到输出）——排除理由沿用清单历史实测。
3. **MSVC 计数漂移**：`run_matrix.sh` 的 `CANONICAL_TESTS=84` 与当前公开 C++98 测试 86 不一致
   （仅 NOTE，不中止）；MSVC 正式矩阵前需由 harness 维护方同步（本次只读预检未改）。
4. **win11 清单措辞**：gcc32 组 `compiler_version` 括号标注 “ucrt64” 不准确（实际为 mingw32 g++ 16.2.0）；
   版本号本身正确，仅文字标注需修正。
5. **honor 核数**：PRoot 内 `nproc=8`，策略限制 2 核；执行器已导出 2 核并行策略，
   但 `run_group.py` 本身串行，实际并发受锁与单进程约束。
6. 未编译任何源码、未运行任何测试/矩阵；92 组“可执行”仅表示清单/工具链/脚本 dry-run 自洽，
   **不代表已通过**。

## 5. 执行前检查命令（复现用）

```bash
# 清单自洽（只读）
python3 tools/cross_matrix/validate_matrix_plan.py

# 组合计划 dry-run（不 ssh/scp/tar）
tools/cross_matrix/drive_matrix.sh --dry-run

# MSVC 单列 dry-run（仅打印计划）
tools/msvc/run_matrix.sh --dry-run

# 逐设备只读探测（示例）
ssh ubuntu22 'gcc --version | head -1; clang --version | head -1; g++ -m32 -E -x c++ /dev/null'
ssh macos   'clang++ --version | head -1; /usr/local/bin/g++-14 --version | head -1'
ssh win11   'call "D:\Program Files\Microsoft Visual Studio\VC\Auxiliary\Build\vcvarsall.bat" x64 >nul 2>&1 && cl 2>&1 | findstr Version'
ssh honor@192.168.5.30 'gcc --version | head -1; clang --version | head -1; g++ -m32 -E -x c++ /dev/null'
```

## 6. 变更范围

- 仅新增本证据文件；未改库代码、测试、CMake、矩阵清单或执行器；无 allowlist/跳过/放行参数。
- dry-run 在 worktree 内产生的 `tools/cross_matrix/out/`、`tools/msvc/out/` 临时结果已删除。
