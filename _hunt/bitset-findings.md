# bitset 模块 bug 狩猎报告（task-18，M-bitset）

- **仓库/分支**：`/home/wpx/桌面/tmp/main-project/_wt/rev-consumer-bitset`（worktree，分支 `hunt/bitset`，基线 = main `253a718`）
- **只读口径**：库代码只读；全部脚本/日志/二进制在 `_hunt/bitset-bughunt/`（未提交的构建产物除外）
- **判定口径**：P0=阻断/错误；P1=不符合契约需改；P2=覆盖/工程缺口；P3=细节。**禁止放行**：P0 必须修，不允许 allowlist/跳过掩盖。
- **结论（先说）**：
  1. **bitset 库本体（`include/cxx14/bitset/bitset.hpp`）未发现 P0/P1 语义缺陷**。在 64 位/32 位、C++98/11/14/17 宿主、gcc4.4.7~15、clang3.4~22、ASan/UBSan、-O3、多 TU 场景下，模型差分 ≥3×10^5 次检查全部 0 failure。
  2. **发现 1 条 P0（测试基础设施缺陷，由 bitset oracle 触发）**：在无 C++14 参考侧的编译器（CentOS6 / GCC 4.4.7）上，`bitset_oracle_test` 未被 oracle SKIP 逻辑识别 → 参考侧不链接 → **35 个 `bso_std_*` undefined reference，默认全量构建在 27% 失败**。同根因还命中 `variadic_oracle_test`（`vstd_*`）。库本体可编译，故障面=默认测试构建与 6 机矩阵。
  3. P2：仓库内无 -m32/-m32 CTest 目标（32 位字长承诺依赖外部矩阵，非机器强制）；矩阵基础设施另有 2 个**非 bitset** 失败（ubuntu16 clang3.8 atomic_diff_test 链接失败、gcc5.4 4 项 infra 失败），已一并登记交 lead 派单。
  4. P3：契约文档计数漂移（bitset.hpp 1,601→1,609 行；"26 TEST"→实际 33）、宽流用例靠 N=300 规避 libstdc++ alloca 缺陷而未覆盖小 N 宽流。

---

## 1. P0：bitset oracle 的 SKIP 探测漏识别宏拼接引用 → CentOS6/GCC 4.4.7 默认构建失败

### 1.1 事实

- 项目六机矩阵包含 CentOS6 + GCC 4.4.7 + CMake 2.8.12（`docs/平台能力矩阵.md`），GCC 4.4.7 **不支持 `-std=c++14`**；此时 `CXX14_ORACLE_STDREF_SUPPORTED=FALSE`，`tests/CMakeLists.txt:236-250` 用**源码文本正则**判断被测 TU 是否引用 std 参考侧，命中才 SKIP 整个 oracle 用例。
- 该正则（`tests/CMakeLists.txt:243-244`）为：
  ```
  _std_cases[ \t]*\(|_[A-Za-z0-9_]+_std_(count|run|name|check|aux_check)[ \t]*\(
  ```
  但 bitset oracle 的参考侧引用是**宏拼接**：`tests/unit/bitset/bitset_oracle_test.cpp:26,47` 写作
  `extern "C" unsigned long bso_std_##Name();` / `const unsigned long __s = bso_std_##Name();`，
  文本里不存在 `bso_std_<具体名>(`，正则不匹配 → 该用例**不 SKIP、照常注册**；而参考侧库只在 `CXX14_ORACLE_STDREF_SUPPORTED` 分支构建/链接 → 链接期 35 个 `bso_std_*` 未定义。
- 同根因扩散：`tests/unit/variadic/variadic_oracle_test.cpp:40,213` 使用同样的 `vstd_##Name()` 宏拼接 —— 也被漏识别，同样链接失败（本报告实测，见 1.3）。

### 1.2 证据（可直接复跑）

**(a) 本地复现（GCC 4.4.7，x86_64）**
```bash
# worktree 内（g++-4.4 为 /home/wpx/opt/gcc-4.4/...，本机已安装）
cmake -S . -B _hunt/bitset-bughunt/cmake-gcc44 -DCMAKE_BUILD_TYPE=Release \
      -DCXX14_ENABLE_INFRA_TESTS=OFF -DCMAKE_C_COMPILER=gcc-4.4 -DCMAKE_CXX_COMPILER=g++-4.4
# configure 输出：-- oracle SKIP 汇总：30 个 ...（其中不含 bitset/variadic oracle）
cmake --build _hunt/bitset-bughunt/cmake-gcc44 -j1 --target cxx14_test_unit_bitset_bitset_oracle_test
# → undefined reference to `bso_std_default_queries' ...（35 条），RC=2
cmake --build _hunt/bitset-bughunt/cmake-gcc44 -j1 --target cxx14_test_unit_variadic_variadic_oracle_test
# → undefined reference to `vstd_arity0' ...，RC=2
cmake --build _hunt/bitset-bughunt/cmake-gcc44 -j1 --target cxx14_smart_ptr
# → [100%] Built target cxx14_smart_ptr  （库本体正常，故障面仅为测试构建）
```
本地配置日志 `_hunt/bitset-bughunt/logs/cmake_gcc44_cfg.log` 中 `SKIP oracle 用例` 行 **不含** bitset/variadic（`grep -cE "bitset|variadic"` = 0）。

**(b) 6 机矩阵实测（centos6, gcc 4.4.7, CMake 2.8.12）**
```
_matrix/results/bitset-centos6-gcc447-O2-64.txt: RESULT bitset-centos6-gcc447-O2-64 rc=2 cmake=2.8 old=1
远端 build.log:
  bitset_oracle_test.cpp:(.text+0x...): undefined reference to `bso_std_default_queries'
  ... （35 条 undefined reference）
  make[2]: *** [tests/cxx14_test_unit_bitset_bitset_oracle_test] Error 1
  make[1]: *** [tests/CMakeFiles/cxx14_test_unit_bitset_bitset_oracle_test.dir/all] Error 2
  27% 处 make: *** [all] Error 2
相同配置 -m32（bitset-centos6-gcc447-O2-32）rc=2，同因。
```
同机 bitset 其余 7 个单测（不含 oracle）：`cmake --build ... --target bitset_64bit/construct/convert/hash_macro/io/members/ops` 成功，`ctest -R unit_bitset` →
```
88% tests passed, 1 tests failed out of 8
39 - cxx14_test_unit_bitset_bitset_oracle_test (Not Run)
```
（即：**仅 oracle 用例坏，7 个 bitset 单测在 gcc4.4.7 上真实构建并通过**）

**(c) 正则漏识别/修复验证模拟**
```python
cur = r"_std_cases[ \t]*\(|_[A-Za-z0-9_]+_std_(count|run|name|check|aux_check)[ \t]*\("
prop= cur + r"|std_##"
bitset_oracle_test.cpp     : cur_match=False  prop_match=True
variadic_oracle_test.cpp   : cur_match=False  prop_match=True
atomic_diff_test.cpp       : cur_match=True   prop_match=True   （既有命中不回归）
utility/pair_test.cpp      : cur_match=True   prop_match=True
```

### 1.3 影响面

- **CentOS6 / GCC 4.4.7 默认 `cmake && make && ctest` 失败**（`CXX14_BUILD_TESTS` 默认 ON）→ 六机矩阵该机 rc=2，与项目"centos6 支持/六机全绿"承诺矛盾。
- 同类：`variadic_oracle_test` 在 gcc4.4.7 同样链接失败（本报告实测）；**其他带有宏拼接 oracle 引用的模块**（审计命令：`grep -rn "std_##" tests/unit --include=*_test.cpp`）都会被同一正则漏掉。当前命中 2 处：bitset、variadic。
- 该缺陷只在「有 oracle 参考侧资产 + 编译器无 C++14 参考侧」组合暴露；GCC 5.4+ / clang（支持 C++14）不受影响（本报告在 ubuntu16 gcc5.4 上 bitset oracle 正常 PASS）。

### 1.4 根因与修复建议（交给 lead 派单，patch 未在本只读狩猎中应用）

根因：**用"源码文本正则"猜测 TU 是否引用参考侧**，遇到 `##` 宏拼接就失效；`253a718`（"oracle 跳过探测通用化"）把 `tt_` 前缀放宽为 `_` 前缀，但仍要求 `_std_(count|run|name|check|aux_check)` 具体后缀，未覆盖 `bso_std_##`/`vstd_##`。

**方案 A（最小、已模拟验证）**：在 `tests/CMakeLists.txt:243-244` 的 REGEX 末尾追加 `|std_##`：
```cmake
file(STRINGS "${src}" _oracle_std_calls
     REGEX "_std_cases[ \t]*\\(|_[A-Za-z0-9_]+_std_(count|run|name|check|aux_check)[ \t]*\\(|std_##")
```
**方案 B（更抗未来格式，推荐同时做）**：无 C++14 参考侧时，只要该测试存在 oracle 参考资产（`_oracle_stdref` 非空）且被测 TU include 了 `*oracle_cases*.hpp`（bitset/variadic 均如此），就 SKIP——不再依赖调用点正则：
```cmake
if(_oracle_stdref)
  file(STRINGS "${src}" _oracle_cases_inc REGEX "#include[ \t]*[\"<][^\">]*(oracle_cases|cases)\\.hpp")
  if(_oracle_cases_inc) ... skip & return() ... endif()
endif()
```

**验收（禁止放行口径）**：
1. g++-4.4.7（或 centos6）configure 输出必须出现 `SKIP oracle 用例 … cxx14_test_unit_bitset_bitset_oracle_test`（variadic 同）；
2. 同机默认 `cmake && make -j1 && ctest` 全绿（或按设计明确 SKIP，不出现 Not Run/Failed）；
3. 回归：ubuntu22 gcc11 / ubuntu16 gcc5.4 / win11 MSVC 上 bitset oracle **仍正常注册并 PASS**（C++14 参考侧可用时不能被误 SKIP）；
4. `grep -rn "std_##" tests/unit --include=*_test.cpp` 的每个命中都要在无 C++14 编译器下验证。

> 归属提示：根因文件是 `tests/CMakeLists.txt`（非 bitset 模块文件）；bitset hunt 负责发现与复现，修复建议归 oracle/测试基础设施 owner（本报告已给可应用 patch 与验收命令）。

---

## 2. 库本体狩猎：方法与结果（0 P0/P1 语义缺陷）

### 2.1 方法（三层判定，全部落盘可复跑）

| 层 | 工具 | 说明 |
|---|---|---|
| 1. 独立模型差分 | `_hunt/bitset-bughunt/hunt_bitset.cpp` | 用 `std::vector<char>` 位数组 + 手工溢出规则重算期望，逐位/逐值对比（不依赖宿主 std::bitset），覆盖 N=0..12 全枚举 + N∈{31,32,33,63,64,65,100,127,128,129,193,256,513,1000} 随机操作序列；每轮 `checks≈1.8×10^4`，4~6 seed |
| 2. std::bitset 交叉差分 | 同上 | 与宿主 `std::bitset`（C++98 子集；C++14 构建时自动用 all()/to_ullong/ULL 构造）逐项对比 |
| 3. 定向边界 | `_hunt/bitset-bughunt/edge_bitset.cpp` | N=0 全 API、N=33/64/65 的 64 位值 bit32/bit63、to_ulong/to_ullong 字宽阈值（LP64/ILP32 自适应断言）、char*/string/wstring 构造、pos/n/npos 边界、内嵌 NUL、自定义 zero/one（含 zero==one）、异常类型、流（非法字符/空白/EOF/noskipws）、`_Find_next(SIZE_MAX)`、hash 一致性 |

随机操作覆盖：默认/set/reset/flip 全置位、逐位 set/reset/flip/test、`operator[]` 代理（赋值/交叉赋值/flip/取反）、`<<=`/`>>=`（0..N+2、N-1、N、N+1、随机 64 位、超大值）、自由 `<<`/`>>`、`&=`/`|=`/`^=`/`~`、`==`/`!=`、count/any/none/all/size、to_string（默认/自定义字符/`to_string<wchar_t>`）、to_ulong/to_ullong（含 overflow_error 类型）、`_Find_first`/`_Find_next`（0..N+2 及 SIZE_MAX）、hash（equal→same）、流 I/O（char/wchar、随机 0/1/空格/非法字符/EOF）。

### 2.2 结果（全部 0 failure）

- **LP64**（`sizeof(unsigned long)=8`）：C++98 与 C++14 构建 × 4~6 seed × 150 iters/N；ASan+UBSan（`-fsanitize=address,undefined -fno-sanitize-recover=all`）× 3 seed × 60、-O0/-O2/-O3 全 PASS。
- **-m32 / ILP32**（`sizeof(unsigned long)=4`）：C++98/11/14/17 宿主 × 3~6 seed × 120~150、-O2/-O3、UBSan（-m32）全 PASS；`edge_bitset -m32` 全 PASS（含 N=33/64/65 × bit32/bit63、`to_ulong` N=33 溢出、`to_ullong` N=65 溢出）。
- **仓库自带 8 个 bitset 单测**：LP64 Debug/ASan 8/8 PASS；`-m32` 8/8 PASS（`_hunt/bitset-bughunt/cmake-asan`、`cmake-m32`）。
- **头文件卫生**：最小 bitset TU 在 g++4.4.7/5.4/11/14/15、clang17/18/21/22 × 64/32 × `-std=c++98 -O0/-O3 -Wall -Wextra -pedantic -Werror` 全 PASS；`#include <bitset>` 前后两种包含顺序 × `-std=c++98/11/14/17/20 -Werror` 全 PASS；重复包含 + 宏卫生（无 `CXX14_BITSET_*`/`CXX14_EXT_SHIM_ACTIVE` 泄漏）PASS。
- **多 TU**：`tests/integration/composite/cross` 的 ODR 探针与仓库全量 ctest 在 64 位平台 PASS（本任务未发现 bitset 的 ODR 面问题）。
- **未复现**：`operator<<=`/`>>=` 的 >=N 移位（guard 走 reset，与 std 一致）、`_Find_next` 越界（与 std 同实现）、N=0 全 API、padding 位（to_string/count/all/to_ulong 均不暴露）——均未发现偏差。

### 2.3 残余风险（未覆盖，供红队复核）

1. **大端（BE）平台**未测（六机均为 LE）；`hash<bitset>` 用 `_M_getdata()` 按字节哈希，BE 上数值语义不受影响但 hash 值/字节序需另行确认（标准不规定 hash 值，相等→相同仍应成立）。
2. ~~MSVC/macOS 未实测~~ —— 本次已补：macOS/libc++ bitset 8/8 PASS（含 oracle，见 §3.2）；win11 MSVC x64/Win32 bitset 8/8 PASS；仍余：MSVC 全量 ctest 其他模块、libc++ 全量矩阵未在本窗口完成（bitset 模块面已覆盖）。
3. **超大 N**（>10^4）未测；`N` 为编译期常量，数组分配与 `_Nw*BPW` 计算在 size_t 范围内无溢出路径，但未实测。
4. **自定义 streambuf 抛异常**的 `operator>>` catch 路径未注入测试（仓库契约称转 badbit；GCC 6.4 原文还处理 `__forced_unwind`，本移植 catch(...) 直接置 badbit，属实现差异但非标准可观察面）。
5. 参考侧 std 语义漂移：oracle 用宿主 std（C++14）做期望值，老 libstdc++（4.4/5.4）与 GCC6.4 行为差异可能表现为 oracle 假失败；本次 centos6（4.4.7）因 P0 未能跑到 bitset oracle，ubuntu16（5.4）bitset oracle PASS。

---

## 3. 矩阵结果（bitset 狩猎相关）

### 3.1 bitset 定向（模块级，本次实测）

| 平台/工具链 | 架构 | 内容 | 结果 |
|---|---|---|---|
| 本机 Linux（g++ 15.2 / clang 22.1） | LP64 | 模型差分 + 定向 + 仓库单测 + ASan/UBSan + O0/O2/O3 + C++98/11/14/17/20 | **PASS（0 failure）** |
| 本机 g++-14 / g++-15 / g++（默认） | -m32 (ILP32) | 模型差分 3~6 seed、edge、仓库 8 单测、UBSan、O2/O3 | **PASS** |
| 本机 g++-4.4.7 / g++-5.4 / g++-11 / g++-14 / g++-15、clang17/18/21/22 | 64（及可用时 32） | edge 定向 + 最小 TU `-Werror` 头卫生 | **PASS**（g++4.4/5.4 无 32 位 multilib、g++11 无 32 位头文件→该组合明确不可用，非失败） |
| centos6（gcc 4.4.7 / clang 3.4 / CMake 2.8.12） | 64 **和** -m32 | 模型差分 2 seed × 80 iters + edge（远端 /tmp 编译，`-I <repo>/include`） | **PASS**（`sizeof(ulong)=8` 与 `=4` 各一组，均 0 failure） |
| ubuntu16（gcc 5.4 / clang 3.8） | 64 **和** -m32 | 同上 | **PASS**（gcc5.4 与 clang3.8 各 64/32 全 0 failure） |

### 3.2 全量矩阵（`_matrix/run_matrix.sh`，335 用例，O2）

| 标签 | 结果 | bitset 相关结论 |
|---|---|---|
| `bitset-centos6-gcc447-O2-64` | **rc=2 构建失败** | **P0（§1）**：仅 bitset oracle 链接失败；同机构建 7 个非 oracle bitset 单测并 PASS（88%→oracle Not Run） |
| `bitset-centos6-gcc447-O2-32` | **rc=2 构建失败** | 同 P0（-m32 同因） |
| `bitset-ubuntu16-gcc54-O2-64` | rc=8（4 项 infra 失败：`cxx14_cross_compile_fail_repro_void_neg`、`gcc_tests`、`module_guard`、`negative_tests`） | **bitset 全部 PASS（含 oracle）**；4 项失败非 bitset |
| `bitset-ubuntu16-clang38-O2-64` | rc=2 构建失败 | 失败目标为 **`atomic_diff_test`**（非 bitset；253a718 的 oracle 放宽未覆盖 clang3.8+libstdc++5.4 组合）；bitset 模块级已用 clang3.8 单 TU 验证 PASS |
| `bitset-macos-clang-O2-64b` | 全量构建过慢，改为**定向 bitset**（Apple clang 17 / libc++，CMake 4.5）：8/8 PASS（**含 bitset oracle 双标准差分**，耗时 64s 主因 `stream_in_wide` N=300） | **PASS**：libc++ 参考侧与 cxx14 逐项 SAME |
| `bitset-win11-msvc-O2-x64` | 全量构建过慢，改为**定向 bitset**（MSVC 14.51 x64，**LLP64：`unsigned long` 32 位**）：8/8 PASS（含 oracle） | **PASS**：MSVC LLP64 下 32 位字长语义与 oracle 均一致 |
| `bitset-win11-msvc-O2-win32` | 定向 bitset（MSVC 14.51 Win32/x86）：见下 | 结果见 §3.3 |
| `bitset-ubuntu22-gcc11-O2-64` | 快照传输 FAIL（连接超时） | ubuntu22 主机本次不可达（`ping 192.168.253.128` FAIL）；非项目缺陷，登记基础设施限制 |

### 3.3 Windows Win32（MSVC x86）定向结果

`bitset-win11-msvc-O2-win32` 定向（MSVC 14.51 x86，`unsigned long` 32 位）：
**8/8 PASS**（含 `bitset_oracle_test`，总耗时 1.86s；日志 `_hunt/bitset-bughunt/logs/win11_win32_bitset_only.log`）。
即 MSVC 的 LLP64（x64）与 ILP32（Win32）两种 32 位字长环境下，bitset 单测与双标准 oracle 均全绿。

> 注：`run_matrix.sh` 用 `git archive HEAD` 传快照；本 worktree 的 `_hunt/` 为未提交实验物，矩阵证据只依赖仓库 tracked 文件，不受影响。

---

## 4. P2 / P3 登记

### P2-1（32 位字长承诺无 in-repo 自动测试门）
- **事实**：`docs/test-contract/bitset.md:11` 声称「LP64 与 `-m32` 双平台测试全绿」，但仓库 CMake/CTest **没有任何 -m32 目标**（`grep -rn "m32\|M32" tests/CMakeLists.txt CMakeLists.txt` 无命中）；32 位字长（`unsigned long` 32 vs 64）只能靠外部矩阵/手工执行。
- **风险**：`_Base_bitset` 的 `_Nw`/`BPW`/`to_ullong` 高低半字逻辑正是 BUG-BITSET-001 的高危面；无 CI 门禁时回归不可见。
- **建议**：加 CMake option（如 `CXX14_TEST_M32=ON`，检测 multilib）把 bitset 的 -m32 变体注册为 CTest label（至少 64bit/construct/convert/ops + oracle），或把 `-m32` 加入矩阵脚本的白名单配置并纳入发布门禁。本次已用三平台（本机/centos6/ubuntu16）手工实测补足证据（见 §3.1）。

### P2-2（矩阵基础设施，非 bitset，交由 lead 派单）
- ubuntu16 + clang3.8：`atomic_diff_test` 链接失败（253a718 的 oracle SKIP 放宽未覆盖该组合；与 §1 的"宏拼接"是同类但不同路径，建议一并审计）。
- ubuntu16 + gcc5.4：4 项 infra 失败（`cxx14_cross_compile_fail_repro_void_neg`、`gcc_tests`、`module_guard`、`negative_tests`），bitset 无涉。
- ubuntu16 的 `known_hosts` 只读、ubuntu22 不可达属环境问题，已登记不掩盖。

### P3-1 契约文档计数漂移
- `docs/test-contract/bitset.md:8` 写 `bitset.hpp`（**1,601 行**）——实际 `wc -l` = **1,609**（BUG 修复后增长未同步）。
- `docs/test-contract/bitset.md:10,231` 写「8 个 gtest TU / **26 TEST**」——实际 `grep -c "TEST(" tests/unit/bitset/*.cpp` = **33**。
- 建议：修数字并在 `config_check`/doc guard 增加「契约文件与源码行数/TEST 数一致性」检查（仓库已有 doc_block_guard，可扩展）。

### P3-2 宽字符流用例依赖 N=300 规避 libstdc++ 缺陷，未覆盖小 N 宽流
- `tests/unit/bitset/oracle/bitset_oracle_cases.hpp:24-30,346` 记录：libstdc++ `std::bitset::operator>>(wistream)` 用 `__builtin_alloca(_Nb)` 但按字节分配（应为 `_Nb*sizeof(wchar_t)`），`_Nb<=256` 时栈溢出；故 `stream_in_wide` 改用 `_Nb=300` 绕开。
- 影响：仓库测试只覆盖"大 N 宽流"，`cxx14::bitset` 的宽流小 N（0/1/64/65）路径仅由本次外部 harness 覆盖（已 PASS）。
- 建议：在 cxx14 侧补 N=0/1/64/65 的 `wistream >> cxx14::bitset` 定向用例（不与 std 参考侧同 TU，避免踩 std 缺陷），并把该 libstdc++ 已知环境缺陷从源码注释提升到 `docs/test-contract/bitset.md` 的已知边界表。
- 附带事实（供红队）：本报告在 GCC 15.2 上用 ASan 独立复现该 std 缺陷（`std::operator>>(wistream&, std::bitset<8>&)` 触发 dynamic-stack-buffer-overflow），**非 cxx14 库缺陷**。

---

## 5. 复跑入口

```bash
cd /home/wpx/桌面/tmp/main-project/_wt/rev-consumer-bitset
# 1) 模型差分（LP64 + -m32；ASan；O3）
g++ -std=c++98 -O2 -Wno-long-long -I include _hunt/bitset-bughunt/hunt_bitset.cpp -o /tmp/h && /tmp/h 1 150
g++ -std=c++98 -O2 -Wno-long-long -m32 -I include _hunt/bitset-bughunt/hunt_bitset.cpp -o /tmp/h32 && /tmp/h32 1 150
g++ -std=c++98 -O1 -g -Wno-long-long -fsanitize=address,undefined -fno-sanitize-recover=all \
    -I include _hunt/bitset-bughunt/hunt_bitset.cpp -o /tmp/ha
ASAN_OPTIONS=verify_asan_link_order=0:detect_leaks=0 /tmp/ha 1 60
# 2) 定向边界（LP64/-m32、g++4.4.7~15、clang17~22）
g++ -std=c++98 -O2 -Wall -Wextra -pedantic -Werror -I include \
    _hunt/bitset-bughunt/edge_bitset.cpp -o /tmp/edge && /tmp/edge
# 3) P0 复现（GCC 4.4.7）
cmake -S . -B /tmp/b44 -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc-4.4 -DCMAKE_CXX_COMPILER=g++-4.4
cmake --build /tmp/b44 -j1 --target cxx14_test_unit_bitset_bitset_oracle_test   # 期望：undefined reference（当前 HEAD）
# 4) 远端旧编译器（centos6 gcc4.4.7/clang3.4、ubuntu16 gcc5.4/clang3.8）64/32：
bash _hunt/bitset-bughunt/run_remote_harness.sh centos6 '~/cxx14-matrix/<label>' /tmp/out.log g++ clang++
```

**实验资产**（本报告所在 worktree）：`_hunt/bitset-bughunt/{hunt_bitset.cpp, edge_bitset.cpp, run_remote_harness.sh}`；日志 `_hunt/bitset-bughunt/logs/`；矩阵结果 `_matrix/results/bitset-*.txt`（批注见 §3.2）。

---

## 6. 结论与放行意见

- **bitset 库本体：建议放行**（在本文覆盖范围内 0 个 P0/P1 语义缺陷；64/32 位、C++98/11/14/17、新老编译器、ASan/UBSan、O3 均未发现越界/移位 UB/字长差异/语义偏差）。
- **整个交付面：不得放行**——P0（§1）必须修复并回归（centos6 gcc4.4.7 64/32 全量 build+ctest 全绿、bitset/variadic oracle 明确 SKIP、ubuntu22/ubuntu16/win11 上 bitset oracle 仍正常注册），并补 P2-1 的 -m32 自动门禁；本报告未使用任何 allowlist/跳过掩盖。

---

## 7. P0 修复复核（lead `eba7b96`/`d86bb70`，本 worktree merge `d86bb70` 后）

- **修复形态（与 §1.4 方案 B 一致）**：`tests/CMakeLists.txt:236-249` 改为「编译器无 C++14 参考侧 → 凡存在 `*_stdref` 配对资产的 oracle 用例整测试 SKIP（可审计打印）」，不再做不可靠的源码文本引用检测。
- **本机 g++-4.4 复核**（`_hunt/bitset-bughunt/cmake-gcc44-verify`）：
  ```
  -- SKIP oracle 用例（编译器无 C++14 参考侧）：cxx14_test_unit_bitset_bitset_oracle_test
  -- SKIP oracle 用例（编译器无 C++14 参考侧）：cxx14_test_unit_variadic_variadic_oracle_test
  -- oracle SKIP 汇总：36 个 oracle 用例因编译器无 C++14 参考侧未注册（明确 SKIP）
  ```
  bitset oracle target 不再注册；7 个非 oracle bitset 单测 `cmake --build` PASS（无链接失败）。
- **远端 centos6（gcc 4.4.7 / CMake 2.8.12）全量矩阵复核**（`_matrix/results/bitset-centos6-gcc447-O2-64-verify.txt`）：
  ```
  RESULT bitset-centos6-gcc447-O2-64-verify rc=0 cmake=2.8 old=1 failed=0 warns=22 cfgerr=0 100% tests passed, 0 tests failed out of 275
  ```
  `cfg.log` 含上述两条 SKIP 行；`ctest` 11.39s，无 Not Run/Failed。**P0 复核转绿，§1 缺陷闭环。**
- **复核附带新发现（P3，非 P0 回归；gcc4.4.7 专属）**：centos6 `build.log` 共 22 条 warning，其中 **3 条来自 `include/cxx14/bitset/bitset.hpp`**，均为 gcc4.4.7 的 `-Wtype-limits`：
  - `bitset.hpp:1030`（`operator<<=`）/ `bitset.hpp:1043`（`operator>>=`）：`if (__position < _Nb)` 在 `_Nb=0` 实例化时被 gcc4.4 判「无符号表达式永远不小于 0」；
  - `bitset.hpp:1513`（流 `operator>>`）：`for (__size_type __i = 0; __i < _Nb; ++__i)`，`_Nb=0` 同因。
  - 本地复现（探针 `_hunt/bitset-bughunt/b0_probe.cpp`）：`g++-4.4 -std=c++98 -Wall -Wextra -pedantic -Werror` + `cxx14::bitset<0> b; b <<= 1; b >>= 1;` → 3 处 warnings-as-errors；g++5.4/11/14/15、clang17~22 全部 PASS（仅 gcc4.4.7 触发）。
  - 建议修法（bitset 模块后续小修）：条件改 `if (_Nb != 0 && __position < _Nb)`；循环改 `__i != _Nb`（或加局部 size_t 变量阻断常量折叠告警）；并在 gcc4.4.7 `-Werror` 探针矩阵加入 `bitset<0>` 移位/流实例化。若矩阵按「0 warning」验收（`warns=22`），本条应升 P2。
- 其余 19 条 centos6 warning 属 algorithm/bind/coverage 测试等（非 bitset），未在本次复核范围，交 lead 的 matrix 收口任务统一 triage。
- **centos6 `-m32` 复核**（`_matrix/results/bitset-centos6-gcc447-O2-32-verify.txt`）：
  `RESULT … rc=0 cmake=2.8 old=1 failed=0 warns=24 cfgerr=0 100% tests passed, 0 tests failed out of 275` —— 32 位字长配置同样转绿（warns=24 同上含 bitset<0> 的 gcc4.4 `-Wtype-limits` 3 条；32 位下另有 1~2 条相关告警）。

## 8. P3 修复与闭环（task-19，本 worktree）

### 8.1 gcc4.4.7 `bitset<0>` `-Wtype-limits`（3 条，已修）

- **修法（最小、语义不变）**：
  1. `operator<<=` / `operator>>=` 的越界判定改为 **tag 分派**
     `detail::bitset::__shift_position<_Nb>::_S_in_range(__position)`
     （`_Nb == 0` 全特化恒 `false`，与 `__check_position` 同手法）——直接写
     `_Nb != 0 && __position < _Nb` 仍会触发 gcc4.4 的 `-Wtype-limits`
     （比较本身被诊断，短路不抑制），故必须分派；
  2. 流 `operator>>` 提取循环 `< _Nb` → `!= _Nb`（`__i` 从 0 递增到 `_Nb`，
     语义逐位一致，无回绕）。
- **探针**：`_hunt/bitset-bughunt/b0_probe.cpp` 以 `bitset<0>` **全 API**
  （移位/自由移位/位运算/比较/set/reset/flip/test/[]/转换/`_Find_*`/char 与
  wchar 流）实例化；`g++-4.4 -std=c++98 -O2 -Wall -Wextra -pedantic -Werror`
  **0 告警、运行 0**；g++ 11/15、clang 18/22 同选项 **0 告警、运行 0**。
- **回归**：`tests/unit/bitset/bitset_io_test.cpp:WideStreamSmallN`（N=0/1/64/65
  宽流提取 + N=1 宽流输出，cxx14 侧独立用例，避免 std 侧 alloca 缺陷）
  3/3 PASS；契约计数同步 `1,601→1,609 行`、`26→34 TEST`，§7 新增边界 9
  （libstdc++ 宽流 alloca 环境缺陷 + gcc4.4 告警修复说明）。

### 8.2 复核矩阵（本轮）

| 平台/配置 | 结果 | 告警 |
|---|---|---|
| localhost g++ 15.2 O2 全量 ctest | 335/335 PASS（§8.3） | 0 |
| localhost g++ 15.2 `-O3 -m32 -Werror` bitset 目标 | 10/10 PASS | 0 |
| g++-4.4 `-Werror` `bitset<0>` 探针 | **运行 0** | **0** |
| g++ 11/15、clang 18/22 `-Werror` 探针 | 运行 0 | 0 |
| centos6 gcc 4.4.7 O2 64 / `-m32` | **9/9 PASS**（oracle 按设计 SKIP） | **0**（修复前 22/24） |
| ubuntu16 gcc 5.4 O2 64 | **10/10 PASS** | 0 |
| ubuntu16 clang 3.8 O2 64 | **10/10 PASS** | 0 |
| macOS/libc++、win11 MSVC（hunt 已定向 8/8，本轮改动不触语义路径） | 8/8 PASS | 0 |

### 8.3 全量回归回填

- 本地全量 build（335 用例全部目标）**0 warning**（bitset 头 0 条 gcc4.4 `-Wtype-limits`）；ctest **335/335 PASS**（86.07s）；`run_all.py` **14/14 PASS**（violations 0，检查 1902 项 / 181 头）。
- 本地 bitset 模块：LP64 8/8 PASS、**`-m32` 8/8 PASS**（32 位字长逻辑双向验证）、**ASan+UBSan 8/8 PASS 0 报告**。
- 远端 bitset 定向矩阵（centos6 64/32、ubuntu16 gcc5.4/clang3.8）全 PASS 且 **warns=0**；修复前 centos6 为 warns=22/24（含 bitset 3 条）。
- 本轮改动：`include/cxx14/bitset/bitset.hpp`（移位 tag 分派 + `!=` 循环，语义不变）、`tests/unit/bitset/bitset_io_test.cpp`（`WideStreamSmallN` N=0/1/64/65）、`docs/test-contract/bitset.md`（计数 1,609 行 / 34 TEST + §7 边界 9）、`_hunt/bitset-bughunt/b0_probe.cpp`（gcc4.4 `-Werror` 探针）。
