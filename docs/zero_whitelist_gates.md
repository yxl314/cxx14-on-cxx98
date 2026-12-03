# 零容忍门禁改造：拆除全部白名单与放行机制（基线 a7ef49c）

> **历史证据（非当前基线，不得作为豁免依据）**：本文是 `main = a7ef49c` 时点拆除白名单/放行机制的
> **历史改造记录**；文中 PASS 均为当时门禁 **selftest/工具自检**结果，只证明“放行分支已删除”，
> **不是库通过、测试通过或验收依据**。当前门禁真实状态以对当前 main 的实跑为准；违规清零前门禁应为 FAIL，
> 历史 PASS 或历史白名单条目不得作为放行依据。历史快照统一索引见 [历史文档索引](历史文档索引.md)。

> 范围：只改 `config/`、`src/tools/`、文档；**未改 `src/include`/`src/tests` 库代码；
> 未跑库测试/矩阵**。当前门禁**预期 FAIL**（真实违规尚未修复，这是正确状态）。

## 1. 删除的文件与机制

### 1.1 删除的配置文件（git 删除）
- `config/api_allowlist.json`
- `config/layer_allowlist.json`
- `config/cpd_allowlist.json`

### 1.2 删除的放行机制
| 工具 | 已删除的放行能力 | 现在行为 |
|---|---|---|
| `api_guard.py` | `--allowlist` 参数、加载/匹配白名单、`gate=false` 仅报告、`platform_limited` 跳过即 PASS、规则 `allowed` 白名单字段 | 所有规则一律硬失败；所有权改为 `owner_paths` **路径规则**（整目录子树，非 per-file）；平台限定规则当前平台未覆盖判 **FAIL（不得 PASS）** |
| `layer_guard.py` | `--allowlist`/`--list-allow`、`load_allowlist`、`partition` 白名单分配、`rules.forwarders`、`select_interface_allow` 转发/接口放行 | 所有 L8/L9 命中即违规；悬空 include 即 FAIL |
| `cpd_guard.py` | allowlist/基线加载与对账、`--allowlist`、`--baseline-out` 写放行文件、`new_actionable` 棘轮、stale 条目提示 | actionable 克隆**存在即 FAIL**；仅保留工具内代码分类的标准容器/arity 结构性排除（非可配置白名单） |
| `platform_guard.py` | `BASELINE_EXCEPTIONS`、`_allow`/`match_allow`/`partition`、`--list-allow`、allowlist JSON 字段 | 违例直接 FAIL；平台内部允许按路径 owner（backend/detect/select 分层）判定 |
| `check_layout.py` | `DETAIL_TEST_ALLOW` 测试文件白名单、`allow_fine`/`allow_detail` 分支 | 消费者只允许伞头/模块聚合头（`L6`），detail/fine include 一律 FAIL |
| `config/api_rules.json` | `gate` 字段（全部规则硬门禁）、`allowed` 白名单、`platform_limited` | 所有规则硬失败；`owner_paths` 表达所有权；Win32 规则 `platforms=["windows"]`，Linux 判未覆盖 FAIL |
| `config/layer_rules.json` | `select_interface_allow`、`forwarders` 放行表 | 只保留 deny 规则，无放行表 |
| `config/audit.toml`、`config/README.md`、`src/CMakeLists.txt` 注释、`docs/*` | allowlist/baseline/只减不增/预期重复登记等入口与失效引用 | 更新为“零白名单、违规硬失败”口径 |
| `docs/gates_after_p41.md`、`docs/底层穿透与重复造轮子收敛报告.md` | 历史白名单/PASS 数字 | 顶部标注“历史记录（白名单拆除后已失效）” |

## 2. 零放行自检（selftest，真实输出摘要）

| 工具 | selftest | 关键断言 |
|---|---|---|
| `api_guard.py --selftest` | **PASS 5/5** | 合成违规命中并 FAIL；`owner_paths` 内不误报；**平台未覆盖规则必须 FAIL**；白名单参数传入即报错 |
| `layer_guard.py --selftest` | **PASS 9/9** | 合成 include 树 3 处违规全检出并 FAIL；注释/字符串不误报；无转发层放行 |
| `cpd_guard.py --selftest` | **PASS 6/6** | 结构性分类 3 组排除；actionable 2 组直接 FAIL；无 allowlist/baseline 参数 |
| `platform_guard.py --selftest` | **PASS 10/10** | 合成五类违规全检出并 FAIL；detect/后端轴路径 owner 不误伤；无豁免表 |

对四个 guard 传入 `--allowlist` 均被 argparse 拒绝（退出 2），不存在隐藏参数。

## 3. 历史基线（a7ef49c）门禁实测结果：预期 FAIL（历史证据）

```text
api_guard --repo src      FAIL：违规 54（gthread_direct 52 + raw_builtin_abort 2）
                                + 未覆盖平台规则 1（win32_time_api，需 Windows job）  rc=1
layer_guard --repo src    FAIL：头文件 132，违规 9（L8_public_to_platform_internal 2、
                                L9_facade_to_backend 7），悬空 0                        rc=1
cpd_guard --repo src      FAIL：克隆组 785，actionable 10                                 rc=1
platform_guard --repo src PASS：6 项，FAIL 0 项                                            rc=0
check_layout --repo src   PASS：0 违规                                                     rc=0
check_test_includes       PASS：375 条 include / 18 个允许头 / 0 细粒度 detail             rc=0
```

结论：**api/layer/cpd 当前真实 FAIL**，不存在任何登记/豁免通道；这些违规必须通过
修改库代码/测试包含关系/消除重复实现来真正清零，禁止新增白名单文件或参数。

## 4. 已知边界（如实列出）

1. `src/include/cxx14/detail/platform/README.md` 仍有一行历史说明提到
   `BASELINE_EXCEPTIONS = ()`。按任务边界 **未修改 `src/include`**（属库头目录）；
   该行只是历史说明、不构成放行机制，建议后续随库文档清理。
2. `src/tools/probe_std_deps.py` 内的 `PLATFORM_ALLOWED`/`COMPAT_MACRO_ALLOW` 等是
   审计工具的**分析分类**（非门禁、无文件/参数放行），本次未改。
3. 历史报告中的 PASS 数字（platform_guard/layer_guard 等）已被顶部横幅标注失效；
   当前验收以本节真实 FAIL 数字为准。

## 5. 复现

```bash
python3 src/tools/api_guard.py --repo src;          echo rc=$?   # 1
python3 src/tools/layer_guard.py --repo src;        echo rc=$?   # 1
python3 src/tools/cpd_guard.py --repo src;          echo rc=$?   # 1
python3 src/tools/platform_guard.py --repo src;     echo rc=$?   # 0
python3 src/tools/check_layout.py --repo src;       echo rc=$?   # 0
python3 src/tools/check_test_includes.py --repo src; echo rc=$?  # 0
python3 src/tools/api_guard.py --selftest;   # PASS 5/5
python3 src/tools/layer_guard.py --selftest; # PASS 9/9
python3 src/tools/cpd_guard.py --selftest;   # PASS 6/6
python3 src/tools/platform_guard.py --selftest; # PASS 10/10
```
