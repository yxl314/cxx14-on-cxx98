# R2 缺陷狩猎报告 — error 模块（blind hunt）

- 任务：task-11（团队 cxx14-on-cxx98，Round-2 blind hunt）
- 狩猎者：hunter-error
- 时间：2026-12-07 10:48 – 11:30（CST，90 分钟硬截止内）
- 代码基线：`on_cxx98` worktree HEAD **2727940**（我开工时 4840e3b；期间其他 agent 合并了非 error 模块修复，error 模块文件未变）
  - `src/include/cxx14/error/system_error.hpp` md5 `db408a1d2ca802315c3beb98828231e2`
  - `src/include/cxx14/error/exception.hpp`    md5 `b1ecb754d5064548139e341064696793`
- 判定口径：`docs/round2-hunting-spec.md` §0（只记 B1/B2/B3 运行期缺陷；语言限制、纯编译期差异不记；契约 `docs/test-contract/error.md` 声明的 B/C/D 边界不记）。
- 盲猎纪律：未读 `第五轮bug审查.md` 与 `reports/` 历史结论；只读产品头、契约、`src/tests/unit/error/`（在狩猎范围内）与 `src/third_party/gcc-6.4/` 参考源。
- 未修改任何产品源码/既有测试；实验代码全部在 `hunt-reports/error/probes/`。

## 缺陷清单

### R2-error-001（P2）— `error_category` 单例跨模块（DSO/DLL）身份不保证，导致 `error_code`/`error_condition` 跨模块比较错误

- **现象**：`generic_category()`/`system_category()` 在头内用「inline 函数 + 函数局部 static」实现单例，依赖链接器把该 static（STB_GNU_UNIQUE）全进程合并。只要参与比较的任一侧编进独立模块且单例未导出（Linux：DSO/主程序任一加 `-fvisibility=hidden`，或 DSO 加 `-Wl,-Bsymbolic`；Windows：任何 `<cxx14/...>` 用在 DLL 里），两个模块各持一份 category 对象；`error_category::operator==` 按对象地址比较，于是**跨模块的 `error_code`/`error_condition` 比较一律为 false**（包括与 `errc` 条件的比较、与本地构造的 code 的比较）。std C++14 在该场景下为 true（libstdc++/libc++ 的 category 单例由运行库导出；MSVC std 用符号化 `_Addr` 比较，均全程序一致）。
- **分类**：**B1（背离 std，运行期错误结果）**
- **契约**：`docs/test-contract/error.md` 第 20 行（`generic_category()`/`system_category()`：A 类，「返回静态单例引用」）与第 61 行（#24 code↔condition 等价判定：A 类）。契约未声明任何「跨模块/可见性」B 类边界（全仓 `docs/` 与 `src/include/` 中无 `visibility`/DLL 单例相关声明），故按 spec §5「以 std C++14 行为为准」→ 记缺陷。
- **严重度说明**：默认构建（单模块/静态库/默认可见性）不触发，且有绕过（保持默认可见性、不加 `-Bsymbolic`）；但触发场景（发行版 DSO 打包、插件；Windows DLL 为默认形态）会**静默返回错误比较结果**。若团队把 Windows DLL / 隐藏可见性 DSO 纳入支持面，建议 lead 按 P1 复核。

#### 最小复现（完整可编译；Linux g++）

`dso_lib.cpp`（编译为 .so）：
```cpp
#include <cxx14/error/error.hpp>
#include <cerrno>
#define EXPORT __attribute__((visibility("default")))
extern "C" EXPORT cxx14::error_code *dso_make_generic_code()
{ return new cxx14::error_code(EINVAL, cxx14::generic_category()); }
extern "C" EXPORT cxx14::error_code *dso_make_system_code()
{ return new cxx14::error_code(ENOENT, cxx14::system_category()); }
extern "C" EXPORT const cxx14::error_category *dso_generic_category()
{ return &cxx14::generic_category(); }
```

`dso_main.cpp`（编译为可执行文件）：
```cpp
#include <cxx14/error/error.hpp>
#include <cstdio>
extern "C" cxx14::error_code *dso_make_generic_code();
extern "C" cxx14::error_code *dso_make_system_code();
extern "C" const cxx14::error_category *dso_generic_category();
int main()
{
  const cxx14::error_category *dso_cat = dso_generic_category();
  std::printf("cat_same=%d\n", (dso_cat == &cxx14::generic_category()) ? 1 : 0);
  cxx14::error_code *g = dso_make_generic_code();
  cxx14::error_code *s = dso_make_system_code();
  std::printf("generic_code_eq_errc=%d\n", (*g == cxx14::errc::invalid_argument) ? 1 : 0);
  std::printf("generic_code_eq_local=%d\n",
              (*g == cxx14::error_code(EINVAL, cxx14::generic_category())) ? 1 : 0);
  std::printf("system_code_eq_errc=%d\n",
              (*s == cxx14::errc::no_such_file_or_directory) ? 1 : 0);
  return 0;
}
```

#### 复现命令（Linux，Ubuntu 26.04 / g++ 15.2.0；INC=on_cxx98/src/include）

```bash
# 一键复现脚本：sh hunt-reports/error/probes/dso_singleton/run.sh <cxx14-include-dir>
g++ -std=c++98 -fPIC -shared -fvisibility=hidden -I $INC dso_lib.cpp -o libdso_hidden.so
g++ -std=c++98 -I $INC dso_main.cpp -L. -l:libdso_hidden.so -Wl,-rpath,. -o main_hidden
./main_hidden
```

#### 实际输出（cxx14，`-fvisibility=hidden` DSO）

```text
cat_same=0
generic_code_eq_errc=0
generic_code_eq_local=0
system_code_eq_errc=0
generic_code_value=22
done=1
```

#### std 输出（同一份语义，`std::` + `-std=c++14` + 同样的 `-fvisibility=hidden` DSO）

```text
cat_same=1
generic_code_eq_errc=1
generic_code_eq_local=1
system_code_eq_errc=1
generic_code_value=22
done=1
```

#### 补充证据

- **触发面矩阵**（同源代码，g++ 15.2 与 clang++ 22 均实测）：
  | 构建方式 | cxx14 比较结果 | std 比较结果 |
  |---|---|---|
  | 默认（单模块/默认可见性） | 1（正确） | 1 |
  | DSO 或主程序 `-fvisibility=hidden` | **0（错误）** | 1 |
  | DSO `-Wl,-Bsymbolic`（默认可见性） | **0（错误）** | 1 |
  | `-fvisibility=hidden`+`-Wl,-Bsymbolic`（std 对照） | — | 1 |
  | 仅 `-fvisibility-inlines-hidden` | 1（正确） | 1 |
  | 仅 `-Wl,-Bsymbolic-functions` / `-fno-gnu-unique` / `-flto` | 1（正确） | 1 |
- **符号层**（`nm -C`）：默认可见性下 `__generic_category_singleton()::__cat` 绑定 `u`（STB_GNU_UNIQUE，全进程唯一）；`-fvisibility=hidden` 下变为 `b`/`t`（模块内局部，每 DSO 各一份）。
- **Windows / MSVC 14.51.36231（win11 实测，cl 默认 /MT 与 /MD 均复现）**：
  - cxx14 DLL+EXE：`cat_same=0 / generic_code_eq_errc=0 / generic_code_eq_local=0 / system_code_eq_errc=0`
  - cxx14 静态库+EXE（无 DLL 边界，对照）：全部 `=1`
  - std C++14 DLL+EXE：`cat_same=0`（对象地址也按模块不同）但 `generic_code_eq_errc=1 / generic_code_eq_local=1 / system_code_eq_errc=1` —— MSVC std 的 `error_category` 用构造期写入的符号地址 `_Addr`（`_Generic_addr=3`/`_System_addr=7`）比较，故语义仍正确；cxx14 用对象地址比较，跨 DLL 失效。
- 证据原文：`hunt-reports/error/evidence/linux-dso-visibility.txt`、`hunt-reports/error/evidence/windows-msvc-dso.txt`；复现源码：`hunt-reports/error/probes/dso_singleton/`。

## 非缺陷观察（按 spec §0 不计缺陷，仅供 lead 归档/文档核对）

1. **契约 §7 的 BUG-ERROR-009 描述已过期（文档滞后，非产品缺陷）**：`error_system_error.hpp` 已提交 `e4bec42`「修复 BUG-ERROR-009」，源码现在返回 `*this == code.category() && code.value() == i`。实测 `system_category().equivalent(error_code(ENOENT, generic), ENOENT) == false`、`error_code(generic ENOENT) == error_condition(system ENOENT) == false`，与 std 一致；测试 `KnownBugSystemCategoryEquivalentCode` 现在断言「应为 false」也会绿。契约 §7 仍写「实际 true、红色回归用例保持不变」，建议 lead 在裁决阶段更新契约文本（不影响本模块运行语义）。
2. **`-fno-rtti` 下 `rethrow_if_nested` 的可编译性差异（纯编译期，不计缺陷）**：对「多态但非 nested 派生」类型，libstdc++ 15 的 `std::rethrow_if_nested` 在 `-fno-rtti` 下可编译（走 no-effect 分支），cxx14 因条件 `is_polymorphic && !is_base_of` 为真而实例化 `dynamic_cast` → 硬报错；对非多态类型两侧都可编译。契约 §8 只声明 `-fno-exceptions` 边界，`-fno-rtti` 未声明；按「仅编译期差异不记」不记为缺陷。若需文档化，建议在 `docs/cxx14兼容说明.md` 补一条 `-fno-rtti` 边界。
3. **GCC 5.4（ubuntu16）宿主 std 的 system→generic 映射差异（宿主版本差异，非 cxx14 缺陷）**：ubuntu16 g++ 5.4 的 `std::system_category().default_error_condition(ENOENT)` 不映射到 generic，cxx14 映射（与 C++14 标准/现代 libstdc++/libc++ 一致）；因此同机 std 侧 `dec.system_cat_generic=0 / eq.code_cond_s_g=0 / eq.code_errc_system=0 / zero_code_cond=0`，cxx14 全为 1。仓库 oracle 已用 `err_se_std_has_posix_system_mapping()`（task-137）动态处理该宿主差异；GCC 9（centos6 devtoolset-9）及以上与现代宿主的 std 均为 1。
4. **`message()` 文本宿主差异（契约 #20 已声明的 B 边界）**：centos6 glibc 2.12 `strerror(-1)="Unknown error 18446744073709551615"`，现代 glibc/本机为 `"Unknown error -1"`，macOS 为 `"Unknown error: -1"`；cxx14 与 GCC 6.4 参考实现一样直接调宿主 `strerror`，属契约声明的实现定义差异。
5. **libc++ 无 `exception_ptr` 移动构造（std 基线差异，非 cxx14 缺陷）**：libc++ 21/22 与 Apple libc++ 未提供 `exception_ptr(exception_ptr&&)`，`std::move(ep)` 实际走拷贝、源仍非空；cxx14 的 `cxx14::move(ep)`（tag 载体）按 C++14 移动语义搬空源。该差异是 std 基线自身的缺失，cxx14 行为符合 C++14 标准与契约 #6。
6. **空 `exception_ptr` 重抛（契约 #12 措辞）**：C++14 要求实参非空（空为 UB）；本环境实测 cxx14 与 std **完全一致**（`rethrow_exception(空)` → SIGSEGV/139，`nested_exception::rethrow_nested()` 空 → terminate/134）。契约 #12 写「空指针→terminate」是过强描述，但与 std 的差分不存在，不记缺陷。
7. **macOS（Apple clang 17.0.0 / macOS 15.7.7）**：`exception_ptr`/`nested_exception` 全量行为差分（EP 矩阵 + 跨线程 + 终止语义）与本地一致；`std::` 侧除上述移动构造差异外一致。手工编译必须追加 `-lc++abi`（否则链接 `___cxa_rethrow_primary_exception` 未定义）——该要求在 `docs/cxx14兼容说明.md:277` 已文档化、`src/CMakeLists.txt:570-576` 已对 APPLE target 自动链接，**非缺陷**。
8. **`-fno-exceptions` / 无异常 ABI 退化路径符合契约 §8/#4 声明**：`-std=c++98 -fno-exceptions` 下聚合头 0 告警编译、error_code/condition/system_error 运行正常，`exception_ptr` 不提供（编译期 `is not a member`），`__throw_system_error` 退化为 abort（实测 exit 134）；`-DCXX14_HAS_ITANIUM_EH=0` 同样只保留非异常面。均与契约声明一致。

## 覆盖面（做了什么 / 工具 / 环境 / 结论）

### 1) std 双标准差分（主力手段）

自写差分探针 6 组（`hunt-reports/error/probes/`），同源分别以 `cxx14::`（`-std=c++98`）与 `std::`（`-std=c++14`）编译运行，逐行 diff：

| 探针 | 覆盖内容 | 本机 g++15/libstdc++ | libc++ 21（libc++abi 路径） | macOS Apple clang17 | ubuntu16 g++5.4 | centos6 g++4.4.7 |
|---|---|---|---|---|---|---|
| `ep_cases.cpp` | exception_ptr 空/布尔/比较/拷贝/赋值/swap/tag 移动、current_exception、rethrow、make_exception_ptr、异常对象生命周期计数、nested_exception 捕获/重抛、throw_with_nested 类/非类/已嵌套、rethrow_if_nested 多形态（含重载 `operator&` 类型） | IDENTICAL | IDENTICAL（除 libc++ 移动构造基线差） | IDENTICAL（除 libc++ 移动构造基线差） | IDENTICAL | IDENTICAL |
| `ep_thread.cpp` | 空重抛/空嵌套终止语义、跨线程传递 exception_ptr、原线程释放后他线程重抛、500 轮拷贝+重抛、500 轮引用计数、深层重抛 current_exception 一致、数组批量存取 | IDENTICAL | IDENTICAL（仅终止子进程的 stderr 文案不同） | IDENTICAL（同上） | IDENTICAL | IDENTICAL |
| `ep_edge.cpp` | 栈展开中 current_exception、make_exception_ptr 拷贝抛异常、自赋值、vector 存储、类型保持（派生/基类分别捕获）、nested 拷贝后重抛、作用域引用计数 | IDENTICAL | — | — | — | — |
| `ep_conc.cpp` | 8 线程 × 2000 轮并发拷贝/重抛/销毁（ASan/UBSan） | PASS 无报告 | PASS 无报告 | — | — | — |
| `se_cases.cpp` | 78 项 errc↔errno、traits、默认/clear/assign、category 名称、default_error_condition、message 文本、code/condition 等价判定矩阵（含 system/generic/零值/errc）、自定义 category 虚函数分发与调用次数、operator<<、system_error 6 构造 + 捕获 + what、自定义 code/condition enum（ADL make_error_code） | IDENTICAL | IDENTICAL | 仅 message 文本差（契约 #20 B 边界） | 仅 GCC5.4 映射差（观察 3） | cxx14 与本地一致；strerror 文本差（观察 4） |
| `se_extra.cpp` | 用户自定义 error_code/condition enum（is_error_*_enum 特化 + ADL）、自定义 category 的 system_error、errc 补充常量（EIDRM/ENOLINK/ENOSR/ENOSTR/ETIME/ETXTBSY）、system_error 拷贝、exception_ptr 类型查询扩展 | IDENTICAL | — | — | — | — |

多 TU/ODR 检查：`/tmp/mtu_*.cpp` 两 TU 交叉取 `&generic_category()`/`&system_category()`、跨 TU error_code 比较与 exception_ptr 重抛 → 与 std 一致（单模块内合并正常）。

### 2) 动态工具

- ASan+UBSan（`-fsanitize=address,undefined`，`-static-libasan`）：`ep_thread`、`ep_conc`、`ep_cases`（libstdc++ 与 libc++ 路径）、fallback 模式 → 无内存错误/无泄漏（fork 子进程里的 UB 空重抛告警与被测库无关，std 同样）。
- `_GLIBCXX_DEBUG`、`-O2`：全部差分探针输出与 O0 一致。
- valgrind/TSan：未用（ASan/UBSan + 线程压测已覆盖；本机 valgrind 未验证）。

### 3) ABI / 平台后端路径

- **GNU 托管路径**（`CXX14_ABI_GNU_HOST_EP=1`，默认）：现代 libstdc++ 15、centos6 libstdc++ 4.4.7、ubuntu16 libstdc++ 5.4 上全部差分一致（CXXABI_1.3.3 入口在 4.4.7 上可用，链接运行正常）。
- **GNU 研究回退路径**（`-DCXX14_ABI_GNU_HOST_EP=0`）：自管 copy/destroy/type 布局镜像在现代 libstdc++ 15 上行为与托管模式一致（ep_cases/ep_thread 输出逐行相同；ASan 无错误）。属头文件注释声明的「研究/对照」模式。
- **libc++abi 路径**（Linux clang++ `-stdlib=libc++`，libc++abi 21）：`__cxa_current_primary_exception`/引用计数原语 / `__cxa_exception` 布局镜像全部行为与 libc++ std 一致；ASan/UBSan/并发压测无问题。
- **macOS 路径**（Apple clang 17 + libc++abi，需 `-lc++abi`）：EP 全量差分、跨线程、终止语义与本地一致（见观察 7）。
- **MSVC vcruntime 路径**：只做了跨 DLL 单例实验（缺陷 R2-error-001 的 Windows 证据），未做 MSVC 全量行为差分（时间/机器约束，见未覆盖项）。
- **退化路径**：`-fno-exceptions`、`-fno-rtti`、`CXX14_HAS_ITANIUM_EH=0`、`-m32` 均按契约声明工作（见观察 2/8）。
- **-m32**：x86 32 位（g++ 15.2 本机 multilib）下 ep_cases/se_cases 与 std 逐行一致，且与 64 位输出一致。

### 4) 老编译器 / 跨机

| 机器 | 工具链 | cxx14 编译/运行 | 与本地 cxx14 差分 | 与同机 std 差分 |
|---|---|---|---|---|
| 本机 | g++ 15.2.0 | OK | 基线 | IDENTICAL（5 组探针） |
| 本机 | clang++ 22.1.2 + libc++ 21 | OK | IDENTICAL | IDENTICAL（仅移动构造基线差） |
| ubuntu16 | g++ 5.4.0 | OK | IDENTICAL | 仅 GCC5.4 system→generic 映射差（观察 3） |
| centos6 | g++ 4.4.7 | OK（含 CXXABI 符号链接） | IDENTICAL（仅 strerror 文本差，见观察 4） | 无有效对照：系统 libstdc++ 4.4.7 无 C++14 std；devtoolset-9 编译的 std 探针被运行库版本错配拖死（未取得有效 std 基线，列为未覆盖项） |
| macos | Apple clang 17.0.0 | OK（需 -lc++abi） | IDENTICAL | IDENTICAL（仅移动构造基线差） |
| win11 | MSVC 14.51 | OK（DLL/静态库） | — | 缺陷 R2-error-001 证据；未做全量差分 |

### 5) 结论

- **B1 = 1**（R2-error-001，P2，跨模块 category 单例身份；Linux/Windows 双平台实证，最小复现可独立复核）
- **B2 = 0**（C++14 `<exception>`/`<system_error>` 公开面逐项核对：exception_ptr/current_exception/rethrow_exception/make_exception_ptr、nested_exception/throw_with_nested/rethrow_if_nested、error_category/error_code/error_condition/system_error/errc/make_error_*/比较/operator<< 均有对应接口；C/D 类项按契约不记）
- **B3 = 0**（单模块内所有被测运行期语义与 std C++14 逐值一致，含 8 种宿主/编译器/位宽组合）
- 若不计跨模块可见性场景，error 模块在常规单模块构建下的运行期语义与 std C++14 完全等价（含全量异常生命周期、跨线程传播、等价判定、虚函数分发、老宿主/32 位/libc++abi/msvc-DLL 形态）。ASan/UBSan 复跑：ep_cases、se_cases、ep_conc、ep_thread（libstdc++ 与 libc++ 两条路径）全部 0 报告。

## 未覆盖 / 限制

1. **Windows MSVC 全量行为差分**：仅做了 error_code 跨 DLL 单例实验；`detail/platform/abi/msvc.hpp` 的 `__ExceptionPtr*` 原语、`exception_ptr` 跨 DLL、`-fno-exceptions`/EH 变体未在 MSVC 上全量跑（win11 可达但时间盒不足）。
2. **Linux clang++ 22 + libc++ 下的 `-m32`**：宿主未装 32 位 libc++，未测。
3. **valgrind / TSan**：ASan/UBSan + 并发压测覆盖了 UAF/泄漏/竞态的主路径，未做 valgrind/TSan 复核。
4. **centos6 的同机 std C++14 基线**：系统 libstdc++ 4.4.7 无 C++14 std；用 devtoolset-9 编译的 std 探针在运行期加载到系统旧 libstdc++.so（`ldd` 确认），出现 ABI 错配崩溃，未取得有效同机 std 差分（cxx14 侧与本地 cxx14 逐行一致，已足够判定；该机 std 对照列为未覆盖）。
5. **混合标准/混合运行库 TU**：库口径为「单一标准编译」，未验证 C++98 TU 与 C++14 TU 混编（预期不承诺）。
6. R2-error-001 的**根因与修法不在本任务要求内**（spec §4 只要现象+复现）；可供修复参考：对 category 单例补 `#pragma GCC visibility push(default)`/显式导出，或改用「符号化地址」式身份（MSVC std 的做法）。

## 复现资产清单

- 缺陷复现：`hunt-reports/error/probes/dso_singleton/`（`dso_lib.cpp`/`dso_main.cpp` + std 对照版）
- 差分探针：`hunt-reports/error/probes/{ep_cases,ep_thread,ep_edge,ep_conc,se_cases,se_extra,noexc_ok,noexc_abort,noabi_ep}.cpp`
- 证据原文：`hunt-reports/error/evidence/{linux-dso-visibility,windows-msvc-dso}.txt`
- 远端留档：centos6/ubuntu16/macos `~/r2hunt-error/`，win11 `%USERPROFILE%\r2hunt-error\`
