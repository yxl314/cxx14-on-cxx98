# 最终 main 静态门禁复跑（task-26 收尾，基线 `4313179`）

> 基线：**final main = `4313179`**（含 CMake 兼容 `874d1d3`、全部设备/honor 报告）。
> 本目录是 task-26 的**真实门禁复跑证据**，不是历史引用；命令与 rc 原样记录，未改代码。
> 生成时间：2026-12-03T16:2x+08:00；执行机：Linux（宿主）+ 真实 Windows 11（`tipray`）。

## 1. Linux/POSIX：`run_all.py`

```bash
cd <r106 工作树，HEAD=4313179>
python3 src/tools/guards/run_all.py --repo .
```

- **rc=1**（真实，原样记录）；汇总 **PASS 8 / FAIL 1**；已解析违规合计 **0**；未覆盖平台规则合计 **1**。
- 日志：[`run_all.log`](final_gate_4313179/run_all.log)

| # | 门禁 | 状态 | 违规统计 |
|---|---|---|---|
| 1 | platform_guard | PASS | 违规 0 |
| 2 | layer_guard | PASS | 违规 0，悬空 0 |
| 3 | api_guard | **FAIL** | 违规 0，**未覆盖平台 1** |
| 4 | cpd_guard | PASS | actionable 0，克隆组 783 |
| 5 | module_guard | PASS | 违规 0 |
| 6 | raw_guard | PASS | 违规 0 |
| 7 | module_api_guard | PASS | 违规 0 |
| 8 | config_check | PASS | 不一致 0，检查项 1663 |
| 9 | check_layout | PASS | 违规 0 |

`api_guard` 的 FAIL 详情（`run_all.log`）：

- 门禁平台：`posix`；规则数 8，命中总数 88，路径所有权内 88，**违规 0**；
- 未覆盖平台规则（当前平台 AST 看不到，必须由对应平台 job 覆盖，本平台判 FAIL）：
  **`win32_time_api`（platforms=['windows']）**。
- 该 FAIL 是**平台覆盖要求**（Windows 专属规则在 POSIX 不可见），不是代码违规；
  对应平台 job 见 §2，真实 Windows 主机 `uncovered=[]`。

## 2. Linux/POSIX：`run_all.py --selftest`

```bash
python3 src/tools/guards/run_all.py --repo . --selftest
```

- **rc=0**；门禁自检汇总 **PASS 9 / FAIL 0**；运行器零容忍负向自检 **PASS 7 / FAIL 0**。
- 日志：[`run_all_selftest.log`](final_gate_4313179/run_all_selftest.log)

## 3. Windows 主机：api_guard wrapper（真实 win11）

- 同步子集：`src/include`、`src/tools/api_guard.py`、`config/api_rules.json`、
  `tools/msvc/run_api_guard_windows.ps1`（tar sha256 `d3a4c583dde47095fed07c5d4422707e1b274f1ec0a15b3f5a25a7265085fb28`）；
  远程目录 `C:\Users\wpx\cxx14-api-guard-final-4313179`。
- 命令：
  `powershell -NoProfile -ExecutionPolicy Bypass -File C:\Users\wpx\cxx14-api-guard-final-4313179\tools\msvc\run_api_guard_windows.ps1`
- 结果：**rc=0**；规则数 8、命中 0、路径所有权内 0、**违规 0**、**未覆盖平台规则 0**；
  JSON `status=PASS`、`uncovered_platform_rules=[]`。
- 证据：
  [`api_guard_windows.stdout.log`](final_gate_4313179/api_guard_windows.stdout.log)、
  [`.stderr.log`](final_gate_4313179/api_guard_windows.stderr.log)、
  [`.json`](final_gate_4313179/api_guard_windows.json)、
  [`.env.log`](final_gate_4313179/api_guard_windows.env.log)
  （Windows 控制台输出为 GBK 编码，JSON 为 ASCII/UTF-8 可复核；stderr 仅 SSH post-quantum warning）。

## 4. 结论（零容忍口径，如实）

- 在**适用平台**上：9 项门禁全部 PASS、违规 0；无 allowlist / baseline / waiver / skip / 放行参数。
- POSIX `run_all.py` 总 rc=1 **仅由** `api_guard` 的 `win32_time_api` 未覆盖触发；
  该规则已在真实 Windows 主机执行并 `uncovered=[]`、违规 0（零容忍设计要求“未覆盖即 FAIL”，
  不以 POSIX 结果冒充 Windows 通过，也不豁免）。
- 与 `docs/evidence/static_gate_acceptance.md`（task-74，基线 `edbc2b4`）的验收口径一致：
  POSIX 8/9 + Windows API 真实 PASS；本文件是**最终 main `4313179` 的复跑证据**。
