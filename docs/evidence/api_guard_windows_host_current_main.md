# 当前 main Windows 主机 api_guard 复验（task-123）

> **当前证据记录**：干净同步自 `main = 89ec62e`，工作树 `platform/r119`。
> 在真实 Windows 主机上用**修复后的 wrapper（无额外参数）**执行
> `api_guard --platform windows`，结果 **rc=0 / PASS / JSON uncovered=[]**。
> 本记录不是完整测试/矩阵通过依据。

## 1. 同步与执行

从当前 main 同步以下子集到 Windows 新目录：

```text
src/include
src/tools/api_guard.py
config/api_rules.json
tools/msvc/run_api_guard_windows.ps1
```

- 本地 tar sha256：`4aeadee02cfd9baf60ea8d5aea0b2ab318b9a394cd355a158cd928c02d0b0cd7`
- 远程新目录：`C:\Users\wpx\cxx14-api-guard-r123`
- 解包后 `config/`、`src/`、`tools/` 就位；
- 执行（无 `-Repo`/无 compile_commands，ssh 非交互原样）：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File `
  C:\Users\wpx\cxx14-api-guard-r123\tools\msvc\run_api_guard_windows.ps1
```

结果：**rc=0**

```text
规则数：8，命中总数：0，路径所有权内：0，违规：0，未覆盖平台规则：0
raw_builtin_abort        命中 0   违规 0
win32_time_api           命中 0   违规 0   owner=cxx14/detail/platform/os/win32/
小结：PASS（违规 0，未覆盖平台规则 0）
   JSON：C:\Users\wpx\cxx14-api-guard-r123\out\api_guard_windows.json
```

JSON（已取回）：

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

## 2. 环境

| 项 | 值 |
|---|---|
| Windows | `Microsoft Windows 10.0.26300.9974`，主机名 `tipray` |
| PowerShell | 5.1.26100.9818 |
| Python | 3.14.10（`C:\Users\wpx\AppData\Local\Programs\Python\Python314\python.exe`） |
| clang-query / clang | MSYS2 mingw64 LLVM 23.1.5（`D:\Program Files\msys2\mingw64\bin\`） |
| 基线 | `main = 89ec62e109266a7ccc1850939774b16e55825b72` |

## 3. 证据文件

- [`api_guard_windows_host_current_main.stdout.log`](api_guard_windows_host_current_main.stdout.log)：
  wrapper 完整 stdout（rc=0 / PASS）；
- [`api_guard_windows_host_current_main.stderr.log`](api_guard_windows_host_current_main.stderr.log)：
  stderr（仅 SSH post-quantum warning）；
- [`api_guard_windows_host_current_main.json`](api_guard_windows_host_current_main.json)：完整 JSON；
- [`api_guard_windows_host_current_main.env.log`](api_guard_windows_host_current_main.env.log)：
  环境、同步 tar hash、远程目录、wrapper 命令与 rc。

## 4. 限制 / 未验证

- 只跑 `api_guard --platform windows`（umbrella probe）；未跑完整测试/CTest/矩阵；
- Windows 编译器为 MSYS2 mingw64 LLVM 23.1.5（`x86_64-w64-windows-gnu`），
  不是 MSVC/clang-cl + Windows SDK 分支；
- `win32_time_api` 本次命中 0：规则已实际覆盖（`uncovered=[]`），正向抓取能力由
  task-104 fixture/selftest 证明；
- 无 allowlist/baseline/skip；未改库代码/测试；
- 本次为 wrapper 无参数原样运行，未额外使用 compile_commands。
