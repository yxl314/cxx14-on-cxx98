# honor PRoot 单测试编译/链接/运行冒烟

> **历史证据（非当前基线，不得作为豁免依据）**：本文是 `main = e946555` 时点的 **单测试 TU 冒烟**记录：
> 只验证一个公开测试 TU 的编译/链接/运行，**不等于测试集、ctest 或矩阵通过**。当前 main 已进入零容忍
> 整改期，本文 4/4 PASS 等数字**不得引用为当前“已通过/可放行”依据**，也不能登记为
> allowlist/baseline/skip 豁免；矩阵 0 警告口径与 g++ 13.3 告警边界需在最终矩阵重新实测。
> 历史快照统一索引见 [历史文档索引](历史文档索引.md)。

> 基线：`main = e946555`；工作树 `/tmp/platform-team/p57`（分支 `platform/p57`）。
> 范围：在 honor 真机实际 **scp + g++ 13.3 编译/链接/运行一个公开测试 TU**；
> **未跑完整 84/89 用例、未跑 8 组/矩阵、未跑 ctest、未改任何库代码/测试**。
> 历史结论：honor（aarch64 PRoot）上单测试路径 **PASS**（编译/链接/运行 rc 全 0，4 个用例全过），
> 但 g++ 13.3 对该 TU 报 2 条 `-Wlong-long` 警告（其它 gcc/clang 无），矩阵 0 警告口径需注意（见 §5）。

## 1. 真实流程（全部经 BatchMode 免密 ssh）

```bash
# 本地打包（只含单测所需：库头、utility_test.cpp、vendored gtest）
tar czf /tmp/p57-smoke-src.tgz -C <p57> \
  src/include src/tests/unit/utility/utility_test.cpp \
  src/third_party/googletest/include src/third_party/googletest/src
# 788K；本地/远端 sha256 一致：6a53a5310e862bdff0bab5e5f8aba01a435085a096490485f7ff94cd52ce4f42

scp /tmp/p57-smoke-src.tgz honor@192.168.5.30:/tmp/p57-smoke-src.tgz     # rc=0
ssh honor@192.168.5.30 'rm -rf /tmp/cxx14-smoke57 && mkdir -p ... && tar xzf ...'
```

- `run_group.py` **没有单测试筛选参数**（argparse 只有 `--repo/--cxx/--label/--opt/--extra-flags/
  --link-flags/--jobs/--out/--json/--fail-log/--dry-run`），因此按任务备选路径**手动 g++ + gtest 链接**跑一个 TU。
- honor 真实工具链：`g++ (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0`；`uname -sm = Linux aarch64`；PRoot Ubuntu 24.04.5。

## 2. 编译/链接/运行命令与真实 rc

在 honor `/tmp/cxx14-smoke57`（`src/` 结构同仓库）执行（`GT=src/third_party/googletest`）：

| 步骤 | 命令（相对目录） | rc | 备注 |
|---|---|---|---|
| gtest-all 编译 | `g++ -std=c++98 -O2 -pthread -w -I $GT/include -I $GT -c $GT/src/gtest-all.cc -o gtest-all.o` | **0** | stderr 0 行 |
| gtest_main 编译 | `g++ -std=c++98 -O2 -pthread -w -I $GT/include -I $GT -c $GT/src/gtest_main.cc -o gtest_main.o` | **0** | stderr 0 行 |
| 单测试 TU 编译 | `g++ -std=c++98 -O2 -pthread -Wall -Wextra -pedantic -I src/include -isystem $GT/include -c src/tests/unit/utility/utility_test.cpp -o utility_test.o` | **0** | 2 条 `-Wlong-long` 警告（见 §5），非错误 |
| 链接 | `g++ -std=c++98 -O2 -pthread utility_test.o gtest-all.o gtest_main.o -o utility_test` | **0** | stderr 0 行；未用 `libs.cpp`/`-latomic` 即可链接 |
| 运行 | `timeout 180 ./utility_test` | **0** | 4 个用例全 PASS |
| 产物架构 | `file utility_test` | — | `ELF 64-bit LSB pie executable, ARM aarch64, dynamically linked, interpreter /lib/ld-linux-aarch64.so.1` |

运行输出（真实尾部）：

```text
[----------] 4 tests from Utility
[ RUN      ] Utility.pair_and_make_pair
[       OK ] Utility.pair_and_make_pair (0 ms)
[ RUN      ] Utility.pair_tuple_interface
[       OK ] Utility.pair_tuple_interface (0 ms)
[ RUN      ] Utility.piecewise_construct_available
[       OK ] Utility.piecewise_construct_available (0 ms)
[ RUN      ] Utility.index_sequence_family
[       OK ] Utility.index_sequence_family (0 ms)
[==========] 4 tests from 1 test case ran. (0 ms total)
[  PASSED  ] 4 tests.
RUN_RC=0
```

- 全程单进程（未并行、未启动矩阵/ctest）；`ELAPSED_SEC=59`（含 tar 解包 + gtest 两个依赖对象 + 单 TU 编译/链接/运行）。
- 冒烟结束后已清理远端临时目录与压缩包（`/tmp/cxx14-smoke57`、`/tmp/p57-smoke-src.tgz` 已删除，honor `/tmp` 恢复）。

## 3. 结论

- honor PRoot aarch64 上 **g++ 13.3 编译、链接、运行 gtest 测试流程正常**：单 TU 编译/链接/运行 rc 全 0，4/4 PASSED；
  产物为 aarch64 ELF，未出现 PRoot 导致的 exec/动态加载/文件系统异常。
- 未跑完整用例/矩阵；单测试足以证明 `run_group.py` 在 honor 上依赖的编译/链接/运行原语可用。

## 4. 未确认项

1. 只验证了 **utility 单 TU**（无并发/线程/fork/exec/时间/death test/动态库等路径）；
   honor 的 `concurrency`、`atomic`、`chrono`、`exception` 等重用例在 PRoot 下的行为仍待最终矩阵观察。
2. 未通过 `run_group.py` 原路径执行（其无单测试筛选参数；本次为等价手动 g++/gtest 流程）。
   矩阵时 `run_group.py` 的依赖对象（`libs.cpp`/`gtest-all`/`gtest_main`）+ 逐 TU 编译链接逻辑相同，风险主要在
   用例运行期（线程/信号/超时）。
3. gtest 1.8.1 的 `-w` 构建（本次 gtest 依赖用 `-w`，与 `run_group.py` 一致）无警告；测试 TU 的 2 条警告见 §5。

## 5. PRoot/工具链风险：g++ 13.3 的 `-Wlong-long` 警告（矩阵 0 警告口径注意）

同一 TU、同一 flags（`-std=c++98 -O2 -pthread -Wall -Wextra -pedantic`）下：

| 编译器 | 警告数 | 警告内容 |
|---|---:|---|
| honor g++ 13.3.0 | **2** | `src/include/cxx14/detail/platform/compiler/types.hpp:66:28: warning: ISO C++ 1998 does not support 'long long' [-Wlong-long]`；同文件 `:67:37` 同类 |
| honor clang++ 18.1.3 | **0** | — |
| 本机 g++ 15.2.0 | **0** | — |
| 本机 g++ 9.5.0 / g++ 4.4.7 | **0** | — |
| 本机 clang++ 22.1.2 | **0** | — |

- 该警告在 **honor g++ 13.3** 出现，而同 TU/同 flags 下 honor clang++ 18.1、本机 g++ 15.2/9.5/4.4.7、本机 clang++ 22.1 均无；
  属编译器版本差异（`types.hpp:60-70` 的 `__extension__` 在 g++ 4.4/9/15 下可抑制该 pedantic 警告，g++ 13.3 下未抑制），
  **与 PRoot 无关**（PRoot 只影响运行期系统调用，不改变编译诊断）。
- 影响：honor 的 **gcc64 组**（4 个优化档）在 `run_group.py` 每 TU 会记录 warnings≥2（`RESULT`/JSON 的 warnings 字段），
  但状态仍 PASS；若最终矩阵把“0 警告”作为硬门禁，honor gcc64 组需要先决策：
  - (a) 记录为“g++ 13.3 已知编译诊断”，矩阵报告注明（不改代码）；
  - (b) honor gcc 组加 `-Wno-long-long`（掩盖而非修复，且需说明口径）；
  - (c) 修复 `types.hpp` 的 `__extension__` 写法（需库代码变更，超出本次冒烟范围，建议另开任务评估）。
- 本次边界：**只报告，未改任何库代码/测试/矩阵脚本**。

## 6. 复现命令

```bash
ssh -o BatchMode=yes -o ConnectTimeout=10 honor@192.168.5.30 'echo ok'   # P55 已配置免密
tar czf /tmp/p57-smoke-src.tgz -C <p57> src/include \
  src/tests/unit/utility/utility_test.cpp src/third_party/googletest/{include,src}
scp /tmp/p57-smoke-src.tgz honor@192.168.5.30:/tmp/p57-smoke-src.tgz
# 远端：解包后按 §2 四条 g++ 命令依次执行；仅运行 ./utility_test 一个 TU
```

> 本任务未修改库代码/测试/CI；仅新增本报告（`docs/honor_single_test_smoke.md`）。
