# 团队执行宪法 v1.0
（所有 agent 开工前必读；与任何任务描述冲突时以本文件为准，冲突须报 lead）

## 规则 1 · 工作区：代码禁止写在 /tmp
- 唯一合法工作区：`/home/wpx/桌面/tmp/cxx14/**`（含所有 worktree）
- `/tmp` 只允许临时 scratch；**任何交付物（源码/测试/补丁/报告）必须落回桌面/tmp**
- 沙箱受限的 agent：在 /tmp 验证后必须把补丁+报告交给 lead 落盘，并在报告标注"沙箱副本，已由 lead 迁入"
- 禁止：worktree 建在 /tmp、最终代码提交在 /tmp、报告只留 /tmp
- 校验：`find /tmp -maxdepth 3 \( -name '*.patch' -o -name 'fix_*.md' \)` 无未迁移交付物；`git worktree list` 全部在桌面/tmp

## 规则 2 · 并行度 = 8（硬上限）
- 同时运行的 agent 不超过 8 个
- 滚动补位：任一 agent 结束立刻从 ready 任务取下一个；空槽必须报 lead
- 8 个并行 agent 共享一机 → `make -j2` / `ctest -j2`（禁止 `-j$(nproc)`）；单次产物 ≤5GB；跑完清理 build*/Testing/

## 规则 3 · 六机全绿 = 验收必要条件
ubuntu26（本机）/ ubuntu22 / ubuntu16 / centos6 / macos / win11 全部通过测试，任一红都不算完成。
- 六机验收必须在**同一冻结 commit** 上跑，报告记录 `git rev-parse HEAD`
- 环境不可用项（macOS 无 i386 SDK、centos6 无 sanitizer）明确登记为环境限制

## 规则 4 · 测试策略：局部优先，全局收口
- **纯文档/注释改动（不改变源码语义）→ 不重跑任何测试**
- **局部改动 → 只跑局部相关测试**（`ctest -R <module>`、单 TU、`-fsyntax-only`）
- **局部完成、准备提交/合并时，才做一次全局全量**（public + infra + integration）
- 禁止：改一行就全量 ctest；反复全量跑同一套
- 全量测试白名单时机：①合并到集成分支前 ②每周一次回归 ③六机验收

## 规则 5 · Bug 狩猎必须用足工具
| 手段 | 要求 |
|---|---|
| ASan | `-fsanitize=address -static-libasan` + `ASAN_OPTIONS=verify_asan_link_order=0`，public 全量 |
| UBSan | `-fsanitize=undefined -fno-sanitize-recover=all` |
| TSan | `-fsanitize=thread`，concurrency/atomic/smart_ptr 全目标 |
| valgrind | `--leak-check=full --track-origins=yes --error-exitcode=99` |
| clang 静态分析 | `clang++ --analyze`（PlacementNew/PointerSub/deadcode/core/unix）+ `clang-tidy`（bugprone/cert/portability），对 `src/include` 与测试 TU 都跑 |
| libstdc++ 调试 | `-D_GLIBCXX_DEBUG`、`-D_GLIBCXX_ASSERTIONS` |
| MSan / gcc -fanalyzer | 环境可用时补充 |
每条发现必须给最小复现 + 判据（标准条款/差分/工具报告）+ 平台证据；禁止只靠读代码猜。

---
## 规则 6 · 编译/运行只在远端（本机禁编禁跑）
- **本机（honor 工作站）禁止编译、禁止运行任何程序**：`g++`/`clang`/`cmake`/`ctest`/`make`、项目自带的 python 工具脚本、探针、测试程序，一律不得在本机执行
- 所有代码编译与运行必须经 **`ssh ubuntu`**（构建机，g++ 15.2 / cmake 3.28）执行；本机只允许文件读写、`git`、`grep`/`find`/`ls`/`stat` 等只读检查
- 交付物必须由远端真实运行结果背书，附命令与输出；**禁止**用"本机跑过"或"读代码推断"冒充验证
- 校验：本机不应出现 `build*/`、`*.o`、`CMakeCache.txt` 等构建产物；发现即视为违反
- 违反者：停止该 agent 的相关工作，结论作废重跑

---
## 规则 7 · 多机矩阵验收（编译与测试）
所有修复/交付在合并前，必须在下列 **5 台矩阵目标机**上通过
**`{gcc, clang} × {32 位, 64 位} × {Debug, O1, O2, O3}`**（win11 另加 **MSVC**）：

| 机器 | 已确认工具链 | 角色 |
|---|---|---|
| `ssh centos6` | gcc/g++ 4.4.7、clang/clang++ 3.4.2、cmake3 3.6.1、python3.4 | 矩阵目标 |
| `ssh centos7` | gcc/g++ 4.8.5、clang/clang++ 3.4.2、cmake3 3.17.5、python3.6 | 矩阵目标 |
| `ssh ubuntu16` | gcc/g++ 5.4.0、clang/clang++ 3.8.0、cmake 3.5.1、python3.5 | 矩阵目标 |
| `ssh ubuntu26` | gcc/g++ 15.2.0、clang/clang++ 21.1、cmake 3.28（=构建机 `ubuntu`，192.168.3.21 / 192.168.220.128） | 矩阵目标 |
| `ssh win11` | MSVC 14.52（VS18，vcvars32/64）、MSYS2 `mingw32`(i686)/`ucrt64`(x64) 的 gcc+clang | 矩阵目标（含 MSVC） |
| `pad` | 本人工作站（hostname `localhost`，PRoot） | **控制端，禁止编译/运行** |

- 32/64 位、四档优化级别**逐格真实执行**；**未执行/被排除 ≠ 通过**（排除项须逐条登记理由）
- 缺工具链**自行安装**（除 win11 外，所有设备口令为 `123`）
- 每格须留证据：实际编译命令与 flags、逐用例结果、汇总 JSON
- **多机同时并行 + 每台 4 核**：5 台目标机**必须同时开跑**（不得串行排队）；每台机器并行度 = 4 核心（最多 4 个并发任务或 `-j4`）；
  老 VM（centos6/7、ubuntu16）内存有限，若出现 OOM/磁盘不足可降到 2 并**在报告中说明**，不得静默降级
- 违反：该修复不得合并

## 配套：资源与协作
- 每 agent 只用自己 worktree 与 build 目录；不跨 worktree 写
- 长命令 `timeout 300`；测试 `timeout 120`；变异/循环 `timeout 30`
- 磁盘 <20GB 先清理；远端产物放远端 /tmp，每机 ≤2GB
- 构建：`cmake ../src -DCXX14_ENABLE_INFRA_TESTS=ON -DCMAKE_BUILD_TYPE=Release && make -j2`
- 标签：cxx14_public / cxx14_infra / cxx14_integration / cxx14_module_<m> / cxx14_legacy_corpus
- 告警：`-std=c++98 -Wall -Wextra -pedantic` 0 warning
- 覆盖率例外只允许平台守卫/能力探测/语言级不可达，逐条登记；lead 抽查
- `src/tools/**`、`src/tests/CMakeLists.txt`、`docs/test-spec.md` 归基建 owner（task-95），他人只读
- Phase 1 期间库代码冻结（修复任务除外）
- 报告必须含：做了什么 / 证据（命令+输出）/ 前后对比 / 未解决项；不许只写"已完成"

## 版本
v1.0（2026-12-03）首版，含用户追加的 5 条规定。
v1.5（2026-12-06）规则 7 并行口径：5 台目标机同时并行 + 每台 4 核（用户指令）。
v1.4（2026-12-06）规则 7 并行口径改为「每台机器并行 4 核心」。
v1.3（2026-12-06）新增/扩写规则 7：5 台矩阵目标机（centos6/centos7/ubuntu16/ubuntu26/win11）× gcc/clang × 32/64 × Debug/O1/O2/O3（win11 另加 MSVC）；pad 为本机控制端，禁止编译运行。
v1.1（2026-12-06）新增规则 6：编译/运行只在远端，本机禁编禁跑（用户要求）。变更需版本号与原因。
