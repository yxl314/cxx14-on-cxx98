# 移植验证协议（porting verification）

> 状态：**现行口径**（纯 C++98 单一标准改造完成后生效）。
> 适用范围：把第三方真实项目移植到本库（`cxx14_on_cxx98`）时的**有效性判定**、
> 证据要求与门禁检查；以及历史移植材料的作废声明。
> 相关门禁：`tools/guards/port_branch_guard.py`（库头零标准分支 + 消费方标准记录）、
> `tools/platform_guard.py` R6（平台规则内的语言标准分支检查）。

## 0. 结论摘要

| 项 | 现行口径 |
|---|---|
| 消费方编译标准 | **项目自身标准**（C++11/14/17 均可；不要求 `-std=c++98`） |
| 库头实现标准 | **纯 C++98（单一标准，零标准分支）** |
| 有效性核心 | `include/` 内 `CXX14_LANG_VERSION`/`__cplusplus`/`_MSVC_LANG` 的**分支 = 0**；任何 `-std` 下执行的都是同一份 C++98 实现 |
| 辅助证据 | 多标准构建一致 + 告警/测试数字 + patch 重放一致 + 报告记录消费方标准 |
| 强制门禁 | `python3 tools/guards/port_branch_guard.py --repo . --gate` → `SUMMARY violations=0` |
| 旧材料 | 纯 C++98 改造前的移植报告/patch/canary 结果**全部作废**，不得作为验收证据 |

## 1. 假绿根因与纠正

**旧移植的“假绿”根因不是消费方用了 `-std=c++14`。** 当时库头存在 C++11+
“消费方言”分支（`#if CXX14_LANG_VERSION >= 201103L`、`__cplusplus`、
`_MSVC_LANG` 等）：消费方以 C++14 编译时，库头走的是**宿主 std 语义分支**，
测到的是 `std::`（宿主标准库）而不是本库的 C++98 实现。因此旧报告里的
“1356/1356 / 45/45 PASS”不能证明本库替换有效。

纯 C++98 改造（task-80..87）完成后：

- `include/` 已删除全部按语言标准切换实现的分支，只有 C++98 实现；
- 消费方**继续使用项目自身标准**编译（现代 API 无需降级），但任何 `-std` 下
  执行的都是本库真实的 C++98 代码，这才构成有效的替换验证；
- `C++98 语义边界`（B 类）见 §3.5：不会因为消费方用 C++14/17 就获得 C++11+
  精确语义（右值引用/变参/`constexpr` 等仍不参与实现）。

## 2. 消费方标准口径

- **允许**：消费方按项目自身标准编译 —— `-std=c++11`、`-std=c++14`、
  `-std=c++17`（项目若支持 C++20 也可，见 §3.5 的 C++17+ 弃用告警说明）。
- **不要求**：不要求消费方降到 `-std=c++98`，也不应为了“证明纯 C++98”而改造
  消费方源码；本库头是纯 C++98 代码，新标准编译器只是“用新标准编译旧代码”。
- **必须记录**：每份移植报告与构建日志必须显式记录消费方实际使用的
  `-std=c++XX`；不得用“编译器默认标准”隐式构建后声称验证（假绿形态之一）。
- 参考口径（P2/P3 重放时沿用项目自身标准）：

  | 项目 | 项目自身标准 | 替换方式 |
  |---|---|---|
  | cpp-sort | `-std=c++14` | 本库头以 `-isystem` 注入，替换 `std::` 设施 |
  | moodycamel::ConcurrentQueue | `-std=c++11` / `-std=c++14` | 同上（`-std=c++11` 为项目最低档） |
  | range-v3 | `-std=c++14`（项目支持更高档） | 同上 |

## 3. 有效性判据（四条，缺一无效）

### 3.1 V1：库头零标准分支（硬性前提）

```bash
python3 tools/guards/port_branch_guard.py --repo . --gate
# 期望：SUMMARY violations=0 headers=181，GATE PASS
```

- 扫描 `include/**` 头文件（`.hpp/.h/.tcc/.inc/.inl/.ipp` 等）：任何预处理
  上下文（`#if/#ifdef/#ifndef/#elif/#define/#undef`）或普通代码中出现
  `CXX14_LANG_VERSION`/`__cplusplus`/`_MSVC_LANG` → 违规。
- 注释、字符串/字符字面量中的说明性提及不参与（允许文档写“禁止这些宏”）。
- 该门禁无 allow/baseline/skip/waiver 参数；唯一合法状态是 `violations=0`。

### 3.2 V2：多标准构建一致（同一份 C++98 实现）

同一消费方、同一移植 patch，在**至少两个** `-std` 档（如 `c++11` 与 `c++14`，
或 `c++14` 与 `c++17`）下：

- 构建通过的对象/目标集合一致（允许项目自身条件编译造成的已知差异，需登记）；
- 测试通过数与失败数一致；
- 行为/探针分类一致（同一接口在多个标准下结果相同，因为库头没有标准分支）。

若两个标准下结果不一致，必须先证明差异来自**消费方项目自身**（而非本库头
分支），否则判无效。

### 3.3 V3：告警与测试证据

- 本库头注入后**新增告警 = 0**（消费方自身测试代码的既有告警需与基线同数量，
  逐文件/逐数量登记）；
- 测试计数（configure/build 对象数、ctest passed/failed/skipped）写入日志并
  汇总到报告；
- 证据文件：`logs/` 或 `evidence/` 下保留构建/测试原始日志（不得只留结论）。

### 3.4 V4：patch 重放与探针

- 移植 patch 必须能从基线**逐字节重放**（`patch -p1` 后与移植副本一致；
  记录 patch 文件、行数、哈希）；
- 最小复现探针分类（A 类 PASS / B·C 类按预期 COMPILE-FAIL）与预期表**0 偏差**；
- 基线 pin（tag/commit）与库快照 commit 必须记录，可复查。

### 3.5 C++98 语义边界（B 类）

本库只承诺 C++98 语义。消费方以 C++11/14/17 编译时：

- 不获得基于 C++11 的精确语义：右值引用/移动语义（以持有式载体降级为拷贝）、
  变参模板、`constexpr`、`nullptr_t` 的类型身份等不参与实现；
- C++11 独有类型（`char16_t/char32_t` 等）的 `std` 精确 traits 差异属 B 类，
  按 `docs/test-contract/` 与 `docs/cxx14兼容说明.md` §5/§7 登记；
- C++17 起 `std::uncaught_exception` 被弃用（C++20 移除）：库内固定使用 C++98
  入口，消费方 `-Werror=deprecated-declarations` 会看到弃用告警——属**消费侧
  标准库弃用**（B 类），不是库缺陷。CI 对 C++17 只做“可编译/可运行”验证，
  `-Werror` 严格档只覆盖 C++98/11/14。

## 4. 报告模板（reports/<项目>.md）

每份移植报告**必须**含以下两行（缺一判无效，见门禁 `--port-dir`）：

```text
- 消费方标准 = -std=c++14
- 库头分支 grep = 0
```

完整模板（P1 阶段落在移植工作区 `port-cxx98/report-template.md`，不入库）：

```text
# <项目名> 移植验证报告（现状）

- 项目：<name> <version>（基线 pin `<tag>` @ `<commit>`）
- 消费方标准 = -std=c++XX          <- 必填：项目自身标准（11/14/17/20）
- 库头分支 grep = 0                <- 必填：port_branch_guard violations=0
- 权威库：cxx14-on-cxx98 <commit>；include/ 快照路径与哈希
- 编译器：g++ / clang++ 版本；构建类型
- patch：文件数、增删行、重放方式与校验

## 0. 结论
## 1. 消费方标准与多标准一致（V2）
## 2. 告警与测试证据（V3）
## 3. patch 重放与探针（V4）
## 4. C++98 语义边界（B 类）
## 5. 残留风险与后续项
```

## 5. 门禁 `port_branch_guard`

```bash
# 主仓库/CI 门禁（run_all 自动纳入）：库头零标准分支
python3 tools/guards/port_branch_guard.py --repo . --gate

# 移植证据检查（P2/P3 报告完成后，在移植工作区执行）：
python3 tools/guards/port_branch_guard.py --repo . --port-dir /path/to/port-cxx98
# 检查 report 的「消费方标准」「库头分支 grep = 0」两行 + 日志内 -std=c++XX 记录

# 自检（合成正例/反例；必须 PASS）
python3 tools/guards/port_branch_guard.py --selftest
```

- 退出码：0 = 无违规；1 = 违规；2 = 用法/环境错误（不是通过）。
- 与 `platform_guard.py` R6 的分工：R6 在平台规则表内禁止 `#if` 系列语言版本
  分支；本门禁额外覆盖 `#define`/`#undef` 与普通代码中的标准宏使用，并负责
  “消费方标准被记录”的移植证据检查。
- 违规只能通过删除库头分支或补齐真实证据消除（无放行机制）。

## 6. 旧移植材料作废声明

以下材料产生于**库头仍有 C++11+ 消费方言分支**的版本（旧权威快照例如
`f850d7d`，其 `include/` 中 `CXX14_LANG_VERSION` 分支真实存在），其“PASS”
测到的是宿主 std 分支，**全部作废**：

| 类别 | 材料 | 作废理由 |
|---|---|---|
| 旧移植报告 | cpp-sort / ConcurrentQueue / range-v3 旧“现状式报告” | 消费方 `-std=c++11/14` 时库头走宿主 std 分支 |
| 旧移植 patch | 旧 `patches/<项目>/0001-*.patch` 及其重放记录 | 基于有分支的库快照生成，重放一致性不代表 C++98 实现 |
| 旧 canary 结果 | `_canary-run*`（HEAD `a411c46` 等旧版本）的 PASS 汇总 | 同一根因；旧 canary 的“PASS”无效 |
| 旧复现/探针 | `_vb/cq-recheck-*` 等旧库上的复核结果 | 同一根因；不得作为验收证据 |

作废材料归档在**仓库外**维护者工作区（不做删除，便于追溯）；重新验收必须按
本协议在纯 C++98 库上重做（P2/P3），报告使用 §4 模板。

## 7. 验收命令（复制即用）

```bash
# 1) 库头零标准分支（硬性前提）
python3 tools/guards/port_branch_guard.py --repo . --gate

# 2) 门禁自检
python3 tools/guards/port_branch_guard.py --selftest

# 3) 门禁总入口（自动纳入 port_branch_guard）
python3 tools/guards/run_all.py --repo .

# 4) 移植证据（P2/P3 工作区）
python3 tools/guards/port_branch_guard.py --repo . --port-dir /path/to/port-cxx98
```

## 8. 维护

- 本协议与 `tools/guards/port_branch_guard.py` 同步演进；门禁行为变化必须
  同时更新本文档的判据与命令。
- 若未来重新引入任何“按语言标准切换实现”的库头分支，本协议自动失效，
  且 `port_branch_guard` 与 `platform_guard` R6 会同时 FAIL。
