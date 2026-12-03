# Windows 主机 api_guard 真实验证（task-119）

> **当前证据记录**：基线 `main = 7f04bd1`，工作树 `platform/r119`。
> 本次在真实 Windows 主机上执行了 api_guard `--platform windows`，结果为
> **rc=0 / PASS / violations=0 / uncovered_platform_rules=[]**。
> 这是 Windows 主机 AST 门禁结果；不是完整测试/矩阵通过依据。

## 1. 环境与同步

| 项 | 值 |
|---|---|
| Windows 主机 | `ssh win11`，主机名 `tipray`，`Microsoft Windows 10.0.26300.9974` |
| PowerShell | 5.1.26100.9818 |
| Python | 3.14.10（`C:\Users\wpx\AppData\Local\Programs\Python\Python314\python.exe`） |
| clang / clang-query | MSYS2 mingw64，LLVM 23.1.5（`D:\Program Files\msys2\mingw64\bin\`） |
| 同步内容 | `src/include`、`src/tools/api_guard.py`、`config/api_rules.json`、`tools/msvc/run_api_guard_windows.ps1` |
| 本地 tar | 572 KB，sha256 `cf954a01636bb419b6484550b3b09a330b8863910f7be4743307df98b56b3663` |
| 远程目录 | `C:\Users\wpx\cxx14-api-guard-r119`（解包后含 `src/`、`config/`、`tools/`） |

同步/解包命令（Linux 工作树 → Windows）：

```bash
tar -czf work/task119/repo.tar.gz src/include src/tools/api_guard.py \
    config/api_rules.json tools/msvc/run_api_guard_windows.ps1
ssh win11 'powershell -NoProfile -Command "Remove-Item -Recurse -Force C:\Users\wpx\cxx14-api-guard-r119 -ErrorAction SilentlyContinue; New-Item -ItemType Directory -Force C:\Users\wpx\cxx14-api-guard-r119 | Out-Null"'
scp work/task119/repo.tar.gz 'win11:C:\Users\wpx\cxx14-api-guard-r119\repo.tar.gz'
ssh win11 'powershell -NoProfile -Command "Set-Location C:\Users\wpx\cxx14-api-guard-r119; tar -xzf repo.tar.gz"'
```

## 2. 执行与结果

### 2.1 `run_api_guard_windows.ps1`（wrapper 在当前 SSH 调用下失败）

命令（含显式 Repo 参数也复现）：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File `
  C:\Users\wpx\cxx14-api-guard-r119\tools\msvc\run_api_guard_windows.ps1 `
  -Repo C:\Users\wpx\cxx14-api-guard-r119
```

实际 **rc=1**，wrapper 在 `$argsList` 处报 `Join-Path : ... Path 为空`（`$src` 为空），
未进入 api_guard；**这不是 api_guard 的 FAIL，而是 wrapper 脚本在本次 SSH
非交互调用下的参数/路径解析问题**。完整 stderr 见
`api_guard_windows_host.script_attempt.stderr.log`。按任务定义“脚本或等价
api_guard --platform windows”，改用下面的等价直接命令完成真实验证；本任务
未修改该工具脚本（不在 docs/evidence 证据变更范围内）。

### 2.2 等价直接命令（真实 Windows 主机，成功）

```powershell
& 'C:\Users\wpx\AppData\Local\Programs\Python\Python314\python.exe' `
  'C:\Users\wpx\cxx14-api-guard-r119\src\tools\api_guard.py' `
  --repo 'C:\Users\wpx\cxx14-api-guard-r119\src' `
  --platform windows `
  --clang-query 'D:\Program Files\msys2\mingw64\bin\clang-query.exe' `
  --json 'C:\Users\wpx\cxx14-api-guard-r119\out\api_guard_windows.json'
```

真实结果 **rc=0**：

```text
规则数：8，命中总数：0，路径所有权内：0，违规：0，未覆盖平台规则：0
raw_builtin_abort        命中 0   违规 0
win32_time_api           命中 0   违规 0   owner=cxx14/detail/platform/os/win32/
小结：PASS（违规 0，未覆盖平台规则 0）
   JSON：C:\Users\wpx\cxx14-api-guard-r119\out\api_guard_windows.json
```

JSON 关键字段（已取回）：

```json
{
  "platform": "windows",
  "status": "PASS",
  "rules_total": 8,
  "hits": 0,
  "owned": 0,
  "violations": 0,
  "uncovered_platform_rules": []
}
```

说明：Windows 主机 AST 使 `win32_time_api` 规则**被实际覆盖**（`uncovered=[]`）；
命中 0 表示本次 umbrella probe 未发现违规 Win32 时间调用，不是规则空转
（规则正向覆盖已由 task-104 的 fixture/selftest 证明）。本次 `platform=windows`
且真实 Windows 主机执行，不再处于“未验证=FAIL”。

## 3. 证据文件

- [`api_guard_windows_host.stdout.log`](api_guard_windows_host.stdout.log)：
  直接命令完整 stdout（UTF-8 解码）；
- [`api_guard_windows_host.stderr.log`](api_guard_windows_host.stderr.log)：
  直接命令 stderr（仅 SSH 的 post-quantum warning，无 api_guard 错误）；
- [`api_guard_windows_host.json`](api_guard_windows_host.json)：完整 JSON；
- [`api_guard_windows_host.env.log`](api_guard_windows_host.env.log)：Windows、
  PowerShell、Python、clang-query 版本与环境；
- [`api_guard_windows_host.script_attempt.stderr.log`](api_guard_windows_host.script_attempt.stderr.log)：
  wrapper 失败的真实 stderr（保留，不掩饰）。

## 4. 未验证/限制（明确）

- wrapper `tools/msvc/run_api_guard_windows.ps1` 在当前 SSH 非交互调用下 rc=1
  （`$src` 为空），先用等价直接命令完成验证；若需 wrapper 自身通过，需后续
  修该脚本的 `$PSScriptRoot`/Repo 解析并在 Windows 重跑（本任务未改工具）；
- 本次 Windows 编译器为 MSYS2 mingw64 LLVM 23.1.5（`x86_64-w64-windows-gnu`），
  不是 MSVC/clang-cl + Windows SDK 分支；Windows 主机、`_WIN32` 平台覆盖真实，
  但 MSVC 专属分支仍未在本 job 覆盖；
- 只跑 api_guard `--platform windows`，未跑完整测试/矩阵；未使用 compile_commands
  （Windows 主机 preflight 已直接通过）；
- 无 allowlist/baseline/skip；未改库代码/测试。
