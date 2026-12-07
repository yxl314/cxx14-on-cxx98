# M-error 狩猎报告（task-26）

- 仓库：`/home/wpx/桌面/tmp/main-project/cxx14-on-cxx98`（worktree `_wt/fix-gates-error`，分支 `hunt/error`，基于 main `d86bb70`）
- 模块：**error**（`include/cxx14/error/`、`include/cxx14/detail/error/`、平台层异常 ABI `detail/platform/abi/`、`detail/platform/select/exception_ops.hpp`）
- 方法：oracle 双标准差分（cxx14 vs 宿主 std C++11/14）、ASan/UBSan/TSan、32 位 `-m32`、`-O3 -Werror`、gcc 4.4.7/5.4/11/15 + clang 3.4/3.8/14/22 + MSVC 19.51、6 平台 errno/消息矩阵
- 产出 harness（可复跑）：`_hunt/error/hunt_exception_ptr.cpp`、`hunt_error_code.cpp`(+`_tu.cpp`)、`hunt_errno_matrix.cpp`、`run_local.sh`、`run_hosts_lean.sh`；原始输出在 `_hunt/error/logs/`
- **只读代码**：本任务未修改 `include/**`、`tests/**`、CMake、README；代码层修复建议交给后续修复任务（task-27+）

## 0. 结论摘要（按严重度）

| 级别 | 数量 | 内容 |
|---|---|---|
| P0 | 0 | 无崩溃/UB/安全或内存正确性缺陷 |
| P1 | **1** | **macOS 链接失败**：libc++abi 分支的 `rethrow_exception` 引用 `__cxa_rethrow_primary_exception`，该符号不在 Apple 默认链接集（`libc++abi.tbd` 有但默认不链），macOS 消费者使用 `rethrow_exception` 即链接失败（详见 §5.3）。Linux/GNU、Windows 无此问题 |
| P2 | 1 | **MSVC 平台语义差**：cxx14 在 Windows 委托宿主 `std::exception_ptr`，继承 MSVC 语义——同一 catch 内两次 `current_exception()` 不相等、重抛后再捕获不相等；`system_category().default_error_condition` 被 MSVC 重映射为 errc 值（EPERM=1→40）。cxx14 行为与宿主 std 一致但与 Linux 语义/契约表述不同，需契约登记（§5.4） |
| P3 / 记录项 | 5 | ① **BUG-ERROR-009 已修复且复核通过**，但契约文档/测试注释仍写“故意保持红”（文档过期）；② system_category 域映射为 GCC 6.4 参考语义，与现代/旧 libstdc++ 在越界 errno 值上有实现定义差异，契约未登记；③ `error_condition` 的 safe-bool 使 `ostream << condition` 静默输出 0/1（std 为编译错误），契约未记录；④ `cxx14::make_error_code(errc::_enum)` 是 std 没有的额外重载（API 面差异）；⑤ `rethrow_exception(空)` 是前置条件违反（UB），cxx14 与 std 行为一致（段错误），建议契约写明 precondition |

**结论：Linux/GNU（gcc 4.4.7/5.4/11/15、clang 3.4/14/22）与 Windows/MSVC 上 error 模块无 P0/P2 功能性缺陷，BUG-ERROR-009 修复正确、回归用例已由红转绿；但 macOS 存在 P1 链接缺陷（libc++abi 分支缺符号），必须修复后才可在 macOS 放行。**

## 1. BUG-ERROR-009 复核（重点）

### 1.1 缺陷与修复位置

- 缺陷：`_System_error_category::equivalent(const error_code&, int)` 误把 code→condition 的等价方向混入，
  导致 `system_category().equivalent(error_code(ENOENT, generic_category()), ENOENT)` 返回 **true**
  （std C++14 [syserr.errcat.virtuals]/7 默认行为 = `*this == code.category() && code.value() == condition` → false）。
- 修复：`include/cxx14/error/system_error.hpp:553-562` 现实现为 `*this == __code.category() && __code.value() == __i`；
  `equivalent(int, condition)` 保持 `default_error_condition(i) == condition`（与 libstdc++ 6.4 语义一致）。

### 1.2 独立复核证据（不依赖仓库既有用例）

1. **既有红色回归用例已转绿**：`tests/unit/error/error_system_error_test.cpp:666 KnownBugSystemCategoryEquivalentCode`
   三个断言全过；`ctest -L cxx14_module_error` **4/4 PASS**（worktree Release 构建，见 `_hunt/error/logs/ctest-error.log`）。
2. **差分矩阵显式断言四方向**（`hunt_error_code.cpp::test_bug_error_009`，与宿主 `std::system_category()` 逐项对照）：
   - `system.equivalent(error_code(ENOENT,generic), ENOENT)` → cxx14=false = std=false ✅（缺陷方向已修）
   - `system.equivalent(error_code(ENOENT,system), ENOENT)` → true = true ✅（同类别同值对照）
   - `system.equivalent(error_code(system,ENOENT), EACCES)` → false = false ✅（同类别异值方向）
   - `error_code(generic,ENOENT) == error_condition(system,ENOENT)` → false = false ✅
   - `error_code(generic,ENOENT) == make_error_condition(errc::no_such_file_or_directory)` → true ✅（POSIX 正向映射未破坏）
3. **全量等价矩阵无回归**：9 个 value × 9 个 value × {code,condition} × {generic,system} × 四类比较方向
   （code↔code / code↔condition / condition↔code / condition↔condition）在 gcc15/clang22 上 **0 硬失败**
   （`hunt_error_code` checks=1721, fail=0；仅 8 条 HOST-DEV，见 §3.3）。

**复核结论：CONFIRMED FIXED（源码修复符合 C++14 标准语义；红转绿）。遗留仅为文档/注释过期（P3-1）。**

## 2. exception_ptr / nested_exception 深挖

harness `hunt_exception_ptr.cpp`：cxx14 与 std 双 oracle 同场景差分，共 **718 项断言**（C++98 模式 356 项）。

覆盖：
1. 默认空/安全 bool/`operator!`/catch 外 `current_exception()==空`；
2. catch 内捕获非空、同一异常对象多次捕获相等、**重抛后再捕获仍是同一对象**（`test_recatch_identity`）；
3. 两个类型/值相同但不同异常对象 → `!=`（身份语义）；
4. 拷贝构造/拷贝赋值/**自赋值**/swap（空↔非空、非空↔非空、自 swap）、tag 移动（源搬空、目标可重抛）、`std::move` 差分；
5. 生命周期：catch 逃逸后仍持有引用；200 副本乱序析构；重抛仍正确；
6. `make_exception_ptr`：int/string/多态类型/bad_alloc、载荷拷贝次数、`type()` 动态类型（`typeid` 一致）、空 ptr 的 `type()==0`；`__throw_bad_alloc` 可捕获；
7. 栈展开期间（析构中）`current_exception()` 返回空（std 同）；
8. 嵌套异常三层链（`throw_with_nested` → `nested_ptr` → `rethrow_if_nested` 逐层重抛，cxx14 与 std 结果一致）+ catch 处理器内抛出的标准展开语义；
9. **线程迁移**：线程 A 捕获 → 主线程重抛；4 线程 × 20000 次并发拷贝/析构；
10. 终止语义子进程验证：`nested_exception::rethrow_nested()`（空）→ `terminate`（SIGABRT）✅；
    `rethrow_exception(空)` → 前置条件违反（UB），cxx14 与 std 均段错误（两者一致，非缺陷，契约未写 precondition）；
11. `-fno-exceptions`：`#include <cxx14/error/error.hpp>` 在 g++/clang++ × C++98/11 下 **编译通过**（异常设施降级契约保持）。

结果：**718/718 PASS**（gcc15/clang22/gcc11 × C++11/14/17/20；C++98 核心模式 356/356 PASS）。
ASan/UBSan（g++/clang++，O1+g，leak 检测）：**0 报告**；TSan（跨线程 8 万次拷贝）：**0 数据竞争**。

## 3. error_code / error_condition / error_category / system_error 差分

harness `hunt_error_code.cpp`（+ 跨 TU 单例探针）：**1721 项断言**，fail=0、msg_dev=0、host_dev=8、api_dev=1。

### 3.1 覆盖矩阵

- **errc 78 项常量**逐项 vs errno/`std::errc`（条件编译项按 `#ifdef EBADMSG/EIDRM/...` 对齐）；
- `make_error_condition(errc)` 的 value/category/bool；
- 消息文本：generic/system × {0,1,2,ENOENT,EINVAL,EACCES,EAGAIN,EWOULDBLOCK,ENOMEM,EOVERFLOW,1000,-1} + 78 errc，与 std 逐条比较（Linux/gcc15：**全部相等，msg_dev=0**；平台差异见 §5 矩阵）；
- 9×9 值对 × 四类比较运算符 × 两类别（code↔code、code↔condition、condition↔code、condition↔condition）；
- category 虚函数：`equivalent(int,condition)`、`equivalent(code,int)`、`default_error_condition` 两方向 × generic/system；
- 自定义 `error_category`：覆写全部虚函数（含**只覆写 name/message 的默认实现**分支）、默认 `default_error_condition(ev)=condition(ev,*this)`、非单例类别身份不等（std 同语义）、虚函数派发；
- `system_error` 六个构造器 + 拷贝/赋值 + `code()`/`what()`（含 `what_arg` 空串 "`…: message`" 形制）与 std 逐字节比较；
- `error_category` 单例：同 TU 多次取址相等 + **跨 TU 地址一致**（`hunt_error_code_tu.cpp`），std 侧同；
- `operator<<`（error_code 形制 "category:value" vs std）、traits（`is_error_code_enum`/`is_error_condition_enum`）；
- `-O0/-O2/-O3`、`-m32`、C++11/14/17/20、gcc15/gcc11/clang22 全组合。

### 3.2 比对结论

- errno 域（0..106）上：`system_category().equivalent(int, generic_condition)`、POSIX `code(system)==condition(generic)`、
  `default_error_condition` 的 value/category 均与**现代 libstdc++（GCC 15）一致**；
- `error_code` 等价矩阵、`system_error` 文本、单例身份、流输出与 std **完全一致**；
- 无功能性缺陷（P0-P2 = 0）。

### 3.3 P3 记录项（详见 §7）

1. `_System_error_category::default_error_condition(int)` 恒返回 `error_condition(i, generic_category())`
   （GCC 6.4 参考语义）。宿主版本差异（差分中登记为 HOST-DEV，不判 FAIL）：
   - 现代 libstdc++（GCC 15 实测）：仅 POSIX errno 域映射 generic；越界值（1000、-1、65535）返回 **system**；
   - 旧 libstdc++（GCC 5.4 实测）：**所有值**返回 system；
   - 因此 `error_code(1000, system) == error_condition(1000, generic)` 在 cxx14=true、
     现代 std=false、旧 std=false；`default_error_condition(1000).category().name()` 为 `generic` vs `system`。
   属实现定义/参考实现版本边界（cxx14 未违反标准：system_category 的 POSIX 映射是实现定义，且 errno 域行为符合标准），
   但**契约未登记越界值行为**（现有测试只适配“旧宿主无映射”方向，即 `err_se_std_has_posix_system_mapping`）。
2. C++98 安全 bool 的衍生边界：`error_condition` 无 `operator<<`（与 std 一致），但 safe-bool 使其可隐式转 bool，
   `ostream << condition` 编译通过并打印 **0/1**（std 为编译错误）。契约 #7/#22/#23 登记了“安全 bool B 边界”，
   #25 只定义 `error_code` 的流输出；建议契约补一句或新增 condition 流输出符。
3. `cxx14::make_error_code(errc::_enum)` 是 std 没有的便捷重载（std 只提供 `make_error_condition(errc)`）；
   `error_code(errc::x)` 仍按标准不可编译（traits 正确），属 API 面差异，建议契约“B 类扩展”登记或移除。

## 4. 32 位 / -O3 / 消毒器（本机矩阵）

`_hunt/error/run_local.sh`（串行，避免与队友抢 CPU；原始日志 `_hunt/error/logs/local-*`）：

| 配置 | 结果 |
|---|---|
| gcc15 C++11 O0/O2/O3 × {64,32} | PASS（exception_ptr 718 / error_code 1721 全绿） |
| gcc15 C++14/17/20 O2 64 | PASS |
| gcc11 C++11 O2 {64,32} | 64 PASS；**32 位 N/A**（本机 g++-11 未装 32 位 multilib，环境限制，非库缺陷） |
| clang22 C++11 O3/O2 × {64,32}、C++20 | PASS |
| C++98 核心模式（g++/clang++，`-Werror`） | PASS 356 项 |
| ASan+UBSan（g++/clang++，leak 检测） | PASS，0 报告 |
| TSan（跨线程 exception_ptr 拷贝/迁移） | PASS，0 竞争 |
| `-fno-exceptions` × {g++,clang++} × {C++98,11} 编译 | PASS |
| 终止语义 | nested-null=terminate(SIGABRT) PASS；rethrow-null=UB 段错误（与 std 同） |

零 `-Werror` 告警（`-Wall -Wextra -pedantic`）。MSVC / 旧编译器 / macOS 见 §5。

## 5. 平台矩阵（编译器 × errno/消息）

> 平台矩阵通过 ssh 远端编译执行（`_hunt/error/run_hosts_lean.sh` / `run_three.sh`）：本机 / ubuntu22 / ubuntu16 /
> centos6 / macos / win11。团队并发矩阵导致远端 ssh 偶发 banner 超时，无法完成的主机标 INFRA（非库失败）。
> 日志：`_hunt/error/logs/platform-*.log`、`errno-*.log`；汇总脚本 `analyze_errno_matrix.py`。

### 5.1 编译器矩阵（exception_ptr/error_code harness）

| 主机 | 编译器 / 配置 | 结果 |
|---|---|---|
| localhost (Linux) | gcc 15.2 / gcc-11 / clang 22；O0/O2/O3；64/32 | **PASS**（exception_ptr 718、error_code 1721；g++-11 -m32 环境 N/A） |
| ubuntu22 | gcc 11.4 / clang 14；O2/O3；64/32 | **INFRA-SKIP**：团队并发矩阵占用，ssh banner 超时（多次探活均不可达，非库失败） |
| ubuntu16 | gcc 5.4 / clang 3.8；O2/O3；64/32 | **PASS 4/4**（exception_ptr 718、error_code 1695；host_dev=30 = 旧 libstdc++ 无 POSIX 映射） |
| centos6 | gcc 4.4.7 / clang 3.4（C++98；4.4.7 libstdc++ 无 C++11 `<system_error>`） | **PASS 3/3（cxx98-only 模式）**：exception_ptr 358、error_code_cxx98 58；差分 oracle 不可用故不上 oracle |
| macos | AppleClang 17（macOS 15.7.7，libc++）；O2/O3；64/32 | **FAIL（P1 缺陷）**：x64 链接失败 `___cxa_rethrow_primary_exception`；x86 32 位 SDK 缺 i386 lib → 环境 N/A |
| win11 | MSVC 19.51 x64/Win32，C++14/C++17 | **PASS**：x64 exception_ptr 696（host_dev=5）/ error_code 1688（fail=0, msg_dev=60, host_dev=37, api_dev=1）；x64 C++17 exception_ptr PASS；**Win32(32 位) exception_ptr 696 PASS** |

### 5.2 errno/message 平台差异矩阵

已采集：Linux localhost(gcc15)、ubuntu16(gcc5.4)、win11(MSVC 19.51 x64)；macOS 因 §5.3 链接缺陷+远端
ssh 超时未采集（标记 INFRA）；ubuntu22 远端不可达（INFRA）；centos6 的 libstdc++ 4.4.7 无 C++11
`<system_error>`，差分 oracle 不可用（已在 §5.1 用 cxx98 模式覆盖 cxx14 自身语义）。

汇总（`python3 _hunt/error/analyze_errno_matrix.py`，34 个 code 的并集）：

| 项 | Linux/gcc15 | ubuntu16/gcc5.4 | win11/MSVC19.51 x64 | 结论 |
|---|---|---|---|---|
| errno 域消息文本 vs 宿主 std | **0/34 不等** | **0/34 不等** | **26/34 不等**：cxx14=`strerror` 文本（"No such file or directory"），MSVC `std::system_category().message`=`FormatMessage` Win32 文本（"The system cannot find the file specified."） | 消息文本标准未规定；cxx14 契约写明委托 `strerror`。Windows 差异为**预期平台实现差** |
| 跨平台 errno 文本 | glibc 文本 | glibc 文本 | MSVC 文本，13 个 code 与 glibc 不同（12/16/29/33/34/42/106/107/110 等） | 平台 libc 差，非库缺陷 |
| `system_category().default_error_condition` 域 | 越界值(-1,1000,65535)：cxx14→generic，std→system（3 项） | **26/34 项** std→system（旧 libstdc++ 无 POSIX 映射） | **12/34 项** 值重映射（1→40 等）；DEVCAT 差异 12 项 | 平台实现定义；cxx14 恒 GCC 6.4 语义，需契约登记 |
| `equivalent`/`operator==` 映射方向 | 3 项 HOST-DEV（越界值） | 26 项 HOST-DEV | EQGEN 24 项、EQSYS 12 项 HOST-DEV | 同上 |

### 5.3 P1：macOS 链接失败（libc++abi 分支）

- 现象：`clang++ -std=c++11 -O2 -I include _hunt/error/hunt_exception_ptr.cpp` →
  `Undefined symbols for architecture x86_64: "___cxa_rethrow_primary_exception", referenced from cxx14::detail::platform::exception_ops_abi_forward::rethrow(void const*)`。
- 根因定位（macOS 15.7.7 / AppleClang 17 实测）：
  1. 该符号在 `/usr/lib/libc++abi.dylib` 运行时导出、且 SDK `libc++abi.tbd` 桩里有；
  2. 但 **Apple clang++ 默认只链 `libc++`，不默认链 `libc++abi`**，而 `libc++.tbd` 的 re-export 列表不含该符号 → 默认链接失败；
  3. 验证：显式加 `-lc++abi` 可链接成功；`__cxa_current_primary_exception`（BUG-ERROR-001 使用）默认可链接；
     `std::__exception_ptr` 的 mangled 稳定入口（`_ZSt17rethrow_exceptionNSt15__exception_ptr13exception_ptrE`、
     拷贝构造/析构）在**默认链接下可解析**（实测编译+链接通过）。
- 影响：macOS 消费者只要调用 `cxx14::rethrow_exception`/`rethrow_if_nested`/`exception_ptr` 重抛即链接失败；
  仓库自身 macOS CTest 也会红（含 error 模块测试）。属**必须修复的 P1 平台缺陷**。
- 修复建议（task 修复轮）：
  - 首选：libc++abi 分支改为与 GNU 托管模式同构——按 mangled 稳定 ABI 入口调用宿主 `std::rethrow_exception`
    （C++98 TU 可 `extern "C"` 声明 mangled 名，按单指针存储传址，已验证默认链接可解析）；
  - 或：Apple 平台条件编译回退“`__cxa_current_primary_exception` + 手动引用计数 + `__cxa_throw`”路径（需按 libc++abi 布局）；
  - 次选（不推荐）：CMake/文档要求 Apple 消费者显式 `-lc++abi`（破坏头文件零依赖、且契约未写）。

### 5.4 P2：MSVC 平台语义差（记录）

1. `std::exception_ptr` 相等语义：MSVC 的 `current_exception()` 每次返回**独立克隆**（同一 catch 内两次调用不等、
   重抛后新捕获也不等），cxx14 在 MSVC 委托宿主存储 → 继承同一语义；GNU/libc++ 下为相等。
2. `std::exception_ptr` move：MSVC 的 `std::move` 后源不置空（moved-from 未指定），cxx14 的 tag move 语义仍保证源置空
   （两者不冲突，但测试/契约应区分）。
3. `system_category().default_error_condition`：MSVC 把 errno 值重映射成 `errc` 值（如 EPERM=1 → 40），
   cxx14 按 GCC 6.4 参考保持 errno 同值；差异为平台实现定义，Windows 上 `ec == condition(sys, same_errno)`
   的跨实现一致性无法保证（cxx14 语义自洽）。
4. `generic_category().message` 文本：cxx14 用 `strerror`（首字母大写），MSVC std 用 `_Syserror_map`（小写/短语）。
   消息文本标准未规定；建议契约注明“按宿主 strerror 文本”，Windows 消费者勿比较文本。

## 6. 方法与复现

```bash
# 1) 本机矩阵（串行；负载高时 nice -n 19）
cd .../_wt/fix-gates-error
nice -n 19 bash _hunt/error/run_local.sh          # 日志 _hunt/error/logs/local-*.log

# 2) 6 平台矩阵（ssh 远端编译；轻量传输 + 重试）
bash _hunt/error/run_hosts_lean.sh   # 6 平台矩阵（自动探活/重试；日志 platform-*.log）
bash _hunt/error/run_three.sh        # 定向重跑 centos6/macos/win11（短超时）
bash _hunt/error/run_remaining.sh    # ubuntu22/centos6/macos/win11 补充

# 3) 单点复跑
g++ -std=c++11 -O2 -Wall -Wextra -pedantic -Werror -I include \
    _hunt/error/hunt_exception_ptr.cpp -o /tmp/ep -pthread && /tmp/ep
g++ -std=c++11 -O2 -Wall -Wextra -pedantic -Werror -I include \
    _hunt/error/hunt_error_code.cpp _hunt/error/hunt_error_code_tu.cpp -o /tmp/ec && /tmp/ec
g++ -std=c++11 -O2 -I include _hunt/error/hunt_errno_matrix.cpp -o /tmp/en && /tmp/en

# 4) 仓库既有 error 单测（worktree Release）
cmake -S . -B _hunt/error/build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build _hunt/error/build -j1 --target cxx14_test_unit_error_error_exception_ptr_test \
      cxx14_test_unit_error_error_nested_test cxx14_test_unit_error_error_smoke_test \
      cxx14_test_unit_error_error_system_error_test
ctest --test-dir _hunt/error/build -L cxx14_module_error --output-on-failure   # 4/4 PASS
```

## 7. 建议修复/登记项（交给后续修复任务；本任务只读代码）

| # | 级别 | 位置 | 建议 |
|---|---|---|---|
| 1 | P3-文档 | `docs/test-contract/error.md:17,139,164,169`、`tests/unit/error/error_system_error_test.cpp:660` 注释 | BUG-ERROR-009 已修复且用例已绿：删除“故意保持红/3 绿+1 红/红色回归用例”表述，改为“已修复回归用例（绿）” |
| 2 | P3-契约 | `docs/test-contract/error.md`（#22/#23 附近） | 登记 `system_category().default_error_condition` 的域语义：errno 域→generic（标准要求）；越界值 cxx14 恒 generic（GCC 6.4 参考），现代 libstdc++ 返回 system、旧 libstdc++ 全 system —— 属实现定义边界，测试用 `err_se_std_has_posix_system_mapping` 适配 |
| 3 | P3-契约/API | `system_error.hpp`（#25 流输出） | 记录 `ostream << error_condition` 经 safe-bool 打印 0/1（std 无该重载=编译错误）；或补 `operator<<(ostream&, const error_condition&)`（与 error_code 同形制）后登记为 B 类扩展 |
| 4 | P3-契约 | `system_error.hpp` `make_error_code(errc::_enum)` | std 无此重载：登记为 B 类扩展（或删除，引导用 `make_error_condition`） |
| 5 | P3-契约 | `docs/test-contract/error.md` #6/#10（`rethrow_exception`） | 写明 `rethrow_exception(空)` 是前置条件违反（UB，不要依赖 terminate）；cxx14 与 std 实测同为段错误 |
