# cxx14_on_cxx98 1.0.1 版本计划

> 状态：**1.0.1 已发布**（tag `1.0.1` = `3ac7568e`）；本文件保留为 1.0.1 范围与验收记录。
> 基线：1.0.0 = `583bc76c`
> 目标：补测 ARM64、稳定门禁，发布 **1.0.1** 补丁版本。
> 范围：1.0.1 仅包含 **ARM64 实机补测、门禁稳定、发布工程**。
> 原则：**补丁版本不破坏公开 API/ABI、不新增模块、不改变 C++98 语义承诺**；只修缺陷、补证据、收口门禁。
> 说明：**API 遗漏审计、API 超出审计、A/B/C/D 判定复核属于大版本计划，预计 1.1.0 完成（见 §9）**。

---

## 1. 目标与范围

### 1.1 必须完成（Must）
1. **ARM64 实机补测**：ARM64 Linux（GCC/Clang）+ Apple Silicon（AppleClang），严格档全绿；Windows ARM64 作为可选（见 §2.1）。
2. **门禁稳定**：现有 API 清单门禁、覆盖率门禁、默认/INFRA 全绿；修复已知口径差异与 flake。
3. **发布工程**：版本宏/README/发布说明/源码包/tag `1.0.1`。

### 1.2 应当完成（Should）
- ARM64 上 ASan/UBSan 验证；
- 示例项目（cpp-sort / ConcurrentQueue / range-v3）ARM64 编译+冒烟；
- 修复文档中的过期计数（旧文档 161/248、当前 170/249 等）；
- API 门禁 `--selftest`、可选依赖 SKIP 语义、报告可复算（保持 1.0.0 口径，不扩展审计范围）；
- 覆盖率门禁连续 5 次稳定通过。

### 1.3 非目标（Out of Scope）
- 不新增模块、不承诺 C++11/14 语言特性、不提供 C++17 接口；
- 不改变现有 B 类边界（除非审计证明可升级为 A）；
- 不重写历史（`docs/githistory` 不在 git 历史；1.0.1 为普通线性提交）；
- 不把门禁依赖引入最终消费者（header-only 不受影响）；
- **API 遗漏/超出审计、A/B/C/D 判定复核**：属于 **1.1.0** 大版本计划（见 §9），1.0.1 不做。

---

## 2. 工作包

### WP1 ARM64 补测（P1）
#### 2.1 机器与配置
| 机器 | 编译器 | 配置 | 说明 |
|---|---|---|---|
| ARM64 Linux（物理机/云） | GCC（≥11）、Clang（≥14） | Debug、O2 × 64 位 = 4 配置 | 必须实机，禁止 QEMU 作为并发/原子/时序结论 |
| Apple Silicon（macOS arm64） | AppleClang | Debug、O2 = 2 配置 | 验证 libc++abi `exception_ptr`/`nested_exception` |
| Windows ARM64（可选，P2） | MSVC ARM64 | Debug、O2 = 2 配置 | 无机器可延后，需在计划中标注“未验证” |
| 32 位 ARM | — | 不做 | 已有 i386 覆盖，收益低 |

每配置预期：默认 ctest **237/237**、INFRA **249/249**、`tests/cxx14` **9/9**、负向 **248/248**、0 告警/错误；`ctest -j3`，时序用例 `ctest -j1 -L cxx14_timing` 复验。

#### 2.2 重点风险面（必须实测）
- `char` 默认无符号（ARM ABI）对 `is_signed<char>`、`make_signed/unsigned`、数值提升、`atomic_char` 的影响；
- `long double`（AArch64 Linux 128 位）与 `max_align_t`/`aligned_storage`/`aligned_union` 对齐断言；
- 64 位原子 lock-free 能力、`ATOMIC_*_LOCK_FREE`、指针原子；
- `exception_ptr` 的 Itanium ABI（Linux ARM64）与 libc++abi（Apple Silicon）路径；
- `CXX14_ARCH_ARM/ARM64`、`CXX14_PLATFORM_*` 宏与 `platform_guard` 实机证据；
- pthread/单调时钟/`hardware_concurrency` 行为；时序用例仅作标签复验，不比较绝对耗时。

#### 2.3 交付
- `strict-arm64-linux.md`、`strict-apple-silicon.md` 报告（逐配置表、失败原文、SHA/manifest、std14/timing 计数）；
- 若发现可修缺陷：补回归测试（`tests/regression/`）并合入；
- 若属 B/C 边界：登记到对应契约 + 兼容说明，**不静默豁免**。

### WP2 门禁稳定（P1）
1. **覆盖率门禁口径修复**：全库 `concurrency` 272/277 vs 单模块 267/267 差异（当前已知），定位 `coverage_report.py` 全库聚合/例外加载路径，连续 5 次 `--gate` 稳定 PASS；
2. **时序 flake 治理**：`cxx14_timing` 用例在 ARM64/高负载下的丢唤醒复核（确定性握手已有），CI 用 `-j1 -L cxx14_timing` 兜底；
3. **文档计数同步**：默认 237（unit170/int17/reg41/std9）、INFRA 249（+12 gates）、负向 248、centos6 228；旧文档计数（161/248）同步修正；
4. **API 清单门禁稳定性**：保持 1.0.0 口径全绿；只修 `--selftest`、可选依赖 SKIP 语义、报告可复算等可靠性问题。

> 成员/宏/签名级 API 审计与 `--strict-extra` 扩展审计**不在 1.0.1 范围**，见 §9（1.1.0）。

### WP3 发布工程（P0）
1. 版本宏：`include/cxx14/version.hpp` → `1.0.1`（`CXX14_VERSION_*`/字符串/`ATLEAST` 回归）；
2. `CHANGELOG.md` 增加 1.0.1 条目（修复/ARM64 矩阵/门禁）；
3. README 徽章与文档索引更新；
4. 发布说明（`CHANGELOG.md` 的 1.0.1 条目）+ 源码包 `cxx14-on-cxx98-1.0.1.tar.gz` + `SHA256SUMS`；
5. 打 tag `1.0.1`（附注标签），GitHub Release（需 token；无认证时提供发布脚本/产物）；
6. `docs/githistory` 计划本地更新到 1.0.1 基线（该目录不入 git 历史）。

---

## 3. 验收矩阵

### 3.1 平台/配置
| 平台 | 编译器 | 配置 | 预期 ctest |
|---|---|---|---|
| Windows 11 | GCC/Clang/MSVC | Debug/O1/O2/O3 × 64/32（24） | 237 |
| Ubuntu 26.04 | GCC/Clang | 16 | 237 |
| Ubuntu 16.04 | GCC 5.4 / Clang 3.8 | 16 | 237 |
| CentOS 6.10 | GCC 4.4 / Clang 3.4 | 16（std14 禁用） | **228** |
| macOS 15 Intel | AppleClang/brew GCC | 8 | 237 |
| **ARM64 Linux** | **GCC/Clang** | **Debug/O2 ×64（4）** | **237** |
| **Apple Silicon** | **AppleClang** | **Debug/O2（2）** | **237** |
| Windows ARM64（可选） | MSVC ARM64 | 2 | 237（未验证前标注） |

### 3.2 门禁
| 门禁 | 通过标准 |
|---|---|
| 默认 ctest | 237/237（每配置） |
| INFRA ctest | 249/249 |
| 负向用例 | 248/248 |
| 现有 API 清单门禁（1.0.0 口径） | 保持全绿；扩展审计见 §9（1.1.0） |
| 覆盖率 | 17 模块 line/branch 100%，连续 5 次稳定 |
| 严格档 | `-std=c++98 -pedantic-errors -Wall -Wextra -Werror`；MSVC `/std:c++14 /W4 /WX`；0 告警 |
| 消毒器 | ASan/UBSan 0 错误（x86_64 + ARM64） |

---

## 4. 任务拆分与排期（建议 5 个工作日）

| 阶段 | 内容 | 并行/依赖 | 产出 |
|---|---|---|---|
| D1 | ARM64 Linux / Apple Silicon 机器准备与首轮严格档 | 依赖代码冻结前 | 首轮报告/问题清单 |
| D2 | 门禁口径/时序/文档计数修复 | 依赖 D1 | 代码 + 测试 |
| D3 | 全量回归：x86 六机 + ARM64 + 消毒器 | 串行收口 | 全绿证据 |
| D4 | 版本/README/发布说明/包 | 依赖 D3 | 发布产物 |
| D5 | tag `1.0.1` + GitHub Release + 交接 | 依赖 D4 | tag/Release/报告 |

**并行约束**：每机器 ≤3 核、命令串行、禁系统 tmp；worktree 写域分离；Lead 汇总问题后派任务，机器只跑构建/测试。

---

## 5. 交付物
- 代码：门禁/时序/计数修复、ARM64 缺陷修复、测试（unit/regression/negative）；
- 工具：现有门禁 `--selftest` / 可选依赖 SKIP（1.0.0 口径）；
- 文档：`strict-arm64-linux.md`、`strict-apple-silicon.md`、全量矩阵汇总 `strict-final-1.0.1.md`；
- 发布：`CHANGELOG.md`（1.0.1 条目）、源码包 + `SHA256SUMS`、tag `1.0.1`、GitHub Release（若认证可用）。

---

## 6. 风险与应对
| 风险 | 影响 | 应对 |
|---|---|---|
| 无 ARM64 实机/云资源 | WP1 阻塞 | 提前申请；QEMU 仅编译，不能作为并发/原子/时序结论 |
| 门禁依赖 libclang | CI 不稳定 | 可选依赖 SKIP（77）；报告可复算 |
| 时序用例 flake | 假失败 | 确定性握手 + `cxx14_timing` 标签 + `-j1` 兜底 |
| 外部会话干扰 | 仓库状态异常 | 只认本任务 SHA/manifest；外部 docs 提交仅 merge 文档 |
| 覆盖率口径差异 | 门禁红 | D2 专项定位全库聚合/例外加载，连续 5 次验证 |

---

## 7. 完成定义（DoD）
1. ARM64 Linux + Apple Silicon 严格档全绿（Windows ARM64 未验证需显式标注）；
2. 默认 237、INFRA 249、负向 248、覆盖率 17 模块 100%（稳定 5 次）；
3. 所有真实缺陷有回归测试；
4. 文档/README/发布说明/包/tag 一致；
5. 发布时 `origin/main` 与 `1.0.1` tag 指向同一提交；发布后 main 可前进但不再移动 tag，工作区干净。

---

## 8. 回滚与发布流程
- 分支策略：`main` 上按 WP 分提交；**每个 main 提交立即 push**；发布前冻结 SHA；
- 若 1.0.1 验证失败：回退到 `1.0.0` tag，不移动已发布 tag；缺陷修复进入 1.0.2 计划；
- 发布后：更新文档索引与验证报告、归档报告、清理临时 worktree/构建目录（保留证据）。

---

## 9. 1.1.0 大版本计划（API 审计）

> 以下内容**不在 1.0.1 范围**，预计在 **1.1.0** 完成。

### 9.1 API 遗漏审计
- 参考面：`third_party/gcc-6.4/include/c++/6` + 其 arch `c++config.h`（`-nostdinc++`），**禁止宿主 libstdc++/libc++ 或 C++17 名字**；`api_inventory.py` 已加 GCC 6.4 来源自检。
- 覆盖粒度升级：
  1. 顶层符号（已做，umbrella 口径）；
  2. **类成员**（构造/赋值/成员函数/嵌套 typedef/静态成员，含继承/using 展开）；
  3. **枚举/枚举项**、**变量**、**别名模板**；
  4. **宏层**（`clang -dM` 与宿主基线差集，按模块白名单核对 `cstdint`/`cstddef`/能力宏）；
  5. **签名级**（参数 cv/ref、返回类型、const/static、模板参数个数、默认实参），不可表达形态映射到 C/D 判定。
- 门禁：未登记缺失 = 0；报告输出 `docs/API分析/api-inventory-report.md`（顶层 + 成员级 + 宏级）。
- 已知真实缺口：atomic 8 个定宽别名（已在 `781ca346` 修复）；1.1.0 需确认**无新增**。

### 9.2 API 超出审计
- 对 `cxx14::` 公开面做**参考面差集**；允许清单仅限：
  - `move`（tag/rvalue 载体）、`variadic`（0~8 元扩展）、`functional::invoke`（INVOKE 公开扩展）、`detail` 不导出；
  - 其余“内部 helper/常量/宏”误入公开面 = 缺陷，移入 `detail` 或删除；
- 检查项：`cxx14::` 顶层是否出现 `_`/`__` 前缀名、内部实现名、非标准宏、非标准类型别名；
- 检查“错误近似”：B/C 类近似是否被当成标准语义（如 `noexcept`/`constexpr`/弱序/完美转发）；
- 门禁：`api_diff.py --strict-extra`（新增）在 INFRA 中 FAIL 未登记 extra；扩展清单写入 `api-inventory-exemptions.md` 并附理由。

### 9.3 A/B/C/D 判定复核
#### 9.3.1 “该模拟却没模拟”（C/D → A/B 复核）
逐条重审 C/D，重点：
| 条目 | 复核问题 | 期望动作 |
|---|---|---|
| `constexpr`/`noexcept` 语义 | 运行时等价、调用点可用的是否可判 B？ | 能 B 则改判并补测试 |
| 右值引用签名 | tag 载体是否可接受为 B？ | 已有 `move` 先例；逐接口评估 |
| 变参模板 | 0~8 元定长是否可 B？ | 已是 B；确认无遗漏 |
| `initializer_list` | C++98 语法不可表达 | 保持 C（负向证据） |
| 弱序/`*_explicit`/fence | 仅 seq_cst；提供枚举即谎言 | 保持 C |
| `get_terminate` | C++98 无法查询 handler | 保持 C 或给出可移植替代 |
| `exception_ptr` | 平台 ABI 可委托宿主 | 已是 A/B；复核 ARM64 |
| `_t` 别名/`nullptr_t`/`final` | 语法/语义不可表达 | 保持 C |
| D 类（`auto_ptr`/`random_shuffle` 等） | C++14 仍存在但废弃；按项目 D 政策 | 保持 D，理由写标准条款 |

方法：每条 C 建 spike（`experiments/c-class/<module>/<item>/`）尝试最接近 C++98 实现，记录“失败点=语法/ABI/语义/UB”与最接近替代；每条 A/B 补正向+行为+变异证据（临时删实现测试必须失败）。

#### 9.3.2 “不该模拟却模拟了”（extra/错误近似）
- 核对所有“扩展”是否**必须公开**：`move`/`variadic`/`invoke` 是库设计依赖，保留并登记；其余移入 `detail`；
- 核对 B 类边界是否被测试成“标准语义”（如 `noexcept` 检测、弱序、`constexpr` 求值）；
- 对每个 A/B 增加“反例测试”：若实现回退/错误近似，测试必须失败。

#### 9.3.3 交付
- `docs/API分析/api-classification-audit.md`（逐条判定 + 证据链接）；
- 新增/调整的 C 负向用例、A/B 正向与边界用例；
- 分类一致性门禁（符号 ↔ 契约行 ↔ 测试标记 ↔ 负向/spike）接入 INFRA。

### 9.4 1.1.0 交付与门禁
- 工具：API 清单/分类/extra 门禁与 `--selftest`；
- 文档：`docs/API分析/*`、`api-inventory-report.md`、`api-classification-audit.md`、`api-inventory-exemptions.md`、契约更新；
- 门禁：API 清单门禁、分类一致性门禁接入 INFRA；未登记缺失/超出 = 0。

### 9.5 1.1.0 风险与应对
| 风险 | 影响 | 应对 |
|---|---|---|
| 参考面再次混入高版本 | 误判 C/D | 强制 vendored GCC 6.4 + 来源自检 + 扩展剔除 |
| C/D 判定争议 | 返工 | 固定判据（可替换签名/可观察语义/C++98 可实现）+ 双人对抗评审 |
