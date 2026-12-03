# 最终 main Windows 主机 api_guard 复验（task-128）

> **当前证据记录**：最终静态验收基线 `main = 9b5e7e5`（含 task-81 的
> atomic/win32/CMake 变更），工作树 `platform/r119`。
> 从当前 main **干净同步**到 Windows 新目录后，ssh 非交互原样运行修复后的
> `run_api_guard_windows.ps1`，结果 **rc=0 / PASS / violations=0 / uncovered=[]**。
> 本记录不是完整测试/矩阵通过依据。

## 1. 同步与执行

同步子集（当前 main）：

```text
src/include
src/tools/api_guard.py
config/api_rules.json
tools/msvc/run_api_guard_windows.ps1
```

- 本地 tar sha256：`2d8d9fa3d7e12bec377681a230eb2be29d8b2331889fe7be219dc92f061c1757`；
- Windows 新目录：`C:\Users\wpx\cxx14-api-guard-r128`；
- 解包后含 `config/`、`src/`、`tools/`；
- 执行（**无额外参数**，ssh 非交互原样）：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File `
  C:\Users\wpx\cxx14-api-guard-r128\tools\msvc\run_api_guard_windows.ps1
```

结果：**rc=0**

```text
规则数：8，命中总数：0，路径所有权内：0，违规：0，未覆盖平台规则：0
raw_builtin_abort        命中 0   违规 0
win32_time_api           命中 0   违规 0   owner=cxx14/detail/platform/os/win32/
小结：PASS（违规 0，未覆盖平台规则 0）
   JSON：C:\Users\wpx\cxx14-api-guard-r128\out\api_guard_windows.json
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
| 基线 | `main = 9b5e7e5b433dfd0f405d5a50467f6a871636559b` |

wrapper 失败即非 PASS；本次真实 rc=0，未用直接命令替代。

## 3. 证据文件

- [`api_guard_windows_host_main_9b5e7e5.stdout.log`](api_guard_windows_host_main_9b5e7e5.stdout.log)：
  wrapper 完整 stdout（rc=0 / PASS）；
- [`api_guard_windows_host_main_9b5e7e5.stderr.log`](api_guard_windows_host_main_9b5e7e5.stderr.log)：
  stderr（仅 SSH post-quantum warning）；
- [`api_guard_windows_host_main_9b5e7e5.json`](api_guard_windows_host_main_9b5e7e5.json)：完整 JSON；
- [`api_guard_windows_host_main_9b5e7e5.env.log`](api_guard_windows_host_main_9b5e7e5.env.log)：
  Windows/PowerShell/Python/clang-query 版本、tar hash、远程目录、wrapper 命令/rc。

## 4. 限制 / 未验证

- 仅跑 `api_guard --platform windows`（umbrella probe）；未跑完整测试/CTest/矩阵；
- Windows 编译器为 MSYS2 mingw64 LLVM 23.1.5（`x86_64-w64-windows-gnu`），
  不是 MSVC/clang-cl + Windows SDK 分支；
- `win32_time_api` 本次命中 0：规则实际覆盖（`uncovered=[]`），正向抓取由
  task-104 fixture/selftest 证明；
- 无 allowlist/baseline/skip；未改库代码/测试；未使用 compile_commands。
