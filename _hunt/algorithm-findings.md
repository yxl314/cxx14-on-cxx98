# 狩猎报告 M-algorithm（task-14）

- **仓库**：`cxx14-on-cxx98`，基线 main `253a718`，工作分支 `hunt/algorithm`（git worktree `_wt/rev-build-algorithm`，不改主检出）
- **范围**：`include/cxx14/algorithm/`（algorithm.hpp 2727 行 + numeric.hpp）、`tests/unit/algorithm/`（18 个 gtest TU + oracle 双标准差分）、`tests/negative/algorithm/`
- **方法**：std 双标准差分（自建 43 场景随机语料，实测比较次数 **1,163,201** ≫ 1e5）＋ ASan/UBSan ＋ -m32 ＋ O3/FORTIFY/-Werror ＋ 6 平台编译器矩阵（本机 gcc15/clang22、ubuntu22 gcc11/clang14、ubuntu16 gcc5.4/clang3.8、centos6 gcc4.4.7/clang3.4、macOS Apple clang17、win11 MSVC 19.51）＋ 迭代器类别编译矩阵 ＋ 异常安全/LSan ＋ cpd_guard/clang-tidy 静态检查
- **允许放行/白名单**：无。以下每条均给出最小复现命令与实测输出。

## 0. 结论摘要

| 级别 | 数量 | 条目 |
|---|---|---|
| P0 | 0 | — |
| P1 | 2 | **BUG-ALGO-001**：`cxx14::inplace_merge` 双向迭代器编译失败（algorithm 模块真实缺陷，A 类契约违背）<br>**INFRA-L10-RESIDUAL**：无 C++14 平台 oracle SKIP 探测漏网（跨模块基础设施，阻塞 centos6 全量矩阵） |
| P2 | 1 | **L-7**：`tests/unit/algorithm/edge_cases_test.cpp:464 -Wmaybe-uninitialized`（测试侧，编译器假阳性路径；给出根治修法） |
| P3 | 3 | 契约文档未覆盖双向迭代器用例（随 P1 修复补齐）；L-5 `-Warray-bounds` 跨模块关联（iterator，归 task-30）；`shuffle` 引擎接口等 B 类差异经实测确认非缺陷 |

**algorithm 模块本体：1 条真实缺陷（P1 编译级）**；差分/UB/32 位/多编译器矩阵未发现语义级（值级）缺陷；异常安全无泄漏；无越界/UB 报告。矩阵侧 110 个「平台×编译器×优化×位数」配置全 PASS，1 个编译期缺陷组合 FAIL（即 P1-1）。

---

## 1. P1-1 ｜ BUG-ALGO-001：`cxx14::inplace_merge` 对双向迭代器（std::list 等）编译失败

### 事实
`std::inplace_merge`（[alg.merge]）要求 **BidirectionalIterator**；`std::list<int>` 是标准合法用法。cxx14 的公开 `inplace_merge` 在双向迭代器上**模板实例化即编译失败**：底层 `__move_merge_backward`（`include/cxx14/algorithm/algorithm.hpp:1898-1930`）使用了 `*(__last1 - 1)` / `*(__last2 - 1)` 这种**随机访问运算**，双向迭代器没有 `operator-(int)`。

### 最小复现（repo 外探针；4 个编译器全部失败）
```cpp
// repro_inplace_merge_bidir.cpp
#include <list>
#include <cxx14/algorithm/algorithm.hpp>
int main() {
    std::list<int> l;
    l.push_back(0); l.push_back(1); l.push_back(2); l.push_back(3);
    std::list<int>::iterator mid = l.begin(); ++mid; ++mid;
    cxx14::inplace_merge(l.begin(), mid, l.end());   // 标准合法：list 为双向迭代器
    return 0;
}
```
```bash
# 预期：编译并运行通过（同用例 std::inplace_merge 基线 PASS：输出 "0 1 2 3"）
g++ -std=c++98 -I include repro_inplace_merge_bidir.cpp
# 实际（gcc 15.2）：
#   include/cxx14/algorithm/algorithm.hpp:1913: error: no match for 'operator-'
#     (operand types are 'std::_List_iterator<int>' and 'int')
#   algorithm.hpp:1916: error: no match for 'operator-' ...
```
**编译器矩阵（全部失败，同一根因）**
| 编译器/平台 | 结果 | 关键诊断 |
|---|---|---|
| gcc 15.2（本机） | 编译失败 | `algorithm.hpp:1913/1916: no match for 'operator-'` |
| gcc 11.4（ubuntu22） | 编译失败（`-Wall -Wextra -pedantic` 下同） | 同左 |
| clang 22（本机） | 编译失败 | 实例化链 `inplace_merge → __inplace_merge → __merge_adaptive → __move_merge_backward`（algorithm.hpp:1949/2113/2121） |
| MSVC 19.51（win11，`/std:c++14 /EHsc /utf-8`） | 编译失败 | `algorithm.hpp(1913): error C2678: 二进制"-"没有找到接受"_BidirectionalIterator1"类型左操作数的运算符` |
| gcc 4.4.7 / 5.4、clang 3.4/3.8、Apple clang17 | 同一模板代码，未单独重复跑（无条件随机访问运算必然同样失败；编译期缺陷与平台无关） | — |

### 根因假设
移植 GCC 6.4 `bits/stl_algo.h` 时把参考实现的 **`__move_merge_adaptive_backward`（双向安全，`--__last1/--__last2` + 空半区提前返回）** 改写成了 `__move_merge_backward`，并引入 `__last - 1` 形式（见 `third_party/gcc-6.4/include/c++/6/bits/stl_algo.h:2323-2360` 原始对照）。GCC 6.4 原文完全按双向迭代器书写，无 `- 1`。该函数仅在 `__merge_adaptive` 的 `__len2 <= __buffer_size` 分支被实例化，但**模板函数体在实例化期即整体检查**，所以只要用双向迭代器调用 `inplace_merge` 就必然触错（无论运行期走哪条分支）。
`docs/test-contract/algorithm.md:90` 把 `inplace_merge` 登记为 **A 类（语义与 C++14 一致）**，而「测试证据」列（merge_minmax_permutation_test、edge_cases_test、complexity_test、moveonly_stable_modify_test）**全部只用随机访问迭代器**，因此 A 类承诺中的双向迭代器路径从未被编译覆盖——这是缺陷能存活的原因。

### 建议修法（修复任务应采纳）
1. **忠实移植参考实现**：`__move_merge_backward` 内改用 `--__last1; --__last2;` 预减形式（并补 `__first1==__last1` / `__first2==__last2` 的提前返回，与 GCC 6.4 一致）。
   - 随机访问路径：语义不变、比较/搬移次数相同；对随机访问迭代器 `--it` 与 `it-1` 等价（前者通常更便宜），**无性能回归**；
   - 双向路径：从「不可编译」变为可用（走 `_Temporary_buffer` 缓冲分支；缓冲分配失败时仍回退 `__merge_without_buffer`，O(n log n) 比较、O(1) 额外空间）。
2. **回归测试（禁止白名单）**：`tests/unit/algorithm/inplace_merge_bidir_test.cpp`：
   - `std::list<int>` 与 `cxx14::list<int>`（双向）两有序半区 `inplace_merge`，断言结果稳定有序；
   - 复用本报告的自定义 `BidirIter` 探针（可放进 tests 的 oracle/校验资产）；
   - 建议加入 `tests/negative/algorithm/` 一个「编译通过即 FAIL」的门禁？不需要——本用例是正向用例（必须编译并运行）。
3. **契约同步**：`docs/test-contract/algorithm.md:90` 的「边界/测试证据」列补「双向迭代器（std::list）：编译 + 运行」；同文件 `:172` 的 C 类「`__merge_backward` 左区间为空防御」描述与参考实现 early-exit 相关，做上述修改时一并校准（不是放行，而是让 C 类描述与真实代码一致）。

---

## 2. P1-2 ｜ INFRA-L10-RESIDUAL：无 C++14 平台 oracle SKIP 探测仍有漏网（阻塞 centos6 全量矩阵）

### 事实
lead 已修 L-10（`tests/CMakeLists.txt` 跳过探测扩展为 `_std_cases(` 或 `tt_*_std_(count|run|name|check)(`）。但在 **centos6（gcc 4.4.7，无 C++14）** 上跑全量矩阵时，构建在 27% 失败，`bitset_oracle_test` 链接失败，undefined reference 全部形如 `bso_std_*`（35 个）。这正是 L-10 同类漏网：
- 跳过逻辑对「测试 TU 源文件」做**文本匹配**，但 `bso_std_*` 的引用写在被 include 的 `tests/unit/bitset/oracle/bitset_oracle_cases.hpp` 里，测试 .cpp 源码中不出现；
- 参考侧 C-API 的命名并不统一：`bso_std_*`（bitset）、`it_diff_std_*`（iterator）、`mv_diff_std_*`（move）、`atomic_diff_std_*`（atomic）、`cxx14_oracle_{lock,enums,thread_id}_cases/count`（concurrency，注意没有 `_std_` token）——都不是 `tt_*_std_(count|run|name|check)` 形式；
- 本仓扫描（非 oracle 目录、且有对应 `<stem>_stdref.cpp>` 的测试 TU）：**3 个 concurrency TU** 直接不匹配；bitset 等经 include 引用的 TU 也漏网（以 centos6 链接错误为准）。

### 证据
```text
# centos6（gcc 4.4.7）全量矩阵 build.log：
[ 27%] Building CXX object .../bitset_oracle_test.cpp.o
bitset_oracle_test.cpp:(.text+0x2ea3): undefined reference to `bso_std_to_ullong_hi'
...（35 个 bso_std_* 未定义）
collect2: ld returned 1 exit status
make[2]: *** [tests/cxx14_test_unit_bitset_bitset_oracle_test] Error 1
```
```python
# 本仓扫描结论：algorithm 模块自身两个 oracle TU 已被新正则覆盖（complexity_test / oracle_diff_test → 0 漏网）；
# 其它模块漏网：tests/unit/concurrency/{concurrency_enums,concurrency_lock,concurrency_thread_id}_test.cpp
#   引用 cxx14_oracle_*_cases/count（不匹配正则）；bitset/iterator/move/atomic 经 include 引用 *_std_*（文本扫描不可见）
```

### 影响
centos6（el6，项目重点支持平台之一）上 `BUILD_TESTING=ON` 的**全量构建/矩阵无法完成**（库本体构建不受影响）；「6 平台 × 编译器 × 优化 × 位数全通过」因此在 centos6 维度被基础设施阻塞，而不是 algorithm 模块失败。

### 建议修法（基础设施任务）
1. 跳过判据改为「递归扫描测试 TU 的引号 include（复用 `tests/CMakeLists.txt` 里 `cxx14_test_uses_win32_emulation` 已有的 include 递归工具）」，或
2. 更稳妥：对「存在 `<stem>_stdref.cpp` 参考侧的测试」在 `CXX14_ORACLE_STDREF_SUPPORTED=FALSE` 时**直接跳过整测试**（参考侧不存在就必不能链接），不需要猜符号名；
3. 若保留文本探测：正则放宽为 `[A-Za-z0-9_]+_(std|oracle)_[A-Za-z0-9_]+` 并同时扫描 `.hpp/.inc`；
4. 验收：centos6 `cmake -DBUILD_TESTING=ON` + `make -j2` + `ctest` 全量 PASS（oracle 用例显式 SKIP，公开矩阵仍注册）；ubuntu16/ubuntu22 回归不退化。

---

## 3. P2-1 ｜ L-7：`tests/unit/algorithm/edge_cases_test.cpp:464` 的 `-Wmaybe-uninitialized`

- **事实**：lead 平台矩阵（ubuntu22 gcc 11.4 `-O2 -Wall -Wextra -pedantic`）在该测试报 5 条 `-Wmaybe-uninitialized`（`hay`）。该测试 `int hay[8]; int nee[4];` 只初始化 `[0,hn)` / `[0,nn)` 后调用 `cxx14::search / find_end`（合法：算法不得读 `last` 之后）。
- **证据**：
  - lead 矩阵记录：`_matrix/lead-findings.md` L-7（ubuntu22 gcc11 -O2，5 条）；
  - 我的最小抽取探针（`repro_maybe_uninit.cpp`，同构、无 gtest）在 ubuntu22 gcc11 `-O2 -Wmaybe-uninitialized` 下**不报警**；本地 gcc15 也不报警；同一模式在 ASan+UBSan 下 0 报告、差分语料（动作与数据同构）无差异 → 说明该告警是「部分初始化 + gtest `EXPECT_EQ` 内联/宏展开」触发的编译器静态分析假阳性，不是算法越界读。
- **建议修法（不允许 pragma 掩盖）**：测试内把数组**完整初始化**：`int hay[8] = {0}; int nee[4] = {0};`（或 `for (int i=0;i<8;++i) hay[i]=0;`）。语义不变、零成本，消除误报；不需要 `#pragma GCC diagnostic` 或 allowlist。
- **严重度**：P2（测试卫生/矩阵「0 warning」目标；非库缺陷）。

## 4. P3 ｜ 其它记录

- **P3-1（文档）**：`docs/test-contract/algorithm.md:90`（inplace_merge A 类）与 `:172`（`__merge_backward` 左区间为空防御）需随 P1-1 修复同步更新（补双向迭代器测试证据、校准 C 类描述）。属契约一致性，不是放行。
- **P3-2（跨模块关联，非 algorithm 缺陷）**：L-5 `-Warray-bounds`（`include/cxx14/iterator/iterator.hpp:586/608/689`，reverse_iterator 对 `int[5]` 的负/越界下标）在编译 algorithm 测试 TU 时由 iterator 头触发，归 task-30（iterator 狩猎）；algorithm 模块自身未使用该模式越界，ASan/UBSan 全绿。
- **P3-3（已核实非缺陷的 B 类差异）**：`shuffle` 引擎接口为 `gen(n)`（C++14 为 URBG）；实测 4! 全排列可达、多重集保持、n=0/1 边界通过（`probe_shuffle`）。`minmax` 按值返回、move/move_backward tag 载体等与 `docs/test-contract/algorithm.md` §B 类登记一致。

---

## 5. 矩阵结果（algorithm 模块）

### 5.1 差分/UB/32 位矩阵（自建 43 场景语料，std 参考侧 C++14 生成期望值）
- 语料：37 场景（排序/堆/二分/归并/集合/极值/排列/查找/复制/变换/修改/划分/数值/迭代器类别）+ 6 场景（就地 partial_sum/adjacent_difference/transform、非 DefaultConstructible 元素、const 迭代器、函数指针比较器、输入/双向迭代器语义、inplace_merge 稳定性）。
- 比较次数：`count_cmp` 探针实测 **1,163,201 次比较**（sort/merge/inplace_merge/lower_bound）≫ 1e5 要求。

| 平台 | 编译器 | 配置 | 结果 |
|---|---|---|---|
| 本机 | gcc 15.2 | c++98/11/14/17 × O0-O3 × 64/32 = 32 | **32/32 PASS** |
| 本机 | gcc 15.2 | O3 + `-D_FORTIFY_SOURCE=2 -Werror`；ASan+UBSan；UBSan（`-fno-sanitize-recover`） | **3/3 PASS**（0 sanitizer 报告） |
| 本机 | clang 22 | c++98/14/17 O2 64；ASan+UBSan；`-Werror` | **5/5 PASS** |
| ubuntu22 | gcc 11.4 + clang 14 | c++98 × O0-O3 × 64/32（两编译器）+ c++11/14 O2 64 | **20/20 PASS** |
| ubuntu16 | gcc 5.4 + clang 3.8 | 同上（clang3.8 仅 c++98） | **18/18 PASS** |
| centos6 | gcc 4.4.7 + clang 3.4 | c++98 × O0-O3 × 64/32（两编译器） | **16/16 PASS** |
| macOS | Apple clang 17 | c++98 × O0-O3 + c++11/14/17 O2 64；**32 位 N/A**（macOS SDK 已移除 i386：`missing required architecture i386 in libc++.tbd`，工具链限制，非库缺陷） | **7/7 PASS** |
| win11 | MSVC 19.51 | x64：/Od、/O1、/O2、/Ox、/O2+/std:c++14、/Od+/std:c++14、/O2+/std:c++17；x86（vcvarsall x86）：/Od、/O2+/std:c++14 | **9/9 PASS** |

**合计 110 个配置 PASS / 0 FAIL**（+ 1 个编译期缺陷组合 = P1-1）。
**收藏级自测**：`tests/unit/algorithm` 18 个 gtest TU：本机 18/18 PASS；ASan+UBSan 构建 18/18 PASS、0 报告；ubuntu16 全量 ctest 中 algorithm 测试全部 PASS。

### 5.2 迭代器类别编译矩阵（37 组合，std C++14 对照）
34 组合 std/cxx14 均 PASS；2 组合两者均按标准 FAIL（`next_permutation` on forward、`sort` on bidirectional，正确负向）；**1 组合 std=PASS / cxx14=FAIL = BUG-ALGO-001**（inplace_merge on bidirectional）。

### 5.3 全量 ctest（跨平台）
| 平台 | 结果 | 备注 |
|---|---|---|
| ubuntu16 gcc5.4 O2 64 | **331/335 PASS** | 4 个失败均为基础设施/其它模块门禁：`#311 cxx14_cross_compile_fail_repro_void_neg`（诊断正则）、`#313 gcc_tests`、`#318 module_guard`、`#320 negative_tests`；algorithm 测试全 PASS |
| ubuntu22 gcc11 O2 64 | 335/335 PASS（lead smoke，`_matrix/lead-findings.md`） | — |
| centos6 gcc4.4.7 O2 64 | **构建阻塞于 P1-2**（bitset oracle undefined `bso_std_*`） | 非 algorithm 失败；修复 P1-2 后需重跑 |
| macOS / win11 | 全量套件未跑（预算/宿主负载）；以 5.1 的 algorithm 专项矩阵覆盖 | — |

### 5.4 静态/其它
- `cpd_guard`：PASS（clone 组 899，actionable 0；排除均为结构性分类，非白名单）。
- `clang-tidy`：在 algorithm 聚合 TU 上运行（`-std=c++98 --checks=-*,bugprone-*,performance-*`）无产出告警（无 compilation database 的宽松模式，作为补充探针；未发现缺陷）。
- **异常安全/LSan**：`probe_exception` 覆盖 stable_sort/stable_partition/inplace_merge/merge/比较器抛异常（9 个抛出点 × 5 类算法）：无崩溃、无泄漏（live 计数与 LSan 双绿；std 基线同样通过）。
- **反例验证（均为正确行为）**：就地 `partial_sum/adjacent_difference/transform`、非 DefaultConstructible 元素、`const` 迭代器只读算法、函数指针比较器、shuffle 合法性——差分全绿。

---

## 6. 复现命令索引

```bash
# 工作树
cd /home/wpx/桌面/tmp/main-project/_wt/rev-build-algorithm            # 分支 hunt/algorithm（基线 253a718）

# P1-1 最小复现（4 编译器）
g++  -std=c++98 -I include _hunt/algorithm/repro/repro_inplace_merge_bidir.cpp        # gcc15: FAIL
g++  -std=c++14 -I include _hunt/algorithm/repro/baseline_std_inplace_merge_bidir.cpp # std 基线: PASS 输出 0 1 2 3
/usr/bin/clang++-22 -std=c++98 -I include ...                                          # clang22: FAIL
# ubuntu22: g++ -std=c++98 -I inc /tmp/repro_im.cpp（FAIL）；win11: cl /std:c++14 /Iinc repro_im.cpp（C2678）

# 差分/矩阵工件（仓库外，持久）
ls /home/wpx/桌面/tmp/main-project/_hunt/algorithm/results/    # 各平台 actual/expected、ctest_alg_asan.log、compile_matrix/
cat /home/wpx/桌面/tmp/main-project/_hunt/algorithm/local_matrix.log   # 40 PASS / OVERALL PASS
# 各主机：results/remote_{ubuntu22,ubuntu16,centos6,macos,win11}.log

# 迭代器类别编译矩阵
bash /home/wpx/桌面/tmp/main-project/_hunt/algorithm/run_compile_matrix.sh
# 比较次数证据
/home/wpx/桌面/tmp/main-project/_hunt/algorithm/count_cmp   # cmp_count=1163201
# 异常安全（ASan+LSan）
ASAN_OPTIONS=verify_asan_link_order=0:detect_leaks=1 /home/wpx/桌面/tmp/main-project/_hunt/algorithm/probe_exception
```

## 6.5 修复状态（task-15，commit 见分支 hunt/algorithm）

- **BUG-ALGO-001 已修复**：`__move_merge_backward` 忠实移植 GCC 6.4
  `__move_merge_adaptive_backward`（预减 `--__last` + 空半区提前返回；
  `include/cxx14/algorithm/algorithm.hpp:1901-1929`，行数保持 2727 行零漂移）。
  验证：gcc15/gcc11/clang22/MSVC19.51 上 `std::list` 双向 `inplace_merge`
  编译并运行（`0 1 2 3`）；43 场景随机差分与修复前期望逐字节一致（随机访问
  路径无语义变化）；新增 `tests/unit/algorithm/inplace_merge_bidir_test.cpp`
  6 TEST 全 PASS、0 warning。
- **L-7 已修复**：`tests/unit/algorithm/edge_cases_test.cpp` 的 `hay/nee` 显式全
  初始化；ubuntu22 gcc11 `-O2 -Wall -Wextra -pedantic` 单 TU 复测 0 warning。
- **契约同步**：`docs/test-contract/algorithm.md:90`（A 类证据补双向迭代器）、
  `:172`（C 类防御分支行号/描述随参考实现更新）。
- **INFRA-L10-RESIDUAL 由 lead 修复**（算法模块自身经复核 0 漏网，证据见 §2）。
- **遗留**：`docs/test-contract/algorithm.coverage-exceptions` 为历史覆盖率基线
  （行号按旧实现登记，其中 1911 等幽灵臂条目需在启用 coverage 门禁时重登记）；
  本次未改 `.coverage-exceptions`（不在任务写权限范围，且 coverage 门禁默认关闭）。

## 7. 未覆盖/限制（诚实声明）

- centos6 全量 ctest 被 P1-2（oracle SKIP 漏网）阻塞，修复前无法给出 centos6 的 335 全量结论；algorithm 专项矩阵已 16/16 PASS。
- macOS 32 位不可测（SDK 已移除 i386 架构）；win11 全量 ctest 未跑（以 MSVC 专项 9/9 + 编译级缺陷验证替代）。
- 差分语料为「标准明确定义的部分」；未覆盖标准规定实现自由/未指定的行为（如 `partial_sort`/`remove` 掉尾区内容、`partition` 组内顺序），避免假阳性——这些区间不比对值。
- 未做内存检查的 MSan（需全量插桩，环境不支持）；未做 fuzz 引擎（libFuzzer）——差分随机语料已覆盖 1.16M 次比较。
