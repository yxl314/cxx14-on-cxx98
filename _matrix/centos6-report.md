# centos6 平台矩阵报告（task-49）

> 主机：`ssh centos6`（192.168.253.130，el6 x86_64，4 vCPU / 3.8 GiB，CMake 2.8.12.2 / gcc 4.4.7 / clang 3.4.2 / Python 3.4.10 / Python 3.11 在 `/usr/local/bin`）
> 矩阵基线：**main `d86bb70`**（冻结 worktree `_wt/c6-frozen`；`git archive <commit>` 快照后远端构建，避免 main HEAD 漂移）。
> 执行器：`_matrix/run_matrix.sh`（CMake 2.8 走旧入口：`cd build && cmake .. && make -j2 && ctest`）。
> 结果文件：`_matrix/results/centos6-<cc>-<opt>-<arch>.txt`（16 个，全部 16 配置实跑）。
> 环境探测细节见 `_matrix/centos6.md`。

## 1. 结论

- **配置完成度 16/16**（gcc4.4.7 × Debug/O1/O2/O3 × 64/32 + clang3.4.2 × 同 8 档）。
- **gcc4.4.7：8/8 配置 ctest PASS**（每配置 275/275，占 ctest 基线 335 的已注册部分，SKIP 见 §4）。
- **clang3.4.2：8/8 配置 build 成功、ctest 275/276**，唯一失败为同一项 `platform_warn_error_guard`（库头 `cache_line.hpp` 的 clang3.4 新告警导致 `-Werror` 门禁失败）→ **库缺陷**，已建修复子任务 **task-56**。
- **build “0 warning” 未达成**：gcc 22–24 条 / clang 666 条，逐条归因见 §5，其中 clang 654 条来自库头（task-56A）、11 条来自测试 pragma 假设（task-56B），gcc 11 条库头 + 10 条测试/第三方。均为 d86bb70 既有基线，不是本任务引入；按“禁止放行”原则未加 `-Wno-*`/allowlist 掩盖。
- **无环境 N/A**：32 位 multilib 已装（glibc-devel.i686 / libstdc++-devel.i686），gcc/g++/clang/clang++ 四组 `-m32` 实测编译运行（`sizeof(void*)==4`），64/32 全部真跑。
- **CMake 2.8.12 configure 0 失败**；旧入口 `cmake ..`（仓库根 `CMakeLists.txt`；`cmake ../src` 非本仓库入口）工作正常。
- **Python 3.4 门禁**：按设计明确 SKIP（cfg.log 可审计），未降低门禁严格性、未改门禁脚本；现代平台仍以 335 全量口径执行（见 §4）。

## 2. 矩阵表（16/16）

| # | 配置 | configure | build | warning | ctest | 结果 |
|---|---|---|---|---|---|---|
| 1 | gcc-Debug-64 | OK（旧入口） | OK | 22 | **275/275** | ✅ PASS |
| 2 | gcc-Debug-32 | OK | OK | 24 | **275/275** | ✅ PASS |
| 3 | gcc-O1-64 | OK | OK | 22 | **275/275** | ✅ PASS |
| 4 | gcc-O1-32 | OK | OK | 24 | **275/275** | ✅ PASS |
| 5 | gcc-O2-64 | OK | OK | 22 | **275/275** | ✅ PASS |
| 6 | gcc-O2-32 | OK | OK | 24 | **275/275** | ✅ PASS |
| 7 | gcc-O3-64 | OK | OK | 22 | **275/275** | ✅ PASS |
| 8 | gcc-O3-32 | OK | OK | 24 | **275/275** | ✅ PASS |
| 9 | clang-Debug-64 | OK | OK | 666 | 275/276 | ❌ 1 failed（F1） |
| 10 | clang-Debug-32 | OK | OK | 666 | 275/276 | ❌ 1 failed（F1） |
| 11 | clang-O1-64 | OK | OK | 666 | 275/276 | ❌ 1 failed（F1） |
| 12 | clang-O1-32 | OK | OK | 666 | 275/276 | ❌ 1 failed（F1） |
| 13 | clang-O2-64 | OK | OK | 666 | 275/276 | ❌ 1 failed（F1） |
| 14 | clang-O2-32 | OK | OK | 666 | 275/276 | ❌ 1 failed（F1） |
| 15 | clang-O3-64 | OK | OK | 666 | 275/276 | ❌ 1 failed（F1） |
| 16 | clang-O3-32 | OK | OK | 666 | 275/276 | ❌ 1 failed（F1） |

> 说明：gcc 每配置 275 项 = 公开 243（279 源 − 36 oracle SKIP）+ 集成 11 + infra 21；clang 276 = 再加 `cxx14_cross_compile_fail_repro_void_neg`（clang 拒绝 void* 构造，gcc4.4.7 接受 → gcc SKIP）。
> `ctest -N` 在 CMake 2.8 下不按 label 过滤（`-L` 返回 0），计数以 `ctest` 汇总行为准。

## 3. 失败清单与归因

### F1（唯一失败，clang 8/8 配置命中）：`platform_warn_error_guard`
- 失败形态：`ctest` 中 `276 - platform_warn_error_guard (Failed)`；该门禁用 `clang++ -std=c++98 -Wall -Wextra -pedantic -Werror -fsyntax-only` 编译 `tests/integration/composite/cross/platform_warn_error_probe.cpp`。
- 根因（**库缺陷**）：`include/cxx14/detail/platform/arch/cache_line.hpp` 62/68/74/76/79 等行使用 `CXX14_ARCH_*` 常量做 `||`，clang3.4 新诊断 `-Wconstant-logical-operand` 直接报 error（654 条，每 TU 重复）。`CXX14_ARCH_*` 为 0/1 常量，`||` 改 `|` 语义不变。
- 最小复现（centos6）：
  `clang++ -std=c++98 -Wall -Wextra -pedantic -Werror -I include -fsyntax-only tests/integration/composite/cross/platform_warn_error_probe.cpp`
- 归因分类：**库头缺陷**（非 CMake/32 位/测试假设）→ 修复子任务 **task-56A**；修复后需 6 平台回归并重跑本矩阵 16 配置。

> 另：矩阵复跑时发现 **当前 main（545184f）新增的 clang3.4 构建回归**：`tests/unit/atomic/atomic_types_test.cpp` 的 `#if defined(__clang__)` 分支使用 clang3.4 不支持的 `__is_trivially_destructible` → build 直接失败（O3-64/O3-32 已实测 rc=2）。d86bb70 不命中（本报告基线），已建子任务 **task-57**。**注意：main 在本任务期间由 545184f 继续滚动合并，矩阵必须冻结快照重跑，不能直接对 main 头跑。**

## 4. SKIP 审计（275/276 的构成，可审计）

基线 335（main d86bb70 全量：公开 279 + 集成 11 + infra 45）→ centos6 实跑 275（gcc）/276（clang）：

| SKIP 类 | 数量 | 依据 | 备注 |
|---|---|---|---|
| oracle（编译器无 C++14 参考侧） | **36** | cfg.log 逐条 `SKIP oracle 用例：<name>` + 汇总行 | gcc4.4.7/clang3.4 均无可用 C++14 模式；含 algorithm_complexity、*_oracle/diff、typeindex_cross_tu 等 |
| Python 门禁（CMake 版本门控，Python 3.4 < 3.6） | **23** | cfg.log `SKIP Python 门禁（需 Python >= 3.6，当前 3.4）`；45 infra − 21 注册 = 24，其中 23 为 Python 门禁/自检（contract_refs、doc_block_guard(+self)、fake_green_guard(+self)、gcc_tests、install_export_guard(+self)、layer_guard(+self)、layout_guard、license_guard(+self)、module_guard、negative_tests、platform_guard(+self)、std_deps_guard、test_include_guard、test_purity_guard、test_scope_guard、workspace_guard(+self)） | 不降低严格性：门禁脚本未改；现代平台 Python 3.11+ 必须真跑（CI 口径） |
| `repro_void_neg`（旧 libstdc++ 接受 void* 构造 shared_ptr） | **1** | cfg.log `SKIP 负向用例：repro_void_neg`（仅 gcc4.4.7；clang3.4 注册为真实编译失败用例） | 历史实现差异，非放行 |

> 计数校验：279 − 36(oracle) = 243 公开 + 11 集成 + 21 infra = **275**（gcc）；clang +1 = **276**。

## 5. warning 归因（build 0 warning 未达成）

### gcc4.4.7（22 条 64 位 / 24 条 32 位）
| 类别 | 数量 | 位置 | 归因 |
|---|---|---|---|
| `-Wmaybe-uninitialized` 假阳性 | 6 | `include/cxx14/functional/bind.hpp:1256/2694` | 库头（gcc4.4 旧数据流分析；现代 gcc 不报） |
| `-Wmaybe-uninitialized` 假阳性 | 2 | `include/cxx14/algorithm/algorithm.hpp:1598/1670` | 库头 |
| `comparison of unsigned expression < 0` | 3 | `include/cxx14/bitset/bitset.hpp:1030/1043/1513` | 库头（模板常量表达式；gcc4.4 诊断粒度不同） |
| `#pragma GCC diagnostic` 未知诊断名 | 5 | `tests/unit/concurrency/coverage_alloc_fail_test.cpp:63/64/94`、`coverage_fill_test.cpp:956/1008` | **测试假设**（新 GCC 诊断名在 gcc4.4 不存在）→ task-56B |
| C99 变参宏/空宏参数扩展 | 5（32 位另 2 条同类） | `tests/unit/variadic/variadic_construct_test.cpp` | 测试假设（`-pedantic` 下 GNU 扩展；本项目 C++98 已知边界） |
| gtest 旧版 `array subscript` | 1 | `third_party/googletest/include/gtest/gtest.h:1444` | 第三方历史基线（不可改上游） |
| 32 位多出 2 条 | 2 | gcc4.4 `-m32` 的 `integer constant is too large for long` / uninitialized 变体 | 老 gcc+i386 诊断差异，非本任务引入 |

### clang3.4.2（666 条，8 配置一致）
| 类别 | 数量 | 位置 | 归因 |
|---|---|---|---|
| `-Wconstant-logical-operand` | **654** | `include/cxx14/detail/platform/arch/cache_line.hpp`（多 TU 重复） | **库头缺陷 → F1/task-56A** |
| `unknown warning group '-Wself-assign-overloaded'` | 11 | tests/ 内 23 处 pragma（该诊断 clang13 才有） | **测试假设 → task-56B** |
| C99 变参宏扩展 | 1 | `tests/unit/variadic/variadic_construct_test.cpp` | 历史基线 |

> 结论：无一条 warning 由 `_matrix`/task-49 产生（矩阵在冻结快照 d86bb70 上执行、未改代码）；但“0 warning”目标需 task-56A/B 修复后才能达成，禁止以 `-Wno-*`/allowlist 放行。

## 6. 可复跑入口

```bash
# 0) 冻结快照（避免 main 滚动）：当前报告使用 d86bb70
git -C /home/wpx/桌面/tmp/main-project/cxx14-on-cxx98 worktree add --detach /home/wpx/桌面/tmp/main-project/_wt/c6-frozen d86bb70

# 1) 16 配置（在冻结 worktree 内执行；结果写 <frozen>/_matrix/results/，再拷回 main 的 _matrix/results/）
cd /home/wpx/桌面/tmp/main-project/_wt/c6-frozen
for cc in gcc clang; do
  for opt in Debug O1 O2 O3; do for arch in 64 32; do
    if [ "$cc" = gcc ]; then CC=gcc CXX=g++; else CC=clang CXX=clang++; fi
    bash _matrix/run_matrix.sh centos6 "centos6-$cc-$opt-$arch" "$CC" "$CXX" "$opt" "$arch"
  done; done
done
# 远端日志：centos6:~/cxx14-matrix/centos6-<cc>-<opt>-<arch>/{cfg,build,ctest}.log
```

## 7. 待办 / 依赖

1. **task-56A**（库头 `cache_line.hpp`：`||`→`|`，clang3.4 `-Wconstant-logical-operand`）修复后：clang 8 配置 `platform_warn_error_guard` 应 PASS。
2. **task-56B**（tests pragma 按 `__has_warning`/`__clang_major__`/`__GNUC__` 门控）+ gcc4.4 库头假阳性告警清理（bind/algorithm/bitset，属相应模块 owner）→ 达成 0 warning 口径。
3. **task-57**（当前 main clang3.4 构建回归 `__is_trivially_destructible`）修复后，矩阵需在**新的冻结 main 快照**上重跑 16 配置（不能直接跑滚动 main 头）。
4. 上述修复须 6 平台回归（本机/ubuntu16/centos6/macos/win11）。
5. `docs/平台能力矩阵.md` 中 centos6 “16/16 ✅ / 0 warning” 在本报告实测下不成立（clang 门禁失败 + 基线告警），需在修复后按实测更新。
