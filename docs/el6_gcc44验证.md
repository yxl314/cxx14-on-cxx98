# 三端验证报告（本机 g++ 15.2 / Windows g++ 16.2 / el6 GCC 4.4.7 + 9.1.1）

> **文件名说明**：本文件名保留 `el6_gcc44验证.md`（历史链接/README 索引沿用），内容已改写为
> **三端验证口径**。2026-11-27 本轮起，编译/测试在三端执行：本机 Ubuntu（g++ 15.2 / clang++ 21）、
> Windows MSYS2 UCRT64（g++ 16.2）、el6 CentOS 6.10（GCC 4.4.7 权威老编译器 + GCC 9.1.1）；
> **pad（192.168.3.20）只做 git（唯一真实源，禁止编译）**。文中"el6 历史数据"章节保留第一~三轮
> 在 el6 上的原始实测记录（计数为当时快照），供追溯。

## 0. 结论摘要（本轮收尾 main，见 `git log -1`）

| 端 | 编译器 | 本轮结果 |
|---|---|---|
| 本机 | g++ 15.2.0 | **0 警告**；自测 **71/71**、负向 **124/124**、C++14 差分 **4/4**、布局 PASS（`GATE_RESULT: PASS`）；`el6_ci.py` 等价门禁 **PASS**（当前口径以 el6 为准）；ctest/cxx-ci **78/78**；cxx-audit 的 asan/ubsan/debug 构建与 asan-test/ubsan-test 全过；GCC 原生测试 **72/0/32/33**（137） |
| Windows | MSYS2 UCRT64 g++ 16.2.0 | 构建 **0 error / 0 warning**；**ctest（当时快照）69/69**（并发运行时 4 用例按已知边界跳过 + 3 gate）；负向 124/124；GCC 原生测试 `FAIL-LIB 0`（137 = 72/0/32/33）；cxx-ci 57/57 |
| el6 | g++ 4.4.7（系统）+ `/usr/local/bin/g++-9` 9.1.1 | 双编译器 `el6_ci.py` **全部门禁 PASS**：自测 74/74、0 警告、负向 124/124、布局/port_audit/gcc_tests gate 全过；GCC 原生测试分类 72/0/32/33（g++-9），适配副本重放 74/74（g++4.4.7）；valgrind 0 error / 0 leak |

## 1. 环境（三端 + 单一 git 源）

| 项 | 本机 | Windows | el6 |
|---|---|---|---|
| 主机 | Ubuntu x86_64（yxl@vivi） | MSYS2 UCRT64 x86_64 | `el6`（CentOS 6.10 Final，x86_64，4 核） |
| 编译器 | g++ 15.2.0；clang++ 21.1.8（备用探针） | g++ 16.2.0（Rev7） | **g++ 4.4.7 20120313**（Red Hat 4.4.7-23，`__sync` 后端）；**`/usr/local/bin/g++-9` = GCC 9.1.1**（`__atomic` 现代前端） |
| 构建/工具 | cmake 4.2.3、ninja、python 3.11.16、valgrind 3.26.0、clang-format/tidy 21.1.8、pmd | cmake 4.5.0、ninja 1.13.2、python 3.14.10、clang-format/tidy | python3.11 3.11.11（`/usr/local/bin`）、valgrind 3.8.1、cmake3 3.6.1、rsync |
| 角色 | 日常门禁 + cxx_tools 全量 | CMake Release 构建 + ctest（57） | 老编译器权威门禁（双编译器） |

- **pad（192.168.3.20）= 唯一真实 git 源**：只允许 git 操作，**禁止编译/运行任何被测代码**；
  写入走 bundle 协议 `scripts/push-to-pad.sh`（禁止 `git push pad`）。
- 本机 `ssh` 系统配置损坏（`/etc/ssh/ssh_config.d` 权限错），所有 ssh/scp/rsync 需带 `-F ~/.ssh/config`。
- 0 警告口径：`-std=c++98 -O2 -pthread -Wall -Wextra -pedantic`（Windows 为 CMake Release + 同口径）。

## 2. 三端验证结果

### 2.1 本机（g++ 15.2 / clang++ 21）

| 门禁 | 命令 | 结果 |
|---|---|---|
| 统一门禁（自测+负向+差分+布局） | `bash scripts/gate-linux.sh --repo wt/docs --cxx g++ --out logs/docs-dev/gate --jobs 4 --mode all --layout` | `GATE_RESULT: PASS`：自测 74/74、0 编译失败、0 运行失败、**0 警告**、负向 124/124、C++14 差分 4/4、布局 PASS |
| ctest 等价门禁 | `python3.11 src/tools/el6_ci.py --repo . --cxx g++ --jobs 4` | 自测 74/74，警告 0，门禁（负向/布局/port_audit/gcc_tests）全部通过，**结论 PASS** |
| CMake ctest | `ctest --test-dir build -j4` | **74/74 PASS**（71 自测 + gcc_tests + negative_tests + layout_guard；Windows 端 69/69，并发运行时 4 用例按已知边界跳过） |
| cxx-ci | `cxx-ci -c config/ci.toml` | clean/configure/build/test 全 ok，ctest **78/78**，build 0 警告 |
| cxx-audit | `cxx-audit -c config/audit.toml all` | asan/ubsan/debug **BUILT**；asan-test/ubsan-test **PASS**（各 57 项 ctest）；tidy **OK**（0 error / 8146 警告，只报告）；compat 220 / cpd 142 为全仓历史基线 |
| GCC 原生测试 | `python3.11 src/tools/run_gcc_tests.py --profile cxx98 --cxx g++ --jobs 4` | **137 = PASS 72 / FAIL-LIB 0 / SKIP-TESTCXX11 32 / SKIP-HARD 33** |
| probe 家族 | `probe_headers` / `probe_include_order` / `probe_modes`(clang++) | 88 项 FAIL 0 / 3919 项 FAIL 0 / 220 项 FAIL 0 |
| 保真度 / 布局 / 文档 | `port_audit.py` / `check_layout.py` / `probe_docs.py` | 结构覆盖 4/4、保留率 59.7%~84.3%；布局合规；文档-实现一致性全绿 |

> 本机 clang++ 侧 4 处测试源码告警（3 处有意自赋值 + 1 处空引用绑定真 UB）已由 platform 任务修复，
> 详见 [`跨平台构建_现代编译器兼容.md`](跨平台构建_现代编译器兼容.md) §2.5。

### 2.2 Windows（MSYS2 UCRT64 g++ 16.2）

| 项 | 结果 |
|---|---|
| CMake Release 构建 | **errors 0 / warnings 0**（修复前：1 error `sys/socket.h` + 17 warnings `-Wlong-long`） |
| ctest | **57/57 PASS**（含 `gcc_tests` / `negative_tests` / `layout_guard`；修复前 55/57） |
| 负向测试 | **84/84 PASS**（修复前 84 项全 `WRONG-REASON`，根因：诊断行正则不认盘符路径） |
| GCC 原生测试 | `FAIL-LIB 0`（137 = PASS 72 / SKIP-TESTCXX11 32 / SKIP-HARD 33） |
| cxx-ci | 4 阶段全 ok，ctest（当时快照）57/57**（23.8s） |
| cxx-standardize | 工具链可用（clang-format/tidy 在 `/ucrt64/bin`），`--check` 实测跑通 |

修复清单（详见 [`跨平台构建_现代编译器兼容.md`](跨平台构建_现代编译器兼容.md) §2.1~§2.5）：
`functional_hash.hpp` 的 FNV-1a-64 常量在 LLP64 下溢出 → 32 位片段拼装；`diamond_resource_test`
的 socketpair 资源组 → `_WIN32` 用 CRT 匿名管道等价覆盖；`run_negative_tests.py` 诊断行盘符正则；
GCC 16 libstdc++ 删除 `std::__throw_runtime_error` → testsuite compat 垫片
`compat/bits/functexcept.h`。

### 2.3 el6（GCC 4.4.7 + GCC 9.1.1）

| 项 | g++ 4.4.7 | g++-9 9.1.1 |
|---|---|---|
| `el6_ci.py --repo . --cxx <cc> --jobs 4` | **PASS**：自测 74/74、警告 0、负向 124/124、布局/port_audit/gcc_tests gate 全过 | **PASS**：同左 |
| 负向测试（python 运行器） | **124/124 PASS** | **124/124 PASS** |
| GCC 原生套件（137） | 适配副本重放 **74/74 PASS** | **PASS 72 / FAIL-LIB 0 / SKIP-CXX11 32 / SKIP-HARD 33** |
| 布局守卫 / 保真度审计 | PASS（83 头）/ 结构 4/4、保留率 59.7%~84.3% | 同左 |
| valgrind 3.8.1 | 并发/异常/对齐/容器关键用例 **0 error / 0 leak** | 同（复用 4.4.7 构建二进制） |
| cxx_tools | 用 `config/ci-el6.toml` 适配器（驱动 `el6_ci.py`）**PASS**；原生 cxx-ci/audit/standardize 因 cmake3 3.6 / 无 clang-tidy / 无 sanitizer 运行库不可用 | 同左 |

命令（el6 上执行；源码树由本机 rsync 到 `/tmp/...`）：

```bash
python3.11 src/tools/el6_ci.py --repo . --cxx g++
python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9
python3.11 src/tools/run_gcc_tests.py --profile cxx98 --cxx /usr/local/bin/g++-9 --jobs 4
python3.11 src/tools/run_negative_tests.py --repo src --cxx /usr/local/bin/g++-9 --jobs 4
```

## 3. 复现命令（三端总表）

```bash
# ---- 本机（Ubuntu, g++ 15.2 / clang++ 21）----
bash scripts/gate-linux.sh --repo wt/docs --cxx g++ --out logs/gate --jobs 4 --mode all --layout
python3.11 src/tools/el6_ci.py --repo . --cxx g++ --jobs 4
python3.11 src/tools/run_gcc_tests.py --profile cxx98 --cxx g++ --jobs 4   # 生成 build/gcc-tests/cxx98/report.json
ctest --test-dir build -j4
cxx-ci -c config/ci.toml && cxx-audit -c config/audit.toml all

# ---- Windows（MSYS2 UCRT64, g++ 16.2）----
bash scripts/win-sync.sh wt/docs docs-branch
ssh -F ~/.ssh/config windows 'C:\msys64\usr\bin\bash.exe -lc "bash /c/Users/yxl/cxx14-win/bin/win-build.sh /c/Users/yxl/cxx14-win/docs-branch"'
# 期望：errors 0 / warnings 0 / 100% tests passed out of 57

# ---- el6（CentOS 6.10, g++ 4.4.7 与 g++-9 9.1.1）----
rsync -az --delete -e "ssh -F $HOME/.ssh/config" wt/docs/src/ el6:/tmp/cxx14-work-docs/src/
ssh -F ~/.ssh/config el6 'cd /tmp/cxx14-work-docs && python3.11 src/tools/el6_ci.py --repo . --cxx g++ --jobs 4'
ssh -F ~/.ssh/config el6 'cd /tmp/cxx14-work-docs && python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 4'
# 期望：自测 74/74，警告 0，门禁全部通过，结论 PASS
```

## 4. el6 历史数据（第一~三轮快照，计数为当时状态）

> 以下为 el6 在**第一~三轮**（2026-11-27 早/中期）的原始实测记录，保留供追溯；当时流程曾是
> "el6 单机编译/测试，本机只编辑提交"（已废止，现为三端）。计数为当时快照，最终数字以 §0/§2 为准。

### 4.1 el6 双编译器早期自测（当时 39 个 TU；下表为 14 个当时既有 TU 的检查数）

| 测试 | 结果 |
|---|---|
| type_traits_test | PASS |
| move_test | PASS（96 checks，含平凡/数组/载体入口） |
| variadic_test | PASS（含 cv 转发、头部匹配、TYPELIST_1..8、统一入口） |
| atomic_test | 262 checks, 0 failures |
| unique_ptr_test | PASS |
| shared_ptr_test | 191 checks, 0 failures（含 make_shared/allocate_shared 5~8 元） |
| move_optim_test | 10 checks, 0 failures（allocs=5 frees=5） |
| move_align_test | 25 checks, 0 failures（A1/A8/A16/A32/A64 对齐与载体尺寸） |
| move_exception_test | 8 checks, 0 failures（allocs=3 frees=3，窃取失败/析构兜底） |
| diamond_resource_test | 63 checks, 0 failures |
| smoke | PASS（模块版本串正确） |
| atomic_cxx14_compat_test | 310 checks, 0 failures（C++14 `<atomic>` 对齐） |
| type_traits_cxx14_compat_test | PASS（59 个公开名编译期断言） |
| move_utility_test | 37 checks, 0 failures（move 降级 / move_if_noexcept / swap / exchange / fwd） |

全部在 `-std=c++98 -O2 -pthread -Wall -Wextra -pedantic` 下编译：**0 警告**。

### 4.2 菱形继承 + 复杂资源专项（diamond_resource_test）

覆盖：虚继承菱形（Base←Left/Right←Bottom，虚基类偏移非零）、unique_ptr 转虚基类指针调整、
shared_ptr 多路径转型（dynamic/static/const）、别名构造、菱形 + `enable_shared_from_this`、
weak_ptr 环打断、FILE*/socketpair/池化缓冲区/数组自定义删除器"恰好释放一次"、资源嵌在菱形
对象内经虚基类销毁、构造抛异常不泄漏、shared_ptr 原子自由函数、4 线程 × 2 万次共享/转型/释放
压力测试。

- 四种优化级别 `-O0/-O1/-O2/-O3` 各 3 轮重复：全部 PASS；
- `valgrind --leak-check=full`：**0 errors，0 leaks**（diamond_resource_test、shared_ptr_test、
  unique_ptr_test 均通过）；
- Windows 端（g++ 16.2）用 CRT 匿名管道等价覆盖 socketpair 资源组，63 checks 同样全过（§2.2）；
- 本机（g++ 15.2 / clang++ 21）同 63 checks 全过。

### 4.3 GCC 6.4 原生测试集适配副本与 compat 垫片

开发机运行器生成 137 个测试的适配副本，其中 **72 个是"纯 C++98 可表达"的测试**（修掉 4 个假
SKIP 后由 68 → 72）；在 el6 上用 g++ 4.4.7 的适配副本重放 **74/74 PASS**（platform 任务实测）。
两个 legacy 分配器测试 `shared_ptr/cons/alloc` 与 `shared_ptr/modifiers/reset_alloc` 引用
`testsuite_allocator.h`，依赖 `<ext/alloc_traits.h>` / `__gnu_cxx::__alloc_traits`（GCC 4.5+），
GCC 4.4.7 没有 → 由 **testsuite 兼容头** `compat/ext/alloc_traits.h` 提供 C++98 等价实现
（新编译器走 `#include_next` 真实头）。现代 GCC 16 删除 `std::__throw_runtime_error` 的问题由
`compat/bits/functexcept.h` 垫片处理（`_GLIBCXX_RELEASE >= 16` 才补定义）。两个垫片都只在
`run_gcc_tests.py` 的编译路径生效，不改库、不改 vendor 原文。

### 4.4 为 GCC 4.4.7 做的兼容修复（5 处）

| 问题 | 现象 | 修复 |
|---|---|---|
| `__atomic_*` / `__ATOMIC_*` 不存在 | GCC 6.4 源码里的 `__atomic_load_n(&_M_use_count, __ATOMIC_RELAXED)` 等行编译失败 | `src/include/cxx14/detail/pre47_compat.hpp`：缺失时补 `__ATOMIC_*` 常量（0..5，与 `cxx14::memory_order` 一致）；函数语义由 `ext_shim.hpp` 的同名 C++98 包装（自研原子模块 `__sync_*`/自旋锁后端） |
| `__is_final` 内建不存在（GCC 4.7 引入） | `_Sp_ebo_helper` 的 EBO 选择失败 | `pre47_compat.hpp` 在老 GCC 上定义 `#define __is_final(T) 0` |
| `std::allocator<const T>` 实例化失败 | `make_shared<const int>` 时 GCC 4.4 的 `new_allocator` 两个 `address()` 重载冲突 | `ext_shim.hpp` 的 `_Sp_alloc_custom_hooks` 先 `remove_cv` 再比较 `std::allocator<...>` |
| `#pragma GCC diagnostic push/pop` 不支持（GCC 4.6 引入） | 大量 "‘#pragma GCC diagnostic’后需要 error、warning 或 ignored" 警告 | `pre47_compat.hpp` 提供 `CXX14_DIAG_PUSH/POP/IGNORE_*` 宏，老编译器上退化为空操作 |
| 变参宏定义告警 | GCC 4.4 对 `# define __glibcxx_function_requires(...)` 报 "匿名可变参数宏在 C99 中被引入" | 新增 `src/include/cxx14/detail/ext_shim_variadic.hpp`：把该变参宏定义隔离到仅有 `#pragma GCC system_header` 的小头，GCC 4.4 / 15 / Clang 21 实测均不再告警 |

### 4.5 el6 统一门禁（历史：当时 38/39 自测、57 负向的数据）

`src/tools/el6_ci.py` 是 el6 无 CMake 时的 **ctest 等价门禁**（逐个编译运行 `src/tests/*.cpp`、
负向测试、布局守卫、移植审计，并强制 0 警告；可选 GCC 原生套件）。历史快照（第三轮时期）：

| 项 | g++ 4.4.7 | g++-9 9.1.1 |
|---|---|---|
| 自测 TU（当时 39 个） | 39/39 PASS，0 警告 | 39/39 PASS，0 警告 |
| 负向测试（当时 57） | 57/57 PASS | 57/57 PASS |
| GCC 原生套件（137） | 72 PASS / FAIL-LIB 0 / SKIP-CXX11 32 / SKIP-HARD 33 | 同左 |
| 原生套件重放 | 72/72 PASS（适配副本） | 72/72 PASS |
| 布局守卫 / 保真度审计 | PASS（当时 19 头）/ 结构 4/4、保留率 59.7%~84.3% | 同左 |
| valgrind 3.8.1 | 并发/异常/对齐关键用例 0 error 0 leak | 同（4.4.7 构建二进制） |

## 5. 已知边界

1. **老编译器默认走 `__sync_*` + 自旋锁后端**（无 `__atomic_*`），语义正确但比无锁原子稍慢。
2. **el6 无 sanitizer 运行库**（g++-9 缺 libasan/lubsan），内存安全用 valgrind 3.8.1 覆盖；
   sanitizer（ASan/UBSan）在本机执行。
3. **el6 共享机**：`el6_ci.py` 默认输出目录 `/tmp/el6-ci-<cc>` 并发时可能冲突，复跑加
   `--out /tmp/el6-ci-<name>-<cc>`。
4. **Windows 的 ASan/UBSan 由 cxx_tools 按平台规则 SKIPPED**（平台不支持，非失败），
   Windows 以 CMake Release + ctest 57 为准。
5. **32 位目标（`-m32`）未验证**：el6 无 multilib C++ 头。
6. `atomic<带 padding 类型>` 锁路 CAS 的 padding 读取与 GCC 6.4 参考实现一致，属已知边界
   （见 [`缺陷排查与修复_汇总.md`](缺陷排查与修复_汇总.md) §5）。
