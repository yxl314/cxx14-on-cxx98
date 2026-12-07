# functional 模块缺陷狩猎报告（task-28）

- 模块：`functional`（8 实现头 / 12894 行 + function_objects）
- 工作树：`/home/wpx/桌面/tmp/main-project/_wt/fix-code-functional`（分支 `hunt/functional`，基于 main `253a718`）
- 方法：oracle 双标准差分（cxx14 C++98 侧 vs `std` C++14/17 参考侧）、构造/接受性编译差分、异常与分配失败注入、ASan/UBSan、32 位、O0~O3、6 平台编译器矩阵、负向用例复核
- 代码未改动（只读狩猎）；修复由单独任务接手

## 修复状态（task-29）

- **FIND-FUNCTIONAL-001 P0：已修复**（commit 见 task-29）。修复点：
  1. `include/cxx14/move/move.hpp`：新增 `tag<void>` 全特化（不可构造的惰性占位），
     使 `bind` 的 `tag<_Func>` 重载族在显式 `bind<void>` 的重载决议中因
     “无法把可调用体转成 `tag<void>`”被正常淘汰，而不再实例化主模板形成 `void&` 硬错。
  2. `include/cxx14/functional/bind.hpp`：`_Bind_result<...>` 全部 81 处
     `return this->_M_f(...);` 改为 `return static_cast<_Result>(this->_M_f(...));`
     （`_Result=void` 时 `static_cast<void>` 合法丢弃返回值；引用/值语义对齐
     libstdc++ `__invoke_r`）。
  3. 新增回归 TU `tests/unit/functional/bind_void_result_test.cpp`（6 TEST：0~8 元
     void 全档、返回值丢弃/恰好调用一次、void 目标、绑定实参+占位符重排、
     成员函数指针、`bind<int>/<double>` 非 void 回归）；契约 `docs/test-contract/functional.md`
     行 29/§2#10/§8-2/§8-11 同步。
- 非缺陷项按契约登记不改实现（§8-5/§8-13/§8-4/§8-7 等）；§8-2 措辞已修正；
  新增 §8-11 记录 tag-move carrier 边界。
- 修复验证（2026-12-07）：`ctest` **336/336 PASS**（新增 1 个测试 TU）、
  `tools/guards/run_all.py --repo <WT>` **14/14 PASS**、functional 单测
  **ASan+UBSan 22/22 PASS 无报告**、`check_contract_refs.py`/`test_purity.py`/
  `test_scope_matrix.py` PASS；远端 functional 矩阵：ubuntu16 gcc5.4 O2（22/22）、
  ubuntu16 gcc5.4 O2 -m32（22/22）、ubuntu16 clang3.8 O2（22/22）、
  centos6 gcc4.4.7 O2（19/19）、centos6 clang3.4 O2（19/19）——旧编译器按设计
  SKIP 3 个 oracle C++14 stdref 用例，故 19/19；本地 g++15 `-O3 -Werror` 22/22、
  g++15/clang22 C++98/C++11/14/17 编译 0 warning。ubuntu22（gcc11/clang14）
  远端验证因该机当前 load ~50（其他任务矩阵并发）排队中，交由 lead 矩阵复核。

## 一、缺陷清单（P0 在前）

### FIND-FUNCTIONAL-001（P0，编译期硬错）：`cxx14::bind<R>(...)` 在 `R = void` 时不可用

**现象**：显式结果类型形式的 `bind<void>(...)`（TR1 扩展、契约表 #29，libstdc++ C++14/17 均支持）在 cxx14 侧触发硬编译错误；`bind<int>`/`bind<double>` 正常。

**最小复现**（`_hunt/functional/repro_bind_void.cpp`）：

```cpp
#include <cxx14/functional/functional.hpp>
struct F { typedef int result_type; int operator()(int x) const { return x; } };
int main()
{
  cxx14::function<void(int)> f = cxx14::bind<void>(F(), cxx14::placeholders::_1);
  f(1);
}
```

```bash
g++ -std=c++98 -Iinclude -fsyntax-only _hunt/functional/repro_bind_void.cpp   # FAIL
g++ -std=c++17 -fsyntax-only _hunt/functional/repro_bind_void_std.cpp         # 同义 std 写法 PASS
```

**实测**：`bind<void>` 的 0 元 / 1 占位符 / 2 绑定实参 / 成员函数指针 4 种写法全部 `REJECT`（`_hunt/functional/accept_matrix/results.txt` #002-#005），而 `bind<int>`、`bind<double>`、`bind<int&>` 均 `OK`；std 参考侧 4 种全部 `OK`。

**根因**（两层，需同时修）：
1. **重载决议阶段**：`bind(_Result)` 调用点显式模板实参 `_Result=void` 会同时参与 `bind` 的 `tag<_Func>` 重载族（`bind(const tag<_Func>&, ...)`，A-R4-COMPOSITE-001 移动入口）的模板实参推导 → `_Func=void` → 形参类型 `const tag<void>&` 迫使实例化 `tag<void>`；`tag<void>` 内 `move_detail::tag_value<void>::reference` 为 `void&`（`include/cxx14/move/move.hpp:278`、`:443`）→ `forming reference to void` 硬错误（发生在 `tag<void>` 类体内，非立即上下文，无法 SFINAE 隔离）。
2. **实例化阶段**：即使绕过第 1 层，`_Bind_result<_Result, Sig>` 的 `operator()` 体是 `return this->_M_f(...);`（`include/cxx14/functional/bind.hpp:2467` 起 0~8 元整族），`_Result=void` 时即 `void` 函数返回非 void 值 → `return-statement with a value, in function returning 'void'`。

**修复建议**（C++98 编译不变、C++14 语义补齐；建议 task-29 执行）：
1. `move` 侧让 `tag<void>` 可实例化（最小改动：`tag_value<void>` 的偏特化给出占位 `type/reference`，或给 `tag<void>` 显式全特化一个空的标记类）。这样 `_Func=void` 的候选在重载决议里因“无法把 `F` 转成 `const tag<void>&`”被自然淘汰，不再硬错。
2. `bind` 侧把 `_Bind_result` 各 `operator()` 的 `return this->_M_f(...);` 改成 `return static_cast<_Result>(this->_M_f(...));`（`void` 时 `static_cast<void>(expr)` 合法丢弃返回值；引用/值结果语义与 std `__invoke_r` 一致，也顺带对齐隐式转换规则）。
3. 增加正向用例：`bind<void>` 0~8 元、`_Bind_result<void>` 直接调用、`bind<void>` 结果存入 `function<void(...)>`；并保留现有负向用例不动。

**影响面**：仅“显式 `bind<void>` 丢弃返回值的 TR1 用法”编译失败；`function<void(...)>` 直接存普通可调用体、`bind(f, ...)`（不写 `<R>`）均正常，无运行时风险。契约表 #29 声称与 libstdc++ 等价 → 属实现缺口而非文档化边界。

## 二、非缺陷：已文档化边界 / 文档待补（均不判缺陷）

| 项 | 实测 | 对应文档 |
|---|---|---|
| 弱结果类型（无 `result_type` 的可调用体经 `bind` 为 void 结果） | `function<int(int)> f = bind(NR(), _1)` cxx14 REJECT / std OK；`std::result_of<NR(int)>` 无 `::type` | §8-5（TR1 口径） |
| `invoke` 目标为无 `result_type` 的类函数对象 | cxx14 REJECT / std OK | §8-13 / B-D-04 |
| `bind`/`invoke`/`refwrap::operator()` 调用实参须左值 | 字面量/临时量实参 REJECT（`invoke(&C::f,c,1)` 等）；先落具名左值均 OK | §8-4 |
| 定长 8 元上限 | 9 元 `function`/`bind`/`mem_fn`（对象+8）REJECT，std 接受 | §8-7 |
| `bind` 绑定实参无 tag/移动入口 | `bind(cf::move(x), ...)` 的 `tag<X>` 被按值存，调用期报错而非静默转移 | §8-9 |
| `function` 与 0/null 函数指针构造 | `function<int()> f(0)`、`f((int(*)())0)` 两侧均为空且调用抛 `bad_function_call`（**契约 §8-2 的“会被模板构造按 int 拒绝”表述与实测不符，P3 文档待修正**） | §8-2 |
| `tag` 移动的 `bind` 结果不能直接初始化 `function` | `function<int(int)> f = bind(cf::move(ff), _1)` cxx14 REJECT / std OK；需先落具名 `_Bind` 类型（carrier direct-init 设计） | bind.hpp 头注释提到 carrier，契约表未列，**P3 建议补一行边界** |
| 无 SBO / 堆分配 | 拷贝构造会分配（分配失败注入时 std SBO 不抛、cxx14 抛 `bad_alloc`，其余强保证一致） | §8-1 |

## 三、验证矩阵（functional 21 个 ctest 目标 = 19 TU + oracle stdref + selfsuff + integration）

| host / 平台 | 编译器 | 优化 / 架构 | 结果 | warnings |
|---|---|---|---|---|
| localhost | g++ 15.2.0 | O2 / 64 | 21/21 PASS | 0 |
| localhost | g++ 15.2.0 | O3 / 32 | 21/21 PASS | 0 |
| localhost | clang++ 22.1.2 | O2 / 64 | 21/21 PASS | 0 |
| localhost | clang++ 22.1.2 | O3 / 32 | 21/21 PASS | 0 |
| ubuntu22 | g++ 11.5.0 | O2 / 64、O3 / 32 | 21/21 PASS | 0 |
| ubuntu22 | clang++ 14 | O2 / 64 | 21/21 PASS | 0 |
| ubuntu16 | g++ 5.4 | O2 / 64、O3 / 32 | 21/21 PASS | 0 |
| ubuntu16 | clang 3.8 | O2 / 64 | 21/21 PASS | 2 |
| centos6 | clang 3.4 | O2 / 64 | 18/18 PASS | 44 |
| centos6 | g++ 4.4.7 | O0 / 64、O2 / 64 | functional 全部源码编译通过（warns=6）；测试链接阶段 gtest 符号未定义（CMake 2.8.12/g++4.4.7 测试基建问题，见 §六），functional 代码无编译错误 | 6 |
| macOS (AppleClang) | clang | O2 / 64 | 见 §五（run_matrix.sh 进行中） | — |
| win11 / MSVC | — | — | 未在本机执行（由 lead 的 `_matrix/run_matrix.sh` win11/MSVC 通道负责），静态审查未见 MSVC 特化分支 | — |

其它证据：
- **全量 ctest 335**：334/335。唯一 FAIL 是 `workspace_guard`，原因是 lead 的 worktree 协作布局（主检出 `cxx14-on-cxx98` 是注册在 `_wt` 之外的 git worktree）→ 属基础设施/流程，不是 functional 代码缺陷（详见 §六）。
- **负向用例**：`ctest -R negative_tests` PASS（13 个 NEG-EXPECT functional 用例全过，C/D 类与禁止用法未被破坏）。
- **ASan/UBSan**：本机 probes 全部通过（`ASAN_OPTIONS=verify_asan_link_order=0:detect_leaks=1`，本机 ASan 运行时链接顺序需此开关）；**functional 全量 21 个 ctest 目标在 ASan+UBSan 下 21/21 PASS，无 sanitizer 报告**（`_hunt/build-asan`，`_hunt/functional/logs/asan-ctest.log`）。
- **异常/分配失败注入**（`probe_exception.cpp`，20 项不变量）：赋值强异常安全（临时分配/functor 拷贝抛出后原值不变且可调用）、拷贝构造失败无泄漏、空 function 调用抛 `bad_function_call` 不分配、swap 不分配、bind 构造失败无泄漏、ctor/dtor 计数平衡——全部成立。
- **差分探针**（cxx14 C++98 vs std C++14/17，逐行 `name=value` diff）：
  - `probe_runtime.cpp`：98 项，**0 差异**（function 构造/拷贝/tag 移动/swap/自赋值/target/target_type/refwrap 语义、bind、mem_fn 0~8 元、异常传播、生命周期计数）。
  - `probe_runtime2.cpp`：77 项，1 差异 = 弱结果类型（§8-5 文档化，见 §二）。
  - `probe_runtime3.cpp`：23 项，**0 差异**（`ref` 包 PMD/PMF 作可调用体、volatile PMD 写回、bind 包 `ref(PMD)` 写回、0 构造空态、const/非 const `operator()`、200 次拷贝压力平衡、move/swap 后空态与 target）。
  - `probe_exception.cpp`：20 项，全部一致（SBO 分配次数差异属 §8-1）。
- **构造 SFINAE 编译差分**（`ctor_matrix.py`，65 组 function 签名 × 可调用体）：仅 1 差异 = 9 元 function（C++98 8 元上限，§8-7 文档化）；含函数指针/成员指针/成员数据/`reference_wrapper`/bind 结果/`const`/volatile/ambiguous/大对象等形态。
- **接受性编译差分**（`accept_matrix.py`，39 组边界用法）：7 差异 = 4 组 `bind<void>`（本报告 P0）+ 1 组弱结果类型（§8-5）+ 1 组 `invoke` 无 result_type（§8-13）+ 1 组 tag-move carrier 不能直构 `function`（§二 P3 建议补文档）。
- **复现/证据文件**：`_hunt/functional/{probe_runtime,probe_runtime2,probe_runtime3,probe_exception}.cpp`、`repro_bind_void.cpp`、`ctor_matrix.py`、`accept_matrix.py`、`matrix/*.txt`、`logs/*.log`。

## 四、MSVC / 32 位 / O3 结论

- 32 位：`-O3 -m32` 在 g++15、g++11、g++5.4、clang22 全部 21/21 PASS，0 warning；无 32 位特有差异（探针 32 位复跑一致）。
- O3：g++15/clang22/`-Werror -O3` 下功能测试全绿，探针无优化相关差异。
- MSVC：本机无 MSVC，未执行；functional 头未见 `_MSC_VER` 特化分支（仅经 `detail/platform` 间接），由 lead 的 win11 矩阵通道覆盖，建议以该通道结果为准。

## 五、待复核（本报告时点未完成）

- macOS AppleClang O2：`_matrix/run_matrix.sh` 的 git-archive 通道进行中（build ~13%，该机 configure 因 GLOB/oracle 需 215s，编译全量较慢；本机旧 rsync 通道与 macOS openrsync 不兼容，已放弃）；以 `_matrix/results/matrix-macos-clang-O2-64.txt` 为准。
- centos6 g++ 4.4.7：functional 源码编译通过；测试链接失败于 gtest 未定义符号（`testing::internal::GetTestTypeId` 等，CMake 2.8.12 + g++4.4.7 测试基建/链接顺序问题），非 functional 代码缺陷；待 lead 矩阵基建修复后复核。
- ubuntu22/ubuntu16 全量矩阵（lead `run_matrix.sh`）：返回 rc=8；ubuntu16 实测 4/335 失败（含非 functional 用例，需看 ctest.log 定位，属 lead 矩阵通道）；本报告的 functional 侧证据来自本机快速矩阵（21 个 functional 目标，逐配置全绿）。

## 六、基础设施/流程问题（供 lead，非 functional 代码缺陷）

1. **`workspace_guard` 在 worktree 协作布局下 FAIL**：`tools/workspace_guard.py` 要求所有 worktree 位于 workspace-root（`/home/wpx/桌面/tmp/main-project/_wt`）内，而主检出 `cxx14-on-cxx98` 本身是注册在该根之外的 git worktree → 每次全量 ctest 都会 FAIL 1 项。建议：识别 lead 主检出为合法根，或把该检查改为“非 git 源码分发的 N/A”（47d33f2 已处理非 git 情形，但 git worktree 布局未覆盖）。
2. **`_matrix/run_matrix.sh` 新版在旧平台的两处问题**（已实测）：ubuntu16（CMake 3.5）与 ubuntu22 返回 rc=8（全量 ctest，ubuntu16 实测 4/335 失败）；centos6（CMake 2.8.12）快照/configure 成功但 rc=2，且旧 CTest 不支持 `--test-dir`/`-j` 的静默语义会掩盖真实结果；另 `warns`/`cfgerr` 在 `cd build` 后按相对路径取 `build.log`/`cfg.log` 会取不到（空值）。

3. **旧 CMake/CTest 的静默失效**：CTest < 3.20 不认识 `--test-dir`，但它不报错而是忽略该参数并在当前目录找测试 → “No tests were found!!!” 且返回 0，导致矩阵假绿/空汇总。已在本机 harness 中统一改为 `(cd build && ctest ...)` 规避；`_matrix/run_matrix.sh` 的新版 OLD_CMAKE 分支仍是 `ctest -j2 > ../ctest.log`（centos6 CTest 2.8.12 实测 rc=2/8 且 warns/cfgerr 因 cwd 在 build/ 内而取不到 `build.log`/`cfg.log`）。
4. **centos6 g++4.4.7 测试链接**：functional 目标链接时 gtest 符号未定义（`testing::internal::GetTestTypeId()` 等），疑似该平台 gtest 静态库未参与链接/链接顺序问题；需要矩阵基建侧修复，与 functional 模块源码无关。

5. 本机 ssh/rsync 因 `/etc/ssh/ssh_config.d/20-systemd-ssh-proxy.conf` 权限问题不可直接用 plain `ssh`（`ssh` 包装器脚本见 `_hunt/bin/ssh`，`-F /dev/null` + 别名展开 + centos6 legacy 算法，供复跑）。

## 七、结论

- functional 模块运行时/异常/生命周期语义与 std 参考侧高度一致：**84+ 项差分探针除文档化弱结果类型外 0 差异**；跨 11 个平台/编译器/优化/架构配置功能测试全绿（除待复核项）。
- **唯一 P0 缺陷：`bind<void>` 显式结果类型硬编译错误**（根因与修复建议见 §一），建议 task-29 按“tag<void> 可实例化 + `_Bind_result` void 化 return”两层修复，并补正向用例。
- 其余差异全部落在契约 §8 已知边界内；发现 2 处文档待补（§8-2 措辞、tag-move carrier 边界）与 2 处矩阵基础设施问题（`workspace_guard`、旧 CTest 静默语义）。
