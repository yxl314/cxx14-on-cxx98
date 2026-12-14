# pad（aarch64）严格档验证报告

> 机器：pad —— aarch64 / Ubuntu 24.04 (PRoot)，8 核（按用户强制规定每条指令 ≤2 核、指令严格串行）
> 工具链：gcc/g++ 13.3.0、clang/clang++ 18.1.3、cmake 3.28.3、ninja 1.11.1、valgrind 3.22.0、lcov 2.0
> 代码基线：分支 `pad`，代码提交 `a94ff24a3`（3 个修复），文档补充提交 `6e4fab65f`
> 严格旗标：`-std=c++98 -pedantic-errors -Wall -Wextra -Werror`；配置 `CMAKE_BUILD_TYPE=`（空）+ `-O{0,1,2,3} -g`

## 1. 严格档矩阵（全部通过）

| 编译器 | 优化档 | 构建 | 告警 | ctest |
|---|---|---|---|---|
| g++ 13.3 | Debug(-O0) | 0 error | 0 | **237/237 PASS** |
| g++ 13.3 | O1 | 0 error | 0 | **237/237 PASS** |
| g++ 13.3 | O2 | 0 error | 0 | **237/237 PASS** |
| g++ 13.3 | O3 | 0 error | 0 | **237/237 PASS** |
| clang++ 18.1 | Debug(-O0) | 0 error | 0 | **237/237 PASS** |
| clang++ 18.1 | O1 | 0 error | 0 | **237/237 PASS** |
| clang++ 18.1 | O2 | 0 error | 0 | **237/237 PASS** |
| clang++ 18.1 | O3 | 0 error | 0 | **237/237 PASS** |

合计 8 配置 × 237 = **1,896 次测试全 PASS，0 告警**。

## 2. 动态/工具检查

| 工具 | 结果 | 说明 |
|---|---|---|
| UBSan（clang，`-fsanitize=undefined -fno-sanitize-recover=all`） | **237/237 PASS** | 无 UB 报告 |
| valgrind memcheck（gcc Debug 二进制全量） | **236/237 PASS** | 唯一失败为工具限制（PAD-006） |
| ASan | **本环境不可用** | PRoot 影子内存 mmap 受限（PAD-004） |
| TSan | **本环境不可用** | PRoot 内存布局不兼容 + 测试辅助 TU 与 TSan runtime 强符号冲突（PAD-005） |
| 覆盖率/门禁 | 按用户口径只在 ubuntu26 跑 | 本机不跑 |

## 3. 发现并修复的问题（详见 `ARM-PAD-BUGS.md`）

- **PAD-001**（测试侧）GCC 13 `-Wdangling-reference` 误报 → 具名函数对象
- **PAD-002**（库侧）`iterator.hpp` 的 `__typeof__` 空指针解引用 → `__range_declval` 等价 declval
- **PAD-003**（库侧）clang `__is_*` 上下文敏感关键字被旧 libstdc++ 同名模板降级 → `CXX14_TT_CLANG_BUILTIN_KEYWORDS_OK` 守卫
- **PAD-004/005/006**：ASan/TSan/valgrind 环境限制（非代码问题，不修）

## 4. 多机验证（6 台，进行中）

win11、centos6、centos7、ubuntu16、ubuntu26、macOS15 由 6 个 agent 分别验证，均基于代码基线 `a94ff24a3`（代码标记计数 17/3/2）；门禁只在 ubuntu26 跑。结果汇总后补入本节。

## 5. 结论（本机部分）

pad（aarch64）在严格旗标下 8/8 配置构建零告警、测试 237/237 全通过；UBSan 全通过；valgrind 236/237（1 例为工具限制）。3 个真实问题已修复且保持跨平台语义（PAD-002 为等价 declval，PAD-003 仅切换 clang+旧 libstdc++ 的回退路径）。
