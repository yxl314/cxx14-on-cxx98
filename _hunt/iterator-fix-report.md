# M-iterator 修复报告（task-31）

- 仓库/worktree：`_wt/fix-gates-iterator`，分支 **`fix/iterator`**（基于 main `d86bb70`；**未 push**，由 lead 统一推；提交见 `git log -1`）
- 依据：`_hunt/iterator-findings.md`（task-30 狩猎报告，33 配置 0 失败）；本任务按 lead 指令只改测试/契约/测试工具，**零库实现改动**
- 范围：P3-1 测试越界 UB、P3-2 契约 #14 代理 operator-> 边界、P3-3 BitRef 拷贝告警、契约 §6 两条已知差异

## 1. 修复清单

| # | 级别 | 文件 | 修复 | 回归/证据 |
|---|---|---|---|---|
| 1 | P3-1 | `tests/unit/iterator/reverse_iterator_test.cpp` | `DereferenceAndArithmetic`：`int a[5]` → `int a[8]`（`(r-2).base()==a+7` 成为合法 one-past）；`:92~:95` 负向偏移断言改用 `big[16]` 按偏移布置（`cr2+2==big+2`、`2+b2==big+2`、`r2-3==big+9`、`b2+4==big+0`），全部落在 `[big, big+16]` 内 | gcc11/gcc15 `-std=c++98 -O2/-O3 -Wall -Wextra -pedantic -Werror=array-bounds`：**0 告警**（修复前 gcc11 为 10 行/5 组）；**未关任何告警**；ctest 335/335 全绿 |
| 2 | P3-2 | `docs/test-contract/iterator.md` §1 行 14、§3、§6、§7；新增 `tests/negative/iterator/neg_reverse_iterator_proxy_arrow.cpp` | 契约 #14 边界列登记“代理引用 + 自定义 operator->”的 C++14 `&(operator*())` 硬错误语义（现代 libstdc++ `_S_to_pointer` 才支持）；负向 #4 锁定；§6 补两条已知差异（旧 libstdc++ `istream_iterator::operator->` 版本差、`tag<T>` 与宿主 std 容器互操作边界） | 负向 4/4 PASS（`tools/run_negative_tests.py --repo . --module iterator`）；探针 `_hunt/iterator/probe_proxy_arrow_cxx14.cpp`（预期失败）/`probe_proxy_arrow_std.cpp`（`std arrow=33`）|
| 3 | P3-3 | `tests/unit/iterator/oracle/iterator_util.hpp` | `BitRef` 补显式拷贝构造（C++98 无 `=default`），消除 clang `-Wdeprecated-copy-with-user-provided-copy` | clang++ `-std=c++98 -O2 -Wall -Wextra -pedantic -Werror`（gtest 以 `-isystem`）：0 告警 |
| 4 | 文档 | `docs/test-contract/iterator.md` §6 新增 #7/#8/#9 | 代理 operator-> 边界、旧 libstdc++ `operator->` 版本差、`tag<T>` 与宿主 std 容器互操作边界（均 B 类，证据/探针已登记） | `run_all` 门禁 14/14 PASS（doc_block_guard 等） |

## 2. 本机验证

| 项 | 结果 | 日志 |
|---|---|---|
| Release 构建（gcc 15.2，-j2） | **0 warning** | `_hunt/iterator/logs/build.log` |
| 全量 CTest（Release + `CXX14_ENABLE_INFRA_TESTS=ON`） | **335/335 PASS** | `_hunt/iterator/logs/ctest-335.log` |
| 零容忍门禁 `python3 tools/guards/run_all.py --repo .` | **PASS 14/14；违规 0** | 终端输出（见报告 §3 摘录） |
| 负向测试（iterator） | **4/4 PASS** | `tools/run_negative_tests.py` |
| ASan+UBSan（Debug，-fsanitize=address,undefined） | **iterator 子集 13/13 PASS，0 sanitizer 报告**；全量 6 个失败均为其他模块既有基线（container alloc-dealloc-mismatch/deque 未对齐 store + install_export_guard 环境），不在本任务 diff 范围 | `_hunt/iterator/logs/san-ctest.log`、`san-iterator.log` |
| 线索 #1 告警面（gcc11/gcc15 × C++98 × O2/O3） | **0 条 `-Warray-bounds`**（修复前 10 条） | 见 §2.1 |

### 2.1 线索 #1 前后对照

```text
修复前（g++-11 -std=c++98 -O2 -Wall -Wextra）：
  reverse_iterator_test.cpp:59/92/93/94/95 + iterator.hpp:586/608/689 → 10 行 -Warray-bounds
修复后：
  g++-11 -std=c++98 -O2/-O3 -Werror=array-bounds → rc=0，0 行
  g++    -std=c++98 -O2/-O3 -Werror=array-bounds → rc=0，0 行
```

## 3. 平台矩阵（6 平台；ubuntu22 环境 N/A）

| 平台 | 配置 | 构建 | CTest | 本模块告警 |
|---|---|---|---|---|
| localhost | gcc15 O3 64 | 0 warning | **335/335 PASS** | 0 |
| localhost | gcc15 O3 32 | rc=0 | 334/335（仅 `install_export_guard` 失败：32 位安装配置版本串 `8.1.0 (32bit)` 被 `find_package(8.1.0)` 拒绝——**既有 32 位安装门禁缺陷**，与本 diff 无关） | 0 |
| localhost | clang22 O3 64 | 0 warning | **335/335 PASS** | 0 |
| localhost | gcc11 O2 64 | rc=0 | **335/335 PASS**（38 条 warn 均为其他模块既有基线） | **0** |
| ubuntu16 | gcc5.4 O2 64 / O2 32 | rc=0 | **311/311 PASS** ×2（旧 CMake 3.5 路径注册 311 项） | **0**（17/27 条 warn 均为其他模块既有基线） |
| ubuntu16 | clang3.8 O2 64 | — | **环境 N/A**：atomic oracle 链接 `__atomic_is_lock_free` 未定义（缺 libatomic），与本 diff 无关；iterator 全部 TU `-Werror` 语法扫描 0 告警 | — |
| centos6 | gcc4.4.7 O2 64 | rc=0 | **275/275 PASS**（CMake 2.8 旧路径注册 275 项） | **0**（22 条 warn 均为其他模块既有基线） |
| centos6 | clang3.4 O2 64 | rc=0 | 275/276（仅 `platform_warn_error_guard` 失败：clang3.4 对 `cache_line.hpp` 的 `-Wconstant-logical-operand` 既有基线，与本 diff 无关） | 0 |
| macos | AppleClang O2 64 | 0 warning（iterator 目标） | **iterator 13/13 PASS**（不依赖慢速全量构建；全量矩阵构建仍在跑） | 0 |
| win11 | MSVC 19.51 x64 Release | 0 warning（iterator 目标） | unit 321/330；9 个失败全为 **infra gate**（cross_compile 探针/module_guard/negative_tests/workspace_guard_selftest/std_deps_guard/fake_green_guard/doc_block_guard/install_export_guard）——Windows 环境既有基线（task-48 范畴），iterator 测试全 PASS | **0** |
| ubuntu22 | — | — | **环境 N/A**（ssh banner 超时/不可达，团队并发矩阵占用） | — |

> 说明：①各远端 ctest 总数差异（335/330/311/275）源于旧 CMake 路径与平台条件注册的 infra 测试，非本模块问题；`-DCXX14_ENABLE_INFRA_TESTS=ON` 已由 `_matrix/run_matrix.sh` 统一传入。②**所有平台的失败项均为其他模块/平台环境既有基线**（32 位安装版本串、clang3.8 libatomic、clang3.4 warn guard、Windows infra gates），本任务 diff 仅改 iterator 测试/契约，**iterator 相关用例在全部可达平台 0 失败、0 告警**。

## 4. 变更文件

```text
tests/unit/iterator/reverse_iterator_test.cpp        # P3-1 数组/偏移
tests/unit/iterator/oracle/iterator_util.hpp         # P3-3 BitRef 拷贝构造
tests/negative/iterator/neg_reverse_iterator_proxy_arrow.cpp  # P3-2 负向 #4（新增）
docs/test-contract/iterator.md                       # #14 边界 + §3/§6/§7 同步
```

## 5. 复现命令

```bash
cd _wt/fix-gates-iterator
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DCXX14_ENABLE_INFRA_TESTS=ON
cmake --build build -j2
ctest --test-dir build -j2 --output-on-failure          # 335/335
python3 tools/guards/run_all.py --repo .                # 14/14
python3 tools/run_negative_tests.py --repo . --module iterator  # 4/4
export PATH="$PWD/_hunt/iterator/bin:$PATH"             # ssh -F 包装
bash _matrix/run_matrix.sh localhost fix-it-local-gcc15-o3-64 gcc g++ O3 64
# ASan/UBSan
cmake -S . -B build-san -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON -DCXX14_ENABLE_INFRA_TESTS=ON \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -g" \
  -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined"
cmake --build build-san -j2 && ASAN_OPTIONS=verify_asan_link_order=0 \
  ctest --test-dir build-san -j2 --output-on-failure
```
