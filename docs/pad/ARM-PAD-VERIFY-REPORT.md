# pad 分支跨平台严格档验证报告（最终）

> 分支 `pad`，代码基线 **`ea0f104cd`**（= main `528ff25af` + 3 个 pad 修复 + PAD-003 v2 门禁修正 + 文档）
> 严格旗标：`-std=c++98 -pedantic-errors -Wall -Wextra -Werror`；`CMAKE_BUILD_TYPE=`（空）+ `-O{0,1,2,3} -g`
> 纪律：每机指令严格串行、每条指令 ≤3 核，仅使用各机 `桌面/tmp`（pad 本机 ≤2 核）

## 1. 本机 pad（aarch64 / Ubuntu 24.04 PRoot，gcc 13.3 + clang 18.1）

| 配置 | 构建 | 告警 | ctest |
|---|---|---|---|
| gcc × Debug/O1/O2/O3 | 0 error | 0 | **237/237 PASS（×4）** |
| clang × Debug/O1/O2/O3 | 0 error | 0 | **237/237 PASS（×4）** |
| clang UBSan-only | 0 error | 0 | **237/237 PASS** |
| valgrind memcheck（gcc Debug 全量） | — | — | **236/237**（1 例为工具限制 PAD-006） |
| ASan / TSan | **本环境不可用** | — | PRoot 限制（PAD-004/005，已附运行时错误证据） |

**合计：8/8 严格档配置零告警、1,896/1,896 测试全通过；UBSan 全通过；valgrind 无内存错误。**

## 2. 多机验证（6 台，全部基于 `ea0f104cd`，旧轮结果作废重跑）

| 机器 | 工具链 | 配置数 | 结果 |
|---|---|---|---|
| centos6 | g++ 4.4.7 / clang++ 3.4.2 / cmake 2.8.12 | 8 | **228/228 PASS × 8**，0 warning；逐文件 blob SHA 与本地一致 |
| centos7 | g++ 4.8.5 / clang++ 3.4.2 / cmake 2.8.12 | 8 | **228/228 PASS × 8**，0 warning |
| ubuntu16 | g++ 5.4 / clang++ 3.8 / cmake 3.5 | 8 | **237/237 PASS × 8**，0 warning |
| macOS15 | AppleClang 17 / Homebrew g++-14.4 | 8 | **237/237 PASS × 8**；回退路径 vs std 语义 1057 项对拍 0 不匹配 |
| win11 | MSYS2 GCC 16.2 / Clang 23.1 / MSVC 19.52 | 12 | **237/237 PASS × 12**，0 warning（MSVC `/W4 /WX`） |
| ubuntu26 | gcc 15.2 / clang 21.1 | 8 + 门禁 | **237/237 PASS × 8**；**INFRA 249/249 全 PASS（0 SKIP）**；**覆盖率 17 模块 line/branch 100%** |

说明：centos6/centos7 的 228 = 237 − 9（旧编译器 `-std=c++14` 探测失败，C++14 标准模式 9 个 TU 按设计不注册）。

**ubuntu26 门禁**：12 道门禁全部 Passed（negative/layout/test_include/test_purity/contract_refs/fake_green/platform/layer/std_deps/install_export/tools_audit/api_inventory）；覆盖率以 lcov 2.x 后端 line 14309/14309、branch 2564/2564（100%）；jscpd/libclang 等工具安装在 `桌面/tmp` 内，未写系统目录。

## 3. 发现并修复的问题（`docs/pad/ARM-PAD-BUGS.md` 有完整清单）

| 编号 | 类型 | 问题 | 修复 |
|---|---|---|---|
| PAD-001 | 测试侧 | GCC 13 `-Wdangling-reference` 对临时 `identity` 对象取返回引用误报 | 改具名函数对象，断言不变 |
| PAD-002 | 库侧 | `iterator.hpp` 在 `__typeof__` 内空指针解引用，GCC 13 `-Wnonnull` 报错（8 处） | 新增仅声明的 `iterator_detail::__range_declval<_U>()`（等价 declval） |
| PAD-003 | 库侧 | clang 的 `__is_*` 上下文敏感关键字被宿主 std 库同名声明降级（`-Wkeyword-compat`） | 类别/关系内建 trait **统一走可移植回退**（不依赖关键字、不引用 libstdc++ 专有宏） |
| PAD-004/005/006 | 环境 | ASan/TSan 在 PRoot 不可用；valgrind 重定向 operator new 致 1 例注入测试失效 | 记录证据、不修代码；用 UBSan+valgrind 覆盖 |

**跨平台性**：PAD-002 为语义等价改写（全平台可用）；PAD-003 统一回退 = GCC 全档既有路径（macOS 上另做了 1057 项 vs std 逐值对拍，0 不匹配），六机重跑确认无回归。

## 4. 结论

**六机 + 本机全部通过**：pad 分支 3 个修复（含门禁修正）未破坏任何平台；严格档零告警、测试全绿；ubuntu26 门禁与覆盖率 100% 全通过。ASan/TSan 为本机 PRoot 环境客观限制（非项目问题，证据见 ARM-PAD-BUGS.md PAD-004/005）。
