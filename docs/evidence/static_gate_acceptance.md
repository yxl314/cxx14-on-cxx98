# 静态门禁最终验收（task-74）

基线：`main = edbc2b4`（Windows 主机 API 复验证据基于 `9b5e7e5`；此后仅合入 tools/msvc
计数同步与历史快照迁移，未改 `src/include` / 门禁脚本）。

## 结论

所有零容忍门禁在**其适用平台**上真实通过；POSIX 宿主唯一 FAIL 是
`api_guard` 的 Windows 专属 `win32_time_api` 规则“未覆盖”，该规则已在真实
Windows 主机执行并 `uncovered=[]`。没有 allowlist / baseline / waiver / skip
放行文件或参数；没有用“未验证/未执行”冒充 PASS。

## Linux/POSIX 本机

| 门禁 | 结果 |
| --- | --- |
| platform_guard | PASS，6 项，FAIL 0 |
| layer_guard | PASS，163 头，违规 0/悬空 0 |
| module_guard | PASS，violations=0，cross/platform/unowned detail=0 |
| raw_guard | PASS，violations=0 |
| cpd_guard | PASS，actionable 0（克隆组 783，全部非 actionable） |
| module_api_guard | PASS，violations=0（58 公开头） |
| config_check | PASS，1663 项检查、0 不一致 |
| check_layout | PASS |
| check_test_includes | PASS，0 条 detail include、0 个 detail 测试目录 |
| test_scope_matrix | PASS，18 模块，无 detail 测试/未分类目录 |
| run_all --selftest | PASS 9/9；运行器负向自检 7/7；无 N/A |
| run_all（默认 gate） | PASS 8 / FAIL 1：仅 `api_guard` 的 POSIX 未覆盖平台规则 1、违规 0 |

`run_negative_tests.py --list`：216 用例，problems=0。

## Windows 主机

- `run_api_guard_windows.ps1` 在 `ssh win11` 非交互原样运行：rc=0，
  `规则数 8 / 命中 0 / 违规 0 / 未覆盖平台规则 0`；JSON
  `platform=windows/status=PASS/violations=0/uncovered_platform_rules=[]`。
- 证据：`docs/evidence/api_guard_windows_host_main_9b5e7e5.md` 及
  `.stdout.log` / `.json` / `.env.log` / `.stderr.log`。
- Windows 构建侧：MSVC 4 个平台头（`msvc_atomic`、`os/win32` clock/gthread/
  wait_address）真实 cl 19.51 / clang-cl 编译 0 告警；`win32` 三头在 mingw
  C++98 `-pedantic -Wall -Wextra -Werror` 下告警清零。证据：
  `docs/evidence/msvc_atomic_windows_compile.md`、
  `docs/evidence/win32_cxx98_pedantic.md`。
- Windows 并发接入：93 公开测试分列 native 83 / win32-emulation 10；定向 13 目标
  全部 BUILD_OK、ctest 13/13 PASS；过滤矩阵 x64/x86 24/24 PASS，
  `public_matrix_pass` 只算 native 4，emulation 单列不计入。证据见
  `docs/evidence/final_matrix_preflight.md` 与 task-81 提交说明。

## 白名单/存量检查

- `git ls-files | grep -Ei 'allowlist|waiver|exempt|(^|/)baseline(/|\.|$)'` → 0 命中；
- 历史 MSVC 78/80 快照已从 `tools/msvc/` 移到
  `docs/evidence/msvc_historical_snapshots/`，明确为非当前基线、不参与门禁；
- 门禁未知放行参数（allow/baseline/skip/waiver/exempt）均 rc=2；
- `probe_std_deps` 仅作为诊断：S10/S11b 在本 POSIX 宿主因缺 libc++/mingw
  环境按未验证=FAIL 处理，未参与上面门禁 PASS 判定；Windows MSVC x64 已单独验证。

## 未包含

- 全设备 92+2 矩阵（task-26/60-66）：尚未执行；本任务只做静态门禁验收；
- 完整 MSVC 86 用例矩阵：未跑，只有 task-81 的定向过滤矩阵；
- `probe_std_deps` S10/S11b 的全自动平台探测：未纳入本静态门禁 PASS 口径。

## 判定

静态门禁验收通过：可进入 task-26 全设备矩阵阶段。矩阵结果不得引用本文件的
静态结论冒充运行测试通过。
