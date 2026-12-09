# 真实项目 canary（发布前验收）

> 用两个**真实、成熟、有规模**的开源库作为消费方，验证 `cxx14_on_cxx98` 的公开接口
> 在「消费方继续用 C++14 / C++11 编译」的前提下能当作 std 设施的直接替代，并作为
> 发布前的 canary 回归。canary 不依赖任何 git 分支合并：基线按 pin 的 tag/commit
> 只读引用（gitignore 不入库），移植差异以 `patches/` 的 unified diff 重放。

## 1. 基线（pin）与来源

| 项目 | 版本 | commit | 语言基线 | 测试规模 |
|---|---|---|---|---|
| [cpp-sort](https://github.com/Morwenn/cpp-sort) | `1.17.3` | `54a0587bb87d5345a94b207479ee8e5e026d9966` | C++14 | Catch2 `1356` 项 |
| [moodycamel::ConcurrentQueue](https://github.com/cameron314/concurrentqueue) | `v1.0.5` | `9afb99746f0f5fc94ac8aef737053ae0481ba8d1` | C++11 | `45` 项 × 6 组合 |

- 只读基线位置：`<repo>/example/cpp-sort/`、`<repo>/example/concurrentqueue/`
  （按 `.gitignore` 不入库；新 checkout/CI 上不存在时用 `fetch-baselines.sh` 拉取）。
- 移植构建方式：`apply-port.sh` 把基线拷贝到临时目录 → 应用
  `patches/<proj>/*.patch`（fuzz=0，拒绝模糊匹配）→ 得到与 `_wt/example-port`
  验证时一致的移植树（内部 `<type_traits>/<atomic>/<thread>/<mutex>/...` 替换为
  `cxx14::`，适配层 `internal/cxx14_compat.hpp`）。
- **不新增 vendor 入库**：基线不进版本库；canary 只让补丁/脚本/最小复现入库。
- 迁移来源：worktree `_wt/example-port/example/port/`（未合入 main 的移植验证分支）
  的脚本/补丁/日志；完整移植报告见 `_wt/.../reports/{cpp-sort,concurrentqueue,findings}.md`。

## 2. 使用

```bash
# 本机（先确认基线存在；缺失则拉取 pin 的基线，只落到 gitignore 路径）
bash _matrix/canary/fetch-baselines.sh

# 全量 canary（cpp-sort + CQ 6 组合 + A4 锚点），并行度按机器自选
bash _matrix/run_canary.sh --jobs 2

# 只跑 CQ（快速冒烟），并保留工作目录便于诊断
bash _matrix/run_canary.sh --no-cpp-sort --jobs 2 --work /tmp/canary-work --keep

# 只跑 cpp-sort；或附加可选 TSan 组合
bash _matrix/run_canary.sh --no-cq --jobs 2
bash _matrix/run_canary.sh --with-tsan --jobs 2
```

常用选项：`--jobs N`、`--work DIR`（必须为空）、`--keep`（成功也保留日志）、
`--no-cpp-sort`、`--no-cq`、`--with-tsan`、`--no-network-check`、
`--expected-cpp-sort N`、`--expected-cq N`。

### 输出契约

```
CANARY cpp-sort: PASS 1356/1356 warns=0
CANARY cq: PASS 45/45 warns=0 combos=6/6
CANARY a4: PASS gcc15 -O2 warnings=0
CANARY SUMMARY: PASS
```

- `cpp-sort`：`ctest` 全量必须 `100% tests passed, 0 failed out of 1356`（**用例数漂移
  即 FAIL**，防「测试集被裁掉」的假绿）；`warns` = **移植消费方源码**告警数，必须 `0`
  （与 example/port 报告口径一致；Catch2/RapidCheck 依赖告警单列）。cpp-sort 的
  `cppsort_add_warnings` 是「超严格告警集」（`-Wzero-as-null-pointer-constant`、
  `-Wuseless-cast`、`-Wredundant-decls` 等远超本库支持面），会暴露本库头的
  已知边界告警，摘要前会打印提示行但不计入 `warns`/判定；本库自身告警面由
  `tools/umbrella_warning_check.py` 以 `-Wconversion` 口径零容忍把关。
- `cq`：6 组合矩阵 `{g++, g++-11, clang++-22} × {c++11, c++14}`（Release），每组合
  必须 `All tests passed.` 且 `45/45`；`warns` = **本库头**告警数（必须 `0`，A4 信号）。
  上游 v1.0.5 测试代码自带的 `-Wself-move` 2 条属第三方测试资产（未移植基线同口径
  同样出现），在 `src_warns` 单列，不计入 FAIL。编译器不可用的组合打印
  `SKIP combo ...：编译器不可用` 并计入 `skipped`，绝不假 PASS。
- `a4`：GCC ≥ 12 时编译 `repro/a4_atomic_load_overflow.cpp`（-O2，-I 本库头），
  本库头 0 warning 才 PASS；GCC < 12 或非 GNU 编译器打印 `SKIP`（实测仅 GCC 14/15
  触发该误报，锚点不适用）。
- 退出码：`0` 全部 PASS；`1` 任一 FAIL（真实缺陷）；`2` 环境不足 SKIP
  （基线/网络缺失）。SKIP 一定打印原因，不输出伪造 PASS。

## 3. 目录

```
_matrix/run_canary.sh                  # 统一入口（编排 + 统一摘要行 + 退出码）
_matrix/canary/
  README.md                            # 本文件
  lib-common.sh                        # 路径/日志/告警计数/编译器解析等公共函数
  apply-port.sh                        # 基线 → 临时移植树（重放 patches，fuzz=0）
  build-cpp-sort.sh                    # cpp-sort configure/build/ctest + 告警分类
  build-concurrentqueue.sh             # CQ 单组合 make/unittests（含可选 TSan）
  fetch-baselines.sh                   # 按 pin 拉取只读基线（gitignore 路径）
  patches/cpp-sort/0001-*.patch        # 移植补丁（相对 pin 基线，可重复应用）
  patches/concurrentqueue/0001-*.patch
  repro/a4_atomic_load_overflow.cpp    # A4 最小复现（canary 第 3 步回归锚点）
```

## 4. A4：`atomic.hpp` 的 `-Wstringop-overflow` 误报（已定位并最小范围抑制）

### 4.1 现象

ConcurrentQueue 移植树 Release（`-O2`）构建时，本库头出现 1 条告警（6 组合里
`g++` 的 c++11/c++14 两个组合各 1 条）：

```
include/cxx14/atomic/atomic.hpp:600:24: warning:
  '__atomic_load_8' writing 8 bytes into a region of size 0 overflows the destination
  [-Wstringop-overflow=]
```

### 4.2 最小复现（`repro/a4_atomic_load_overflow.cpp`，约 30 行）

- 编译器：**g++ 14.3.0 / 15.2.0** 复现；**g++ 11.5.0、clang 22 不复现**。
- flags：`-std=c++11` 或 `-std=c++14` 且 `-O2`/`-O3`；`-O0`/`-O1` 不复现。
- 调用点：`moodycamel::ConcurrentQueue` 显式 producer 的 `enqueue_bulk`
  （custom traits `BLOCK_SIZE=4` 即可；单条 `enqueue` 不触发）。
- 性质：GCC 中端**误报**。同一调用形态在宿主 libstdc++ 的
  `std::atomic` load（`bits/atomic_base.h:501`）上同样告警，且用「改写 wrapper」
  规避无效（`__atomic_load` / volatile 指针 / 临时变量几种写法只把告警迁移到新行，
  不消失）——说明不是本库 load 包装的别名/尺寸问题。

### 4.3 处置（方案 b：局部 pragma，最小范围）

`include/cxx14/atomic/atomic.hpp` 的 `atomic_ops<atomic_backend_atomic, T>::load`
只对该 `return` 一行做 `#pragma GCC diagnostic push/ignored("-Wstringop-overflow")/pop`：

- GCC 版本守卫用平台层归一化宏
  `#if CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION >= 12000`
  （business 头不得出现原始 `__GNUC__`/`__clang__`——platform_guard R1 /
  raw_guard zero-violation 纪律；14/15 实测复现、11 不复现；12/13 未实测，
  按保守上界纳入；GCC < 12 不展开，centos6 gcc4.4.7 不会看到不认识的
  diagnostic 选项）；
- 只抑制本函数一行、无内存写入语义，**不改热路径/语义/性能**；
- 注释内记录复现条件与锚点（本 README），回归由 canary 第 3 步持续检查。

未选择方案 a（改写 load 包装）：实测三种等价改写告警只是迁移位置不消失；
宿主 `std::atomic` 同形态也告警，改写无法从根上规避。

### 4.4 修复前后证据

| 状态 | `repro/a4_atomic_load_overflow.cpp`（gcc15 -O2 -std=c++11） |
|---|---|
| 修复前（HEAD `atomic.hpp`） | 1 warning（`atomic_raw.hpp` / `atomic.hpp` 内联位置） |
| 修复后 | **0 warning**；主仓 Release 构建与 atomic 测试不受影响 |

## 5. CI 集成

`.github/workflows/ci.yml` 的 `canary` job 只在 **schedule（每周）/ workflow_dispatch
/ release published** 触发（不挂每次 push，避免全量 Catch2 + 6 组合拖慢日常 CI）：
拉取 pin 基线 → `run_canary.sh --keep` → 上传日志 artifact。人工触发：
Actions → `ci` → Run workflow。

## 6. 已知限制 / 遗留

- cpp-sort 测试依赖 Catch2 3.10 / RapidCheck 由项目 `DownloadProject` 在 configure
  期联网拉取；无网络时 canary 打印 **SKIP（无网络…）**，不假 PASS。离线环境可预热
  构建目录后复用（当前未实现依赖缓存）。
- 6 组合矩阵依赖本机编译器集合；缺 `g++-11`/`clang++-22` 时对应组合 SKIP 并在
  摘要标注 `skipped`。CI（ubuntu-22.04）通常只有 g++ 11 / clang 14，故 CI 矩阵
  组合会少于本机 6 组合，属环境差异而非回归。
- 32 位（`-m32`）与 Windows/MSVC 组合不在 canary 范围（由平台矩阵脚本覆盖）。
- CQ 的 TSan 组合为可选（`--with-tsan`），不作为发布门禁项。
