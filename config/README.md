# config/ —— cxx-tools 配置

本目录存放 cxx-tools 工具链在本仓库的配置。cxx-tools 已 pip 安装（入口在
`~/.local/bin`，自带 venv，无需任何 PYTHONPATH 设置）；以下命令一律在
**仓库根**执行。

| 文件 | 消费工具 | 作用 |
|---|---|---|
| `audit.toml` | `cxx-audit` | 兼容性/静态/动态审计（compat、tidy、cpd、asan、ubsan、debug 及 ctest 复跑） |
| `ci.toml` | `cxx-ci` | clean→configure→build→test 流水线（ctest 口径），附带导出编译数据库 |
| `standardize.toml` | `cxx-standardize` | clang-format 排版 + clang-tidy 命名检查（保守口径） |
| `clang-format` | （由 standardize/audit 引用） | libstdc++/GNU 风格排版规则 |
| `clang-tidy` | （由 standardize/audit 引用） | 命名/风格 tidy 规则（只报告，不自动改名） |

## 运行方式

```console
$ cxx-ci -c config/ci.toml --check-config          # 只校验配置与工具可用性
$ cxx-ci -c config/ci.toml                         # 完整流水线（ctest 全套）
$ cxx-audit -c config/audit.toml all               # 全部审计项
$ cxx-audit -c config/audit.toml compat tidy cpd   # 指定子集
$ cxx-standardize -c config/standardize.toml --check        # 提交前自查（有差异退出 1）
$ cxx-standardize -c config/standardize.toml                # 生成 diff + 暂存
$ cxx-standardize -c config/standardize.toml --apply        # 应用 clang-format
```

要点（详见各 TOML 头部注释）：

- `cxx-ci` 会在 `build/ci/` 导出 `compile_commands.json`，`cxx-standardize`
  优先复用它（缺失时在 `build/standardize/` 现场生成），所以建议先跑 ci；
- `cxx-audit` 的 tidy 只报告不判分（移植代码风格噪声不进门禁），cpd 的
  结构性克隆判 FAIL；ASan/UBSan 在本机因 `/etc/ld.so.preload` 注入关闭了
  泄漏检测（干净 CI 环境删除 `[test].env` 中该行即可恢复）；
- 所有报告落在 `reports/`（audit）与 `ci-logs/`（ci），均不入库。

## 与门禁系统的集成

本仓库的门禁（`tools/*.py`，见 `tools/README.md`）有两条接入路径，可并用：

**① CTest 路径（现有、全量）**：`tests/CMakeLists.txt` 把各 gate 注册为
CTest 用例，`cxx-ci` 的 test 阶段跑 ctest 时自然全部执行；环境不具备的
检查用 `tools/gate_skip.py` 显式 SKIP（退出 77 = CTest SKIP 语义）。

**② cxx-ci 扩展流程（`[gate]` / `[hooks]`）**：cxx-ci 的流水线在
clean/configure/build/test 之外支持前置门禁与后置钩子：

- `[gate]`：构建**之前**按序执行项目脚本（argv 数组、不经 shell、cwd =
  项目根）；**所有命令都会跑完再汇总**，但任一非零退出即不再进入流水线。
  适合放轻量、纯源码树的快速检查：

  ```toml
  [gate]
  timeout_sec = 600                       # 默认 300s/条
  commands = [
    ["python3", "tools/layer_guard.py",        "--repo", ".", "--gate"],
    ["python3", "tools/platform_guard.py",     "--repo", ".", "--gate"],
    ["python3", "tools/check_layout.py",       "--repo", "."],
    ["python3", "tools/check_test_includes.py","--repo", "."],
    ["python3", "tools/check_contract_refs.py","--repo", "."],
  ]
  ```

  日志逐条写入 `ci-logs/gate/gate-NN`；子进程可见注入的
  `CXX_CI_ROOT` / `CXX_CI_BUILD_DIR` / `CXX_CI_LOG_DIR` / `CXX_CI_JOBS` /
  `CXX_CI_GATE_INDEX` / `CXX_CI_GATE_TOTAL` 环境变量。
  注意：`[gate]` 阶段**任何非零退出都算失败**（没有 77=SKIP 特判），
  会显式 SKIP 的 `gate_skip.py` 不要放这里，留给 CTest 路径。

- `[hooks].post`：流水线结束后执行一条钩子命令（无论成败都会跑），钩子内
  可读 `CXX_CI_RESULT`（success/failure）与 `CXX_CI_EXIT_CODE` 做汇总、
  归档或上传：

  ```toml
  [hooks]
  post = ["python3", "tools/gate_skip.py", "--reason", "collect", "--gate", "ci"]
  ```

重型门禁（`probe_std_deps`、`conformance_guard`、`fake_green_guard`、
`install_export_guard`、`coverage_report` 等需要编译/链接/构建目录的）留在
CTest 路径跑——它们在构建目录里有完整上下文，也能被 ctest 按用例计时与
标注标签；`[gate]` 只放秒级的静态检查，保持「先快速失败、再昂贵构建」。
