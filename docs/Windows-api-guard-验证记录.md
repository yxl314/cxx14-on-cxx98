# Windows API 门禁验证记录（Windows target AST；Windows 主机未验证）

> **最终状态补充（本文件之后）**：Windows **真机** api_guard 已由
> [`docs/evidence/api_guard_windows_host_main_9b5e7e5.md`](evidence/api_guard_windows_host_main_9b5e7e5.md)
> 记录为 **PASS**（rc=0、规则 8、命中 0、违规 0、未覆盖 0）。本文仅保留为“Windows target AST”
> 历史未验证记录，**不得再用“Windows 主机未验证 FAIL”描述当前状态**；当前状态以静态验收报告
> [`docs/evidence/static_gate_acceptance.md`](evidence/static_gate_acceptance.md) 为准。

> **历史证据 / 非当前基线 / 不得作为 Windows 主机通过依据**
>
> 记录时点：`main = f8cbb4b`，工作树 `platform/p101`。本文记录 Linux 上以 mingw-w64 13
> 头文件 + Clang 22 构造 **Windows target AST** 的 `api_guard --platform windows` 结果；
> 它证明了 Windows 目标解析下 `win32_time_api` 规则被覆盖且零违规，但**不是** Windows
> 主机、PowerShell、MSVC/Windows SDK 的验收记录。Windows host job 仍未执行 = **未验证
> FAIL**，不得引用本文宣称 Windows 主机门禁 PASS。

## 1. 结论摘要

| 项 | 结果 |
|---|---|
| Windows target AST（本记录实际执行） | `rc=0`，`小结：PASS（违规 0，未覆盖平台规则 0）` |
| JSON 关键字段 | `platform="windows"`、`status="PASS"`、`violations=0`、`uncovered_platform_rules=[]` |
| 规则数 / 命中 / 所有权内 | 8 / 105 / 105 |
| `raw_builtin_abort` | 命中 2，违规 0（宏展开归属 `CXX14_BUILTIN_ABORT` 定义处） |
| `win32_time_api` | 规则已覆盖（platform=windows）；命中 0，违规 0 |
| Linux 默认门禁 | `rc=1`：违规 0，但 `win32_time_api` 未覆盖 → **FAIL**（符合契约） |
| Windows 主机 `run_api_guard_windows.ps1` | **未执行 = 未验证 FAIL**（当前环境无 Windows 主机 / PowerShell / MSVC Windows SDK） |

## 2. 环境与工具

- 宿主：Linux（Ubuntu 26.04.1 LTS，x86_64），无 Windows 主机、无 PowerShell、无 MSVC
  Windows SDK、无 Wine。
- 编译器/AST 工具：Ubuntu Clang 22.1.2（`clang++`、`clang-query`）。
- Windows 目标头文件：`mingw-w64-common` / `mingw-w64-x86-64-dev` **13.0.0-2ubuntu1**
  （仅 headers，解包到 `/tmp/p101-win/usr/x86_64-w64-mingw32/include`；不是 Windows SDK）。
- 目标：`--target=x86_64-w64-mingw32`，`_WIN32` 预检通过。
- 证据文件：见第 7 节。

## 3. 复现命令（Windows target AST）

```bash
# 0) 取得 mingw-w64 头文件（仅 headers；示例，不依赖系统安装）
mkdir -p /tmp/p101-mingw-debs && cd /tmp/p101-mingw-debs
apt-get download mingw-w64-common mingw-w64-x86-64-dev
rm -rf /tmp/p101-win && mkdir -p /tmp/p101-win
for f in *.deb; do dpkg-deb -x "$f" /tmp/p101-win; done

WIN_INC=/tmp/p101-win/usr/x86_64-w64-mingw32/include

# 1) 确认 Windows 目标预检（_WIN32 必须定义）
printf '#ifndef _WIN32\n#error NOPE\n#endif\nint main(){return 0;}\n' > /tmp/p101-pre.cpp
clang++ --target=x86_64-w64-mingw32 -std=c++98 \
    -isystem "$WIN_INC" -fsyntax-only /tmp/p101-pre.cpp

# 2) 生成供 api_guard 使用的 Windows 目标 compile_commands.json
cat > /tmp/p101-win-compile_commands.json <<EOF
[
  {
    "directory": "/tmp",
    "file": "/tmp/p101-probe.cpp",
    "command": "clang++ --target=x86_64-w64-mingw32 -std=c++98 -I $(pwd)/src/include -isystem $WIN_INC -fsyntax-only /tmp/p101-probe.cpp"
  }
]
EOF

# 3) 跑同一规则集（--platform windows）
python3 src/tools/api_guard.py --repo src --platform windows \
    --compile-db /tmp/p101-win-compile_commands.json \
    --json /tmp/p101-api-windows.json
```

实际命令输出（`/tmp/p101-api-windows.log`）：

```text
规则数：8，命中总数：105，路径所有权内：105，违规：0，未覆盖平台规则：0
raw_builtin_abort        命中 2   违规 0   owner=cxx14/detail/platform/compiler/builtins.hpp  __builtin_abort
win32_time_api           命中 0   违规 0   owner=cxx14/detail/platform/os/win32/  Sleep / QueryPerformanceCounter / GetSystemTimeAsFileTime

小结：PASS（违规 0，未覆盖平台规则 0）
```

JSON（`/tmp/p101-api-windows.json`）关键字段：

```json
{
  "platform": "windows",
  "status": "PASS",
  "rules_total": 8,
  "hits": 105,
  "owned": 105,
  "violations": 0,
  "uncovered_platform_rules": []
}
```

注意：`win32_time_api` 的“覆盖”指当前平台已是 windows、规则 query 已实际执行；
本次命中 0 表示没有发现违规的 Win32 时间 API 调用，**不等于**对真实 Win32 调用做过正向
冒烟。Windows 主机 job 仍需用真实 Windows SDK/clang-cl 执行同一规则集。

## 4. Linux 默认门禁（未覆盖仍 FAIL）

```bash
python3 src/tools/api_guard.py --repo src --gate
```

结果：`rc=1`，`违规 0`，`未覆盖平台规则 1（win32_time_api）`。这是设计契约：Linux AST
看不到 Win32 规则时必须 FAIL，未因本记录而改成 PASS。

## 5. Windows 主机权威 job（尚未执行）

必须由真实 Windows 环境执行以下命令，并提交证据：

```powershell
# 推荐入口（Windows + LLVM，clang-query.exe 在 PATH）
powershell -ExecutionPolicy Bypass -File tools/msvc/run_api_guard_windows.ps1

# 若已有 Windows 构建 compile_commands.json
powershell -ExecutionPolicy Bypass -File tools/msvc/run_api_guard_windows.ps1 `
    -CompileDb C:\build\compile_commands.json

# 等价直接命令
python src\tools\api_guard.py --repo src --platform windows `
    --json out\api_guard_windows.json
```

验收证据必须同时满足：

1. job 退出码为 **0**，stdout 含 `小结：PASS`；
2. `_WIN32` 预检真实通过（不是未验证/rc=2）；
3. `out\api_guard_windows.json` 中 `platform == "windows"`、`status == "PASS"`、
   `violations == 0`、`uncovered_platform_rules == []`；
4. 附完整 job 日志 + JSON；若使用 compile_commands，附该文件或生成命令；
5. 只接受 Windows 规则集真实运行的证据；不得用 Linux 未覆盖 FAIL 或本交叉目标记录替代。

## 6. 缺失项 / 未验证项（明确）

- **Windows 主机/PowerShell/MSVC Windows SDK 均缺失**：`run_api_guard_windows.ps1` 未执行，
  Windows host job 结论为 **未验证 = FAIL**；
- 本次是 Windows **target AST**（mingw-w64 headers + Clang 22），不是 Windows 主机运行；
  它不等价于 MSVC/clang-cl + Windows SDK 的 ABI/宏分支验证；
- `win32_time_api` 本次命中 0：未做真实 Win32 API 调用的正向覆盖用例；
- 未跑库测试/CTest/跨系统矩阵（本任务范围仅为 API 门禁验证）；
- 未改库代码/测试/CMake（task-81 WIN32 CMake 与并发测试保持原样），无 allowlist/skip。

## 7. 证据文件

- [`docs/evidence/api_guard_windows_target.log`](evidence/api_guard_windows_target.log)：
  Windows target AST 运行的完整 stdout；
- [`docs/evidence/api_guard_windows_target.json`](evidence/api_guard_windows_target.json)：
  同一运行的完整 JSON（含 105 条命中与归属信息）；
- [`docs/evidence/api_guard_linux.log`](evidence/api_guard_linux.log)：
  Linux 默认门禁 FAIL（uncovered win32_time_api）完整输出；
- [`docs/evidence/api_guard_windows_mode_no_host.log`](evidence/api_guard_windows_mode_no_host.log)：
  无 Windows 目标/预检失败时 `--platform windows` rc=2 的“未验证=FAIL”输出。
