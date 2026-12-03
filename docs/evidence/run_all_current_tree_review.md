# 统一运行器当前树复核（main = 7f04bd1）

> **性质**：当前基线实跑证据，不是历史快照；结论以本页命令在
> `/home/wpx/桌面/tmp/platform-team/r120`（`platform/r120`，基线
> `7f04bd1`，含 task-106/114 测试提交）上的真实输出为准。
> 本复核未改门禁/库代码/测试/CMake，未跑库测试或矩阵。

## 1. 运行命令与结论

```bash
cd /home/wpx/桌面/tmp/platform-team/r120
python3 src/tools/guards/run_all.py --selftest   # rc=0
python3 src/tools/guards/run_all.py             # rc=1（预期：仅 api_guard Windows 未覆盖 FAIL）
```

| 命令 | 结果 | 说明 |
|---|---|---|
| `run_all.py --selftest` | **rc=0，PASS 9 / FAIL 0；运行器负向自检 7/7** | 9 个固定门禁均有真实 `--selftest`，无 N/A；负向自检覆盖 config_check 失败注入/缺脚本/缺工具/未覆盖平台/无 PASS 证据/无放行参数 |
| `run_all.py`（默认 gate 模式） | **rc=1，PASS 8 / FAIL 1；已解析违规合计 0，未覆盖平台规则合计 1** | 唯一 FAIL 为 `api_guard`：本 POSIX 宿主无 Windows clang-query/AST，`win32_time_api` 无法覆盖，按零容忍要求判 FAIL，须由 Windows 主机 job 覆盖 |

`run_all.py` 没有 `--gate` 参数（默认即 gate 模式）；`--allow/--baseline/--skip/
--waiver/--exempt` 均被 argparse 拒绝（rc=2，已由负向自检验证）。

## 2. 门禁逐项状态（默认 gate 模式）

| # | 门禁 | 状态 | 违规/统计 |
|---|---|---|---|
| 1 | `platform_guard` | PASS | 违规 0 |
| 2 | `layer_guard` | PASS | 违规 0，悬空 0 |
| 3 | `api_guard` | **FAIL** | 违规 0，**未覆盖平台规则 1**（`win32_time_api`，Windows 专属） |
| 4 | `cpd_guard` | PASS | actionable 0，克隆组 783 |
| 5 | `module_guard` | PASS | violations 0 |
| 6 | `raw_guard` | PASS | violations 0 |
| 7 | `module_api_guard` | PASS | violations 0（固定必跑，已不再自动可选） |
| 8 | `config_check` | PASS | 不一致 0，检查项 1663（163 头） |
| 9 | `check_layout` | PASS | 违规 0 |

合计：**PASS 8 / FAIL 1；违规 0；未覆盖平台规则 1**。除 api_guard 的 Windows
平台覆盖项外，无任何额外 FAIL。

`api_guard` 失败原文摘要：

```text
平台：posix（规则 platforms 未覆盖即 FAIL）
规则数：8，命中总数：88，路径所有权内：88，违规：0，未覆盖平台规则：1
未覆盖平台规则（当前平台 AST 看不到，必须由对应平台 job 覆盖，本平台判 FAIL）：
  win32_time_api（platforms=['windows']）
小结：FAIL（违规 0，未覆盖平台规则 1）
```

## 3. 零 N/A / 固定必跑 / 缺项硬失败核对

- **无 N/A**：
  ```bash
  grep -n 'N/A' src/tools/guards/run_all.py \
      /home/wpx/桌面/r120-gate.log /home/wpx/桌面/r120-selftest.log
  # 无输出
  ```
  `run_all.py --selftest` 汇总为 `合计：PASS 9 / FAIL 0；运行器负向自检 7/7`，
  不再出现“某门禁无 `--selftest` 接口但整体 PASS”的 N/A 路径。
- **`module_api_guard` / `config_check` 固定必跑**：二者均在
  `REQUIRED_GATES` 中（固定门禁 9 项），gate 输出分别列为 `[7/9]`、`[8/9]`；
  不存在“自动发现未命中 -> 略过”路径。
- **缺脚本/缺工具硬失败**：`run_all.py --selftest` 的 7 项负向自检全部 PASS：
  `config_check 失败注入必须判 FAIL`、`缺门禁脚本必须判 FAIL`、
  `缺工具/环境失败必须判 FAIL`、`未覆盖平台即使退出 0 也必须 FAIL`、
  `退出 0 但无 PASS 证据必须 FAIL`、`config_check PASS 输出必须识别为 PASS`、
  `无 allow/baseline/skip 放行参数`。
- **无白名单/放行参数**：本复核未新增 allowlist/baseline/waiver；运行器不接受
  任何放行参数，未知参数 exit 2。

## 4. 结论

当前 main 的统一运行器行为符合 task-120 预期：

1. `run_all --selftest` 真实全绿（9/9 门禁 + 7/7 负向自检），无 N/A、无可选门禁；
2. gate 模式真实 FAIL 的唯一原因是 `api_guard` 的 `win32_time_api` **未覆盖平台**
   （本 POSIX 宿主无法执行 Windows AST 规则，必须由 Windows 主机 job 覆盖）；
3. 其余 8 项门禁均真实 PASS，违规 0；
4. 未发现需要修改运行器的缺陷，因此本任务只提交本证据文档，不改门禁代码。
