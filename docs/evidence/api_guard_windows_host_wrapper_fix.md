# Windows api_guard 包装脚本修复与双证据（task-121）

> **当前证据记录**：基线 `main = d91de27`，工作树 `platform/r119`。
> 修复 `tools/msvc/run_api_guard_windows.ps1` 后，**wrapper 与直接 api_guard 命令
> 在真实 Windows 主机上均 rc=0 / PASS**。本文不是完整测试/矩阵通过依据。

## 1. 根因与修复

**根因**：`run_api_guard_windows.ps1` 原本保存为 **UTF-8 无 BOM**，且含中文注释。
Windows PowerShell 5.1 对无 BOM UTF-8 脚本按 ANSI 解码，解析异常导致
`$src` 在后续数组构造时为空，wrapper 在 `Join-Path` 处失败（rc=1）。
已用“仅加 BOM 的同内容副本”在 win11 上验证：rc=0、PASS，确认根因是脚本编码。

**修复内容**（`tools/msvc/run_api_guard_windows.ps1`）：

- 保存为 **UTF-8 with BOM**（Windows PowerShell 5.1 正确解码中文注释/字符串）；
- 路径解析更健壮：`$PSScriptRoot` 为空时回退到
  `Split-Path -Parent $MyInvocation.MyCommand.Path`；
- 默认从脚本位置上两级推 repo；显式 `-Repo` 仍优先；
- `$src` 改名为 `$repoSrc`，显式算 `$apiGuard`，并在调用前用
  `Test-Path` 校验 `repo/src/include` 与 `src/tools/api_guard.py`；
- `clang-query.exe` 改为 `Test-Path -PathType Leaf` 校验，缺失时仍明确
  `未验证=FAIL` 并 exit 2；
- 无 allowlist/baseline/skip/waiver；失败语义不变。

## 2. 真实 Windows 主机结果（两套证据）

### 2.1 wrapper（修复后，ssh 非交互原样运行，无额外参数）

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File `
  C:\Users\wpx\cxx14-api-guard-r119\tools\msvc\run_api_guard_windows.ps1
```

结果：**rc=0**

```text
规则数：8，命中总数：0，路径所有权内：0，违规：0，未覆盖平台规则：0
raw_builtin_abort        命中 0   违规 0
win32_time_api           命中 0   违规 0   owner=cxx14/detail/platform/os/win32/
小结：PASS（违规 0，未覆盖平台规则 0）
   JSON：C:\Users\wpx\cxx14-api-guard-r119\out\api_guard_windows.json
```

JSON：`platform=windows`、`status=PASS`、`violations=0`、
`uncovered_platform_rules=[]`、`rules_total=8`、`hits=0`、`owned=0`。

### 2.2 直接 api_guard 命令（独立复跑）

```powershell
& 'C:\Users\wpx\AppData\Local\Programs\Python\Python314\python.exe' `
  'C:\Users\wpx\cxx14-api-guard-r119\src\tools\api_guard.py' `
  --repo 'C:\Users\wpx\cxx14-api-guard-r119\src' `
  --platform windows `
  --clang-query 'D:\Program Files\msys2\mingw64\bin\clang-query.exe' `
  --json 'C:\Users\wpx\cxx14-api-guard-r119\out\api_guard_windows_direct.json'
```

结果：**rc=0**，`小结：PASS（违规 0，未覆盖平台规则 0）`；JSON 同样
`platform=windows`、`status=PASS`、`violations=0`、`uncovered_platform_rules=[]`。

> 两套结果均真实执行；wrapper 修复前的失败证据
> `api_guard_windows_host.script_attempt.stderr.log` 保留，不删除、不用直接
> 命令掩盖 wrapper 失败。

## 3. 环境与同步

| 项 | 值 |
|---|---|
| Windows 主机 | `ssh win11`，`Microsoft Windows 10.0.26300.9974`，PowerShell 5.1.26100.9818 |
| Python | 3.14.10（`C:\Users\wpx\AppData\Local\Programs\Python\Python314\python.exe`） |
| clang-query / clang | MSYS2 mingw64，LLVM 23.1.5（`D:\Program Files\msys2\mingw64\bin\`） |
| 同步内容 | `src/include`、`src/tools/api_guard.py`、`config/api_rules.json`、修复后的 `tools/msvc/run_api_guard_windows.ps1` |
| 远程目录 | `C:\Users\wpx\cxx14-api-guard-r119` |
| tar sha256 | `4aeadee02cfd9baf60ea8d5aea0b2ab318b9a394cd355a158cd928c02d0b0cd7` |

## 4. 证据文件

- [`api_guard_windows_host_wrapper.stdout.log`](api_guard_windows_host_wrapper.stdout.log)：
  wrapper rc=0 / PASS 完整 stdout；
- [`api_guard_windows_host_wrapper.json`](api_guard_windows_host_wrapper.json)：wrapper JSON；
- [`api_guard_windows_host_wrapper.stderr.log`](api_guard_windows_host_wrapper.stderr.log)：
  wrapper stderr（仅 SSH PQ warning）；
- [`api_guard_windows_host_direct.stdout.log`](api_guard_windows_host_direct.stdout.log)：
  直接命令 rc=0 / PASS 完整 stdout；
- [`api_guard_windows_host_direct.json`](api_guard_windows_host_direct.json)：直接命令 JSON；
- [`api_guard_windows_host_direct.stderr.log`](api_guard_windows_host_direct.stderr.log)：
  直接命令 stderr（仅 SSH PQ warning）；
- [`api_guard_windows_host.script_attempt.stderr.log`](api_guard_windows_host.script_attempt.stderr.log)：
  修复前 wrapper rc=1 的真实失败证据（保留）；
- [`api_guard_windows_host.env.log`](api_guard_windows_host.env.log)：Windows/PowerShell/
  Python/clang-query 版本与环境。

## 5. 未验证/限制

- 只跑 `api_guard --platform windows`（umbrella probe）；未跑完整测试/矩阵；
- Windows 编译器为 MSYS2 mingw64 LLVM 23.1.5，不是 MSVC/clang-cl + Windows SDK 分支；
- `win32_time_api` 本次命中 0（规则已覆盖，uncovered=[]）；规则正向抓取能力由
  task-104 fixture/selftest 证明；
- 无 allowlist/baseline/skip；未改库代码/测试。
