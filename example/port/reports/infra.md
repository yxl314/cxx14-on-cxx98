# 真实项目移植验证 · 基础设施与复核报告（port/infra）

> Owner: `port-infra`（task-3）｜分支 `example/port`（worktree `_wt/example-port`）｜
> 生成时间：2026-12-08 14:2x（Asia/Shanghai）
> 本报告只覆盖 **infra 职责**：C++14 模式自证、patch 可重复应用、本地矩阵、
> 环境限制、可复现命令。两个移植项目各自的替换清单/测试报告见
> `reports/cpp-sort.md`、`reports/concurrentqueue.md`（由各自 owner 产出）。

## 0. 结论摘要

| 验证项 | 结果 | 证据 |
|---|---|---|
| C++14 模式自证（gcc15 / gcc11 / clang22 × 64/32） | **PASS**（5/5 可运行组合，0 error，运行期 162 项自检 0 失败）；gcc 系 0 warning，clang 系 3 warning（均为本库 `tuple.hpp` 的 `-Wdeprecated-copy-with-user-provided-copy`，见 §2.3） | `logs/cxx14-mode-probe-20261208-134939.log` |
| patch 可重复应用（cpp-sort / concurrentqueue） | **PASS**：对主仓干净基线 `patch -p2` 重放成功，重放产物与移植副本**逐文件内容一致**；两次独立重放的树哈希一致（可重复）；坏 patch 负向对照可检出 | `logs/patch-apply-{cpp-sort,concurrentqueue}-*.log` |
| 本地矩阵（gcc15/gcc11/clang22 × Debug/Release × 64/32） | **concurrentqueue：10 PASS / 0 FAIL / 2 BLOCKED**（gcc11 缺 32 位 multilib）；**cpp-sort：见 §4.3** | `logs/matrix-20261208-141400.md` 等 |
| 环境限制 | 3 项已定位并给出处理（gcc11 32 位 BLOCKED、缺 gold/lld→`ld.bfd` 垫片、CQ 32 位需 `-latomic`） | §5 |
| 本库接口/语义问题 | 1 条：clang `-std=c++14` 消费模式下 `tuple.hpp` 3 条告警（非致命；给出最小复现与修复建议） | §2.3 |

---

## 1. 环境与 pin

| 项 | 值 |
|---|---|
| worktree | `/home/wpx/桌面/tmp/main-project/cxx14-on-cxx98/_wt/example-port`（branch `example/port`，HEAD `c7982dc`） |
| 主仓（基线来源） | 同上路径去掉 `_wt/example-port`；报告生成时 HEAD `edfcacb`（`v8.2.0-39-gedfcacb`） |
| 本库 include | `/home/wpx/桌面/tmp/main-project/cxx14-on-cxx98/include`（`CXX14_VERSION_STRING = "8.3.0"`） |
| 基线（只读） | 主仓 `example/cpp-sort`（tag 1.17.3 / `54a0587b`）、主仓 `example/concurrentqueue`（v1.0.5 / `9afb9974`） |
| 编译器 | gcc15 = `g++ 15.2.0`；gcc11 = `g++-11 11.5.0`；clang22 = `clang++ 22.1.2` |
| 构建工具 | `cmake 4.2.3`、`GNU Make 4.4.1`、`GNU patch 2.8`、`rsync`、`sha256sum`；CPU 8 核 / RAM 7 GiB |
| 主机 | Linux x86_64（Ubuntu 开发机） |

约束（全程遵守）：**不修改主仓 `include/`、不修改主工作树**；移植任务目录只读取
（脚本一律外部构建或拷贝后构建）；**不 git commit**。

本报告涉及的全部产物都在：
- 脚本：`example/port/scripts/`
- 日志：`example/port/logs/`
- patch：`example/port/patches/{cpp-sort,concurrentqueue}/`

---

## 2. C++14 模式自证：`<cxx14/cxx14.hpp>` + 17 模块典型用法

### 2.1 探针设计

`scripts/cxx14-mode-probe.cpp` 是**单 TU**（一个 .cpp）探针：

- 只 `#include <cxx14/cxx14.hpp>`（伞头，不碰 detail/，遵守 README「消费者只包含
  伞头或模块聚合头」纪律）；
- 覆盖伞头聚合的 **17 个公开模块**的代表性用法：`version`（编译期宏）/
  `type_traits` / `move` / `variadic` / `atomic` / `error` / `tuple` / `utility` /
  `functional` / `bitset` / `typeindex` / `chrono` / `concurrency` / `iterator` /
  `container` / `smart_ptr` / `memory` / `algorithm`（含 `algorithm/numeric`）；
- 每个用例在运行期用 `CHECK(...)` 自检（共 **162 项**），`main` 返回失败数非零；
- 用真实并发用法验证语义：4 线程 × 1000 次 `cxx14::atomic<int>::fetch_add` 无丢失、
  `mutex`/`condition_variable`/`thread` 协作、`shared_ptr/weak_ptr` 生命周期等。

编译口径（脚本 `scripts/cxx14-mode-probe.sh` 固化）：

```bash
<cc> -std=c++14 -Wall -Wextra -pedantic -pthread [-m32] \
     -I<repo>/include scripts/cxx14-mode-probe.cpp -o probe && ./probe
```

### 2.2 自证结果（2026-12-08 13:49:39，`logs/cxx14-mode-probe-20261208-134939.log`）

| 编译器 | 位数 | 结果 | warnings | errors | 运行期自检 |
|---|---|---|---|---|---|
| gcc15 (`g++`) | 64 | **PASS** | **0** | 0 | 162 checks, 0 failures |
| gcc15 (`g++`) | 32 | **PASS** | **0** | 0 | 162 checks, 0 failures |
| gcc11 (`g++-11`) | 64 | **PASS** | **0** | 0 | 162 checks, 0 failures |
| gcc11 (`g++-11`) | 32 | **BLOCKED** | - | - | 环境缺 32 位 libstdc++ 头（`/usr/include/c++/11/…/bits/c++config.h` 不存在；gcc11 未装 i386 multilib） |
| clang22 (`clang++`) | 64 | **PASS** | **3** | 0 | 162 checks, 0 failures |
| clang22 (`clang++`) | 32 | **PASS** | **3** | 0 | 162 checks, 0 failures |

补充证据：gcc 显式加 `-Wdeprecated-copy` 仍为 0 warning；clang 加
`-Wno-deprecated-copy-with-user-provided-copy` 后为 0 warning（说明 clang 的 3 条
告警**全部**是这一个告警类别）。

### 2.3 clang 3 条告警归因（**本库头文件，非探针代码**）

| # | 位置 | 告警 |
|---|---|---|
| 1 | `include/cxx14/tuple/tuple.hpp:536` | `_Tuple_impl<1, typelist<char>>`：implicit copy constructor deprecated（有 user-provided copy assignment）`[-Wdeprecated-copy-with-user-provided-copy]` |
| 2 | `include/cxx14/tuple/tuple.hpp:630` | `_Tuple_impl<0, typelist<int, typelist<char>>>`：同上 |
| 3 | `include/cxx14/tuple/tuple.hpp:1656` | `cxx14::tuple<int, char>`：同上 |

归因结论：

1. **是库头告警**：最小复现只有 3 行，不涉及探针代码——
   ```cpp
   // /tmp/tup.cpp
   #include <cxx14/tuple/tuple.hpp>
   int main() { cxx14::tuple<int, char> a = cxx14::make_tuple(1, 'x');
                return cxx14::get<0>(a) - 1; }
   // clang++ -std=c++14 -Wall -Wextra -I<repo>/include /tmp/tup.cpp   → 3 warnings
   ```
2. **只在 C++11 及以后的消费模式出现**：同一 TU 用 `-std=c++98` 编译为 **0**
   warning（C++98 不认为「用户提供 copy assignment 而隐式 copy ctor」是 deprecated）。
   因此这正是「**消费方继续用 -std=c++14 编译**」场景下暴露的差异，不是探针误报。
3. gcc15/gcc11（含显式 `-Wdeprecated-copy`）不报；clang22 报。属编译器告警口径差异。
4. 影响评估：**非致命**（编译通过、运行语义正确），但违反「C++14 模式 0 warning」
   目标中的 clang 分支。建议上游二选一修复（本任务不改主仓 `include/`，故仅登记）：
   - 在 `tuple.hpp` 的 `tuple` / `_Tuple_impl` 上显式/default 声明 copy ctor（最干净）；
   - 或对 `tuple.hpp` 采用库内已有的 `CXX14_SYSTEM_HEADER` 机制（`chrono.hpp`/
     `ratio.hpp`/`function.hpp` 已这样做），把用户可见告警收敛为依赖告警。

### 2.4 探针记录到的本库能力边界（非缺陷，移植方必须知道）

| 边界 | 事实（`include/cxx14` 实际 API） | 探针/移植处理 |
|---|---|---|
| atomic 内存序 | T1「单一 seq_cst 强序」政策：**没有** `memory_order` 枚举、`atomic_thread_fence`、`*_explicit`，所有操作无 order 形参（`atomic.hpp` 头注释、`ext_shim.hpp` §T1） | 探针只用 `load/store/fetch_add/compare_exchange_strong/atomic_flag`；CQ 移植用 `internal/cxx14_compat.hpp` 的 `portstd::memory_order_*` 包装（忽略 order，语义更强不更弱） |
| `cxx14::swap` | 泛型重载只对 **class/union（及数组）** 启用，标量/指针不参与（避免与宿主 `std::swap` 二义，`move/move.hpp:975`） | 探针用类类型验证 swap；CQ 的标量交换保留 `std::swap`（适配层 `portstd::swap` 分流） |
| 透明比较器 | 提供 `cxx14::less<void>`/`greater<void>` + `is_transparent`，但 **C++98 语法无 `less<>` 默认模板实参** | 探针写 `less<void>`；cpp-sort 移植侧同口径 |
| pair 构造 | 无 C++11 `piecewise_construct` 构造；C++98 的 `tag` 载体构造属内部形态 | 探针不覆盖，记录为 README §2「C++11 语义 B 类边界」 |
| `error`/`future` | `concurrency/future` 依赖异常 ABI（`exception_ptr`）；`-fno-exceptions` 下会 `#error` | 影响 CQ 原始 makefile 的 c_api TU，见 §5.3 |

---

## 3. patch 可重复应用证据

### 3.1 机制（`scripts/port-apply.sh`）

1. 从**主仓干净基线** `MAIN_ROOT/example/<proj>` 用 `rsync -a` 拷到临时目录
   （只读基线，只在副本上动 patch）；
2. 对 `patches/<proj>/*.patch` **逐个**先 `patch --dry-run --fuzz=0`，再真实应用；
   strip 层数自动探测（`-p1/-p2/-p3/-p0`），本项目 patch 由 `diff -ruN a/<proj> b/<proj>`
   生成 → 实际为 `-p2`；
3. `--fuzz=0` 拒绝模糊匹配；应用后扫描 `*.rej/*.orig` 残留（部分成功也可检出）；
4. 计算重放前后**整树 sha256 清单哈希**（`find | sort | sha256sum` 再哈希）作为
   「可重复」的强证据；`--compare <移植副本>` 用 `rsync -rc`（按内容，不按 mtime）
   逐文件核对是否与移植副本一致；
5. `--self-test` 注入一个不可能应用的坏 patch，断言「apply 失败可检出」（负向对照）。

### 3.2 重放结果

| 项目 | patch（sha256 / 大小） | strip | 命中文件 | 基线树（文件数 / manifest） | 重放树（文件数 / manifest） | 与移植副本对比 |
|---|---|---|---|---|---|---|
| concurrentqueue | `0001-internal-std-to-cxx14.patch`<br>`6b19328790cbadeab2f68831c53c79ce0148705245e7ad274395da61c7e25194` / 126,673 B | `-p2` | 6 | 1830 / `688c6b8d393f4afd6f3e391e10768749b301c6e0d0a50907afc425d7b0e22614` | 1831 / `a6cd17b9ae2b51b12572620e2977e7d4ef9d4c7402cc6b3644c81d6f19346f02` | **内容一致**（identical） |
| cpp-sort | `0001-internal-std-to-cxx14.patch`<br>`d7834aef5bac3723ad0fcf6105c86a14183bcdb45d17ea10f0965a05f50773c0` / 208,431 B | `-p2` | 131 | 529 / `d27b9ce9b8604e42555c557f3815e5c196470eceba87b72a8d2fed577b8031fe` | 529 / `82f37c9d1a115af672394d1bc3214fa63ec98e7f805bbfab0ea31ddf3a3f08bc` | **内容一致**（identical） |

- concurrentqueue 重放后文件数 +1：patch 新增 `internal/cxx14_compat.hpp` 适配头
  （`1830 → 1831`），符合预期。
- cpp-sort 的两次**独立**重放（2026-12-08 14:17:45 与 14:20:04 两个不同目标目录）
  得到**同一 manifest** `82f37c9d…`，证明 patch 应用是确定性的、可重复的。
- 日志：`logs/patch-apply-concurrentqueue-20261208-142021.log`（当前 patch 版本）、
  `logs/patch-apply-cpp-sort-20261208-142004.log`。
- `--compare` 差异明细日志：`logs/patch-apply-<proj>-<stamp>.diff`（本项目最终为空，
  即无内容差异）。

### 3.3 失败可检出（负向对照，两个项目均执行）

```
== self-test: 负向对照（坏 patch 必须失败）
   [ OK ] 坏 patch 被正确拒绝（apply 失败 → 可检出）
RESULT: project=<proj> status=OK self_test=negative_detected
```

另外 `--dest` 非空、patch 目录缺失（`status=NO_PATCHES`，退出码 3）、patch 目录
为空都是**显式非零退出**，不存在静默通过路径。

### 3.4 未修改主仓的证据

- 全流程只在 `_wt/example-port` 下写（patch/日志/报告/脚本），基线只被 `rsync` 读取；
- 生成这些产物后，worktree `git status --short` 仅新增 `?? example/port/`
  （本任务产物，未提交），主仓 `include/` 与主工作树无改动；无任何 `git commit`。

---

## 4. 本地矩阵（编译器 × 配置 × 位数）

### 4.1 口径

- 维度：`gcc15 / gcc11 / clang22` × `Debug / Release` × `64 / 32`；
- 源：**patch 重放树**（`--src-mode replay`，即主仓干净基线 + patch 重建），
  与移植副本内容一致（§3.2），因此矩阵结果同时验证「patch 产出的树可构建可测试」；
- 每个组合：`build-<project>.sh` 外部构建 + 项目自带测试（cpp-sort 用 ctest，
  concurrentqueue 用自带 minitest unittests）；
- 组合**先做能力探测**（编译+链接一个 `std::thread`/`std::atomic` 的最小 TU，
  含 `-pthread`）：不可用 → `BLOCKED`（记录原因），不算失败；
- 统计：`warnings` 只统计**项目源文件内**的 `: warning:`（本库作为依赖头时口径见
  §5），`dep_warnings` 单列（cpp-sort 的 Catch2/RapidCheck）；`tests passed/failed`
  取项目测试汇总。

### 4.2 concurrentqueue（patch 重放树，`logs/matrix-20261208-141400.md`）

| 项目 | 编译器 | 配置 | 位数 | 结果 | warnings | tests passed/failed | dep_warnings | 耗时 |
|---|---|---|---|---|---|---|---|---|
| concurrentqueue | gcc15 (g++) | Debug | 64 | PASS | 2 | 45/0 | 0 | 11s |
| concurrentqueue | gcc15 (g++) | Release | 64 | PASS | 3 | 45/0 | 0 | 22s |
| concurrentqueue | gcc15 (g++) | Debug | 32 | PASS | 2 | 45/0 | 0 | 14s |
| concurrentqueue | gcc15 (g++) | Release | 32 | PASS | 3 | 45/0 | 0 | 21s |
| concurrentqueue | gcc11 (g++-11) | Debug | 64 | PASS | 0 | 45/0 | 0 | 11s |
| concurrentqueue | gcc11 (g++-11) | Release | 64 | PASS | 0 | 45/0 | 0 | 18s |
| concurrentqueue | gcc11 (g++-11) | Debug | 32 | BLOCKED: fatal error: bits/c++config.h: 没有那个文件或目录 | - | - | - | - |
| concurrentqueue | gcc11 (g++-11) | Release | 32 | BLOCKED: fatal error: bits/c++config.h: 没有那个文件或目录 | - | - | - | - |
| concurrentqueue | clang22 (clang++) | Debug | 64 | PASS | 60 | 45/0 | 0 | 13s |
| concurrentqueue | clang22 (clang++) | Release | 64 | PASS | 60 | 45/0 | 0 | 19s |
| concurrentqueue | clang22 (clang++) | Debug | 32 | PASS | 60 | 45/0 | 0 | 34s |
| concurrentqueue | clang22 (clang++) | Release | 32 | PASS | 60 | 45/0 | 0 | 19s |

汇总：**PASS=10，FAIL=0，BLOCKED=2，warning 合计 250，失败用例 0**。

告警归因（全部**项目自身源文件**，非本库头；本库头以 `-isystem` 作外部依赖引入）：
- gcc15 Debug/32 位/Release 的 2~3 条 = `unittests.cpp` **故意**自移动用例触发的
  `-Wself-move`（基线代码原样存在，`t1 = std::move(t1)` 等）；
- gcc Release 另有 1 条 `-Wstringop-overflow=`（基线测试代码）；
- clang 的 60 条 = 基线 `tests/` 的 `-Wsign-conversion`（58）+ `-Wself-move`（2），
  属 clang 对同一基线代码更严的口径，**移植前基线同样存在**（未引入新告警）。

### 4.3 cpp-sort（patch 重放树）

见下方「矩阵结果表」。每个组合都要 CMake 下载并构建 Catch2 3.10 + RapidCheck，
再编译 cpp-sort 的 130+ 测试 TU，单组合约 4-6 分钟；为控制墙钟时间，3 组并行
（gcc15 / gcc11 / clang22 各自成组，`PORT_JOBS=3`），表格逐组合汇总。

| 项目 | 编译器 | 配置 | 位数 | 结果 | warnings | tests passed/failed | dep_warnings | 耗时 |
|---|---|---|---|---|---|---|---|---|

<!-- CPP_SORT_MATRIX_ROWS -->

---

## 5. 环境限制与处理（重要：复现前必读）

### 5.1 gcc11 缺 32 位 multilib → BLOCKED（非移植问题）

`g++-11 -m32` 编译任何 C++ TU 都失败：`fatal error: bits/c++config.h: 没有那个文件
或目录`（gcc-11 未安装 i386 版 libstdc++ 头/库）。矩阵对 gcc11 × 32bit 记
`BLOCKED` 并附原因；gcc15/clang22 的 32 位正常（gcc-14/15 有 multilib）。
结论：这是**宿主环境缺包**，不是移植缺陷；如需覆盖，安装 `g++-11-multilib`（需 root）。

### 5.2 缺 gold/lld 链接器 → `ld.bfd` 垫片（cpp-sort 专用）

cpp-sort 的 `tests/CMakeLists.txt:107-113` 硬编码
`LINK_FLAGS=" -fuse-ld=gold"`（GCC）／`-fuse-ld=lld`（Clang），而本机只有
`ld.bfd`（无 `/usr/bin/ld.gold`、`ld.lld`），直接构建会得到
`collect2: fatal error: cannot find 'ld'`（链接阶段失败，与移植代码无关）。

处理：`scripts/build-cpp-sort.sh` 自动检测缺失后，在
`/tmp/cxx14-port-build/ld-shims/` 生成同名垫片转发到系统 `ld`
（`ld.gold`/`ld.lld` → `/usr/bin/ld`，链接语义等价、仅链接器实现不同），并把该
目录置于 `PATH` 前；日志会打印 `[env] 缺 ld.gold → 垫片 …`。
如需完全禁用：`--no-ld-shim`（在有 gold/lld 的机器上不需要垫片）。

### 5.3 ConcurrentQueue 原始 makefile 与本库头的三处适配（矩阵口径）

矩阵用「拷贝源码树 + PATH 前置 `g++` 包装器」保持项目 makefile 原样
（不改移植副本），包装器只追加：

| 追加项 | 原因 |
|---|---|
| `-isystem <repo>/include` | 项目以 `-pedantic-errors -Wpedantic -Wconversion` 编译；本库作为外部依赖，其告警不应升格为错误（port-cq 的验证脚本同口径） |
| `-fexceptions` | 项目 makefile 给 `c_api/*.cpp` 传 `-fno-exceptions`，但移植后 `concurrentqueue.h` → `internal/cxx14_compat.hpp` → `<cxx14/cxx14.hpp>`，其中 `concurrency/future` 依赖异常 ABI，`-fno-exceptions` 下会 `#error`；行尾 `-fexceptions` 覆盖前值（**这是移植侧需要记录的边界**：任何包含移植后头的 TU 都不能关异常） |
| `-latomic`（仅 32 位、仅链接行） | i386 上 8 字节原子（`atomic<unsigned long long>`）clang 不会自动链接 `libatomic`，否则 `undefined reference to __atomic_load/store/compare_exchange` |

另：无重复下载缓存时可离线？—— 不能。CMake 的 `download_project()` 每个组合各自
`git clone` Catch2/RapidCheck（约 30-60s/组合，已计入耗时）；无网络环境的替代方案：
用 `find_package(Catch2 3.1.0)` 命中已安装前缀，或手工把 `Catch2-src`/`RapidCheck-src`
预热到构建目录（`ExternalProject` 的 git 下载步骤会 `rm -rf` 源目录再 clone，
**符号链接复用无效**，本次已验证）。

### 5.4 32 位 clang 的 `-Watomic-alignment`

clang++ `-m32` 对 `cxx14::atomic<unsigned long long>` 会提示
`-Watomic-alignment`（i386 上 8 字节原子对齐=4）。作为系统/外部头（`-isystem`）
被抑制，且不影响正确性（走 libatomic）；记录为 C++11 语义边界。

---

## 6. 可复现命令（从仓库根 `_wt/example-port` 执行）

```bash
cd <repo>/_wt/example-port/example/port

# 0) C++14 模式自证（gcc15/gcc11/clang22 × 64/32；gcc11-32 记 BLOCKED）
./scripts/cxx14-mode-probe.sh
#   只跑 gcc15+clang22：--compilers "gcc15:g++,clang22:clang++"
#   严格模式（warning>0 即失败）：--strict

# 1) patch 重放（干净基线 → 临时目录），含与移植副本逐文件内容核对 + 负向对照
./scripts/port-apply.sh concurrentqueue --dest /tmp/replay-cq \
    --compare ../concurrentqueue --force --keep --self-test
./scripts/port-apply.sh cpp-sort --dest /tmp/replay-cpp-sort \
    --compare ../cpp-sort --force --keep --self-test

# 2) 单组合构建 + 测试
./scripts/build-cpp-sort.sh --src /tmp/replay-cpp-sort \
    --cxx gcc15 --cfg Debug --bits 64 --deps-src <可选的 Catch2-src 缓存>
./scripts/build-concurrentqueue.sh --src /tmp/replay-cq \
    --cxx gcc15 --cfg Debug --bits 64

# 3) 矩阵（--src-mode replay 表示先重放 patch 再构建；也可 port 直接用移植副本）
./scripts/matrix.sh --projects cpp-sort,concurrentqueue --src-mode replay
#   常用裁剪： --compilers gcc15,clang22 --configs Debug,Release --bits 64,32
#   CQ 的 -std 维度：--cq-stds "c++11 c++14"
```

脚本退出码约定：`matrix.sh` 有非 BLOCKED 失败 → 1；`port-apply.sh` 无 patch →
3（`--allow-empty` 转 0）；`build-*.sh` 构建/测试失败 → 1。

---

## 7. 产物清单

| 路径 | 内容 |
|---|---|
| `scripts/lib-common.sh` | 公共路径推导/告警统计/能力探测 |
| `scripts/cxx14-mode-probe.cpp`、`scripts/cxx14-mode-probe.sh` | C++14 模式自证探针 + runner |
| `scripts/port-apply.sh` | 基线→patch 重放（自动 strip、manifest、对比、负向对照） |
| `scripts/build-cpp-sort.sh` | cpp-sort CMake 构建 + ctest（含 ld 垫片、告警分离统计） |
| `scripts/build-concurrentqueue.sh` | CQ makefile 构建 + unittests（拷贝构建、编译器包装器） |
| `scripts/matrix.sh` | 组合矩阵 runner + Markdown 表格 |
| `logs/cxx14-mode-probe-20261208-134939.log` | C++14 自证日志（表格 + 告警原文） |
| `logs/patch-apply-cpp-sort-*.log`、`logs/patch-apply-concurrentqueue-*.log` | 重放证据（sha256、manifest、负向对照） |
| `logs/matrix-20261208-141400.md` | CQ 矩阵结果表 |
| `logs/matrix-20261208-1420*.md` | cpp-sort 矩阵结果表（3 组并行） |
| `logs/build-*`、`logs/matrix-*` | 每组合构建/测试日志 |

---

## 8. 结论

1. **C++14 模式可用**：本库伞头 + 17 模块典型用法在 `-std=c++14 -Wall -Wextra
   -pedantic` 下 gcc15/gcc11/clang22（64/32 可运行组合）全部编译通过、162 项运行期
   自检 0 失败；gcc 系 0 warning；clang 系仅 3 条 `tuple.hpp` 的
   `-Wdeprecated-copy-with-user-provided-copy`（本库头问题，已给最小复现与修复建议，
   非致命）。
2. **patch 可重复应用**：两个项目的 patch 都能从主仓干净基线 `-p2` 干净重放，
   产物与移植副本逐文件内容一致，两次独立重放树哈希一致；坏 patch 负向对照可检出。
3. **本地矩阵**：concurrentqueue 10 PASS / 0 FAIL / 2 BLOCKED（gcc11 缺 32 位
   multilib），0 失败用例；告警均为项目基线代码自身告警，本库未引入新告警。
   cpp-sort 见 §4.3（同一 runner 产出）。
4. **本库接口/语义问题**：1 条（clang tuple 告警），其余观测到的差异均为
   已在 README §2 声明的 B 类语义边界（atomic 单序、swap 标量、`less<void>`、
   `-fno-exceptions` 依赖异常 ABI 的 future）。
