# cxx14_on_cxx98 版本策略（VERSIONING）

> 本文件是**版本号规则、发布流程与兼容承诺边界**的唯一规范，取代 2026-12-07
> 标准模块化重构时随旧布局删除的历史版本策略页（旧 docs 目录；其末版见提交
> `b8273e4`，历史内容用 git 历史检索，不再作为现行文档入口）。
>
> 版本号单一事实源：`include/cxx14/version.hpp`。任何其他文件（README、CMake、
> 源码、测试）都不得硬编码版本号。

## 1. 版本号单一事实源

| 位置 | 作用 |
|---|---|
| `include/cxx14/version.hpp` | **唯一写入点**：`CXX14_VERSION_MAJOR/MINOR/PATCH` + `CXX14_VERSION_STRING`，并派生 `CXX14_VERSION`（编码整数）与 `CXX14_VERSION_ATLEAST()` |
| 顶层 `CMakeLists.txt` | configure 期用 `file(STRINGS ...)` 从 `version.hpp` 抽取三元组 → `cxx14-config-version.cmake`、安装包版本、`message(STATUS)` |
| `src/libs.cpp` | 运行期串 `cxx14::smart_ptr_module_version()` 由 `CXX14_VERSION_STRING` **字面量拼接**（原独立硬编码版本号已移除） |
| `CHANGELOG.md` | 人类可读的变更记录；发布时把 `Unreleased` 落到版本段 |
| `tests/unit/cxx14/version_macros_test.cpp`、`umbrella_version_test.cpp` | 编译期合同 + 运行期断言，锁定「三元组 == 字符串 == 运行期串」 |

规则：

1. 发版只改 `version.hpp` 的三元组和 `CXX14_VERSION_STRING`（两者必须同时改，
   由编译期合同测试兜底），再同步 `CHANGELOG.md`。
2. 禁止新增第二处版本号：`grep -rn 'CXX14_VERSION_STRING'` 之外的硬编码
   `"x.y.z"` 视为缺陷；门禁 `config_check` 与 `version_macros_test` 负责拦截漂移。
3. `find_package(cxx14 <版本> CONFIG)` 的版本由 configure 生成，不得手写。

## 2. 编号规则（SemVer 2.0.0 的项目定制）

采用 `vMAJOR.MINOR.PATCH`：

| 段 | 含义 | 递增条件 |
|---|---|---|
| **MAJOR** | **既有交付轮次**（v7 = 第三轮全量审计收尾，v8 = 第四轮 Bug 狩猎修复） | 开启新一轮交付（新的缺陷狩猎/专项审计轮次）。**不等于**破坏性变更：8.x 内承诺见 §4；跨 MAJOR 不承诺源码兼容，升级按 CHANGELOG 执行 |
| **MINOR** | **阶段性任务版本** | 完成一个可验证的阶段任务（一组修复 / 一组审计结论 / 一次验收 / 一次结构重构），且该阶段全部验证通过 |
| **PATCH** | 阶段内小修 | 文档、版本策略、测试资产、门禁脚本等**不改变库/测试语义**的收尾（如 v7.7.1） |

边界原则：

- 每个版本对应「**完成并验证过的一个阶段**」；未验证的中间提交不单独发版本。
- 同一修复分支的多条提交合并为一个阶段版本，不按提交碎发。
- 历史验收 tag（`acceptance-20261204-*`、`r2-final-20261207`）是语义化版本之前的
  前身证据，**保留不动**，不作为 SemVer 版本号使用。

## 3. tag 纪律

1. **格式**：`v<MAJOR>.<MINOR>.<PATCH>`（例 `v8.1.0`），与 `version.hpp` 严格一致。
2. **必须 annotated**（`git tag -a`），禁止 lightweight tag；tag message 必含：
   **阶段内容 + 验证依据（ctest 计数 / 平台矩阵 / 门禁结果）+ 上一版本 tag**。
3. **谁打 tag**：只由 release manager（当前为 lead）在发布检查清单（§5）全部
   通过后创建；**功能分支/修复分支不得自行打 tag**，也不得移动或删除已有 tag。
4. **tag ↔ main**：tag 指向的提交必须已经合入 main；推送后用
   `git ls-remote` 核验「远端 main sha == tag 解引用 sha」。
5. **禁止** force push、改写历史、移动 tag。远端拒绝（权限/非快进/环境故障）时
   停止并报告，不硬来。
6. 远端说明：上游为 `origin git@github.com:yxl314/cxx14-on-cxx98.git`；历史上
   honor 仓库位于 f2fs 上，含新对象的 `git push` 会被 `unpack-objects` 拒绝
   （"bad pack"），v7 曾改用「pack+idx + `git update-ref` 逐版本 fast-forward」
   等价流程。任何推送前先确认远端可写与 sha 一致。
7. 当前状态：本仓库本地仅有历史 tag `r2-final-20261207`；v7.*/v8.0.0 的版本号
   记录见历史版本策略页（git 历史）与 honor 仓库合并日志；**v8.1.0 tag 待
   release manager 按 §5 统一创建**，任何 agent/分支不得提前打。

## 4. 兼容承诺边界

> 总原则：**公开面稳定、内部面不承诺**。CMake 包使用 `SameMajorVersion`
> （8.x 内 API/源码兼容；ABI 不承诺），与本节的承诺边界一致。

### 4.1 承诺稳定（8.x 内有效）

| 面 | 承诺 |
|---|---|
| 伞头 `<cxx14/cxx14.hpp>` | 包含即获得全部 17 个公开模块与编译期版本宏，任意顺序可用 |
| 模块聚合头 `<cxx14/<module>/<module>.hpp>`（17 个） | 单头自足、任意顺序；名称与聚合语义稳定 |
| 公开类型/函数签名与语义 | 契约（`docs/test-contract/`、`docs/cxx14兼容说明.md`）标 A/B 的公开面签名与语义稳定；B 类只在已声明的边界内承诺 |
| 编译期版本宏 | `CXX14_VERSION_MAJOR/MINOR/PATCH`、`CXX14_VERSION`、`CXX14_VERSION_STRING`、`CXX14_VERSION_ENCODE`、`CXX14_VERSION_ATLEAST` 的名称、编码规则（`major*10000+minor*100+patch`）与 `#if` 可用性稳定 |
| CMake 包面 | `find_package(cxx14 8.x CONFIG)`；导入目标 `cxx14::cxx14`、17 个 `cxx14::<module>`；兼容别名 `cxx14::smart_ptr`；`SameMajorVersion` |
| 工具链下限 | C++98 编译器 + CMake 2.8.12+；零第三方依赖（仅标准库 + 编译器内建） |
| 历史已验收行为 | 负向测试固化的「不提供」面（C/D 类）与既有回归用例的语义继续成立 |

### 4.2 明确不承诺（兼容承诺的豁免面）

| 面 | 说明 |
|---|---|
| `detail/` 全部内部实现 | 含 `detail/platform/support/*`（`ext_shim.hpp` 必须与 `ext_shim_end.hpp` 成对）等；名称、签名、目录布局随时可变 |
| **细头**（非聚合头，如 `<cxx14/container/vector.hpp>`） | 内部实现切片；不承诺名称/签名/包含顺序稳定性（`check_layout.py` L6 已禁止消费者包含） |
| 实现细节 | 模板实例化布局、SBO 策略、锁池/哈希实现、编译期展开方式；除契约负向固化的行为外不承诺 |
| 诊断与错误文本 | 异常 `what()` 文本、编译诊断措辞、`errno` 细节（仅承诺契约负向用例要求的「必须失败/必须不存在」） |
| **ABI** | 库为 header-only + 静态版本 TU；跨编译器、编译器版本、标准库版本、构建选项/标准（`-std=`）**不承诺二进制兼容**，实现可随时重新发码 |
| 平台差异 | MSVC（需 `/utf-8`、`/EHsc`、`/std:` 说明）、CMake 2.8.12 老版本（无 imported targets/生成器表达式，`find_package` 明确报错）、CentOS6 g++4.4.7 等老环境：按 `docs/平台能力矩阵.md` 声明，不承诺与现代 Linux g++ 逐项一致 |
| 契约标 **B** 的边界 | 「有边界实现」的边界之外不承诺补齐（如 C++98 无 `decltype` 的 async 边界） |
| 契约标 **C/D** 的面 | 不提供；不承诺未来提供假实现（P6 红线） |
| 性能/复杂度 | 除非契约单独写明，不承诺与 libstdc++ C++14 实现同性能 |
| 文档/门禁计数 | 测试数、覆盖率例外条数、矩阵组数、报告文档随版本变化，不作为兼容面 |
| 历史报告文件 | `reports/` 等历史证据已归档删除，以 git 历史为准 |

### 4.3 弃用与移除流程

1. 公开面弃用：先在 `CHANGELOG.md` 的 **Deprecated** 段与头注释标注，至少保留
   一个 MINOR 周期；
2. 移除只允许发生在下一个 MAJOR（或按契约明确裁决）；
3. 不得静默删除/改名公开 API；内部面（§4.2）不受此流程约束。

### 4.4 与 `SameMajorVersion` 的对应

- 8.x 内：源码级（API/语义）兼容；ABI 不承诺（见 §4.2）。
- 9.0.0 起：视为新交付轮次，升级前按 `CHANGELOG.md` 的 Breaking 段评估。
- CMake 包版本检查使用 `SameMajorVersion` 语义（**不是** `AnyNewerVersion`）；
  跨 MAJOR 的版本要求会被 CMake 拒绝，需显式升级并评估 CHANGELOG。

## 5. 发布检查清单（打 tag 前必须全部通过）

| # | 检查项 | 证据 |
|---|---|---|
| 1 | 版本单一事实源：`version.hpp` 三元组/字符串一致；无其他硬编码版本；无对已删历史版本策略页的悬空引用 | 编译期合同测试 + grep 输出 |
| 2 | 全量构建 + `ctest -j2` 全绿（当前 **335/335**） | ctest 摘要 |
| 3 | 门禁 `python3 tools/guards/run_all.py --repo .` 全 PASS；各 guard `--selftest` PASS | 门禁完整输出 |
| 4 | `cmake --install` 到临时 prefix + 独立 `find_package(cxx14)` 消费者编译/运行 PASS（`cxx14::cxx14` + 17 模块目标） | 消费者日志 |
| 5 | 工具链矩阵抽验：CMake 2.8.12 / 3.5 / 3.12 / 3.13 / 4.x；g++ 4.4.7 / 5.4 / 11 / 15；clang++（按发布范围） | 矩阵结果 |
| 6 | `CHANGELOG.md` 已更新：`Unreleased` → `vX.Y.Z` + 日期，条目按 Keep a Changelog 分类 | CHANGELOG diff |
| 7 | 文档一致性：README、`docs/` 中版本引用/平台矩阵/兼容说明与实际一致 | diff/抽查 |
| 8 | 打 annotated tag `vX.Y.Z`，message 含阶段内容 + 验证依据 + 上一版本 | `git tag -n99` |
| 9 | 推送 main（fast-forward）并用 `git ls-remote` 核验远端 sha；失败即停并报告 | ls-remote 输出 |
| 10 | 发布后：`CHANGELOG.md` 顶部新开 `Unreleased` 段 | CHANGELOG |

## 6. 发版操作步骤（bump 流程）

1. 修改 `include/cxx14/version.hpp`：`MAJOR/MINOR/PATCH` + `CXX14_VERSION_STRING`。
2. 更新 `CHANGELOG.md`：把 `Unreleased` 条目移到 `## [X.Y.Z] - YYYY-MM-DD`。
3. 核对文档中的版本示例（如 README 的 `find_package(cxx14 8.1 CONFIG REQUIRED)`）。
4. 重新 configure，确认 `message(STATUS)` 与生成的 `cxx14-config-version.cmake`
   为新的 `X.Y.Z`。
5. 按 §5 清单逐项验证并留存证据。
6. release manager 创建 annotated tag 并核验远端。

## 7. 当前版本记录

| 版本 | 日期 | 内容 | 验证依据 |
|---|---|---|---|
| **v8.1.0**（未发布，tag 待打） | 2026-12-07 | 结构重构（标准模块化布局）+ v8.1 吸收项 + 修复包 | 见 `CHANGELOG.md` [Unreleased] 与本次工作树验证证据 |
| **v8.0.0** | 2026-12-04 | 第四轮 Bug 狩猎 15 条 A 类修复 | 本地 Release ctest 308/308；覆盖率 17/17 line/branch 100%；58 头 × 三编译器 PASS |
| **v7.7.1** | 2026-12-04 | 测试资产补丁（不改库） | 六机 B 类 3 条修正 |
| **v7.7.0** | 2026-12-04（@ `8eb4b7d`） | 第三轮正式验收 | 六机 6/6；覆盖率 17/17；本地 ctest 299/299 |

完整历史见 `CHANGELOG.md`、`git log` 与历史版本策略页（git 历史，已删除）。
