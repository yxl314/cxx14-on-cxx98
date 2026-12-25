# cxx14 平台层（detail/platform/）

本目录是「平台/编译器差异」的唯一收口：原始平台宏 → 归一化能力宏/单值 ID →
业务头派生使用。业务头不出现原始宏、系统头、裸属性/汇编，也不做编译器身份/后端
选择分支；`gates/source_cross_platform/platform_guard.py` 把纪律变成门禁（R1–R8 FAIL，R9 建议级）。

## 分层与职责

| 路径 | 职责 | 允许原始宏/系统头/属性/asm |
|---|---|---|
| `detect.hpp` | 唯一探测边界：原始宏 → 归一化能力宏/平台 ID（不含系统头）；语言标准版本探测的唯一例外在 `compiler/type_traits_language.hpp`（见 R5 政策例外） | 是（唯一探测点） |
| `platform.hpp` | 总伞头：detect + select/* + compiler 聚合 + os/backend glue | 否（经条件 include 带当前 OS 后端系统头） |
| `select/` | 平台 ID 枚举、`platform_traits<id>` 能力查询、`platform_backend<id>` 后端类型、`exception_ptr_ops<id>` ABI 操作分发 | 否（只消费归一化宏/ID） |
| `support/` | 无模块 owner 的基础设施头（addressof、aligned_buffer、callable_store、traits_minimal、pre47_compat 等）；模块头不得直连 | 是（平台层内部头） |
| `compiler/` | 编译器族/版本、能力宏（traits）、语言标准档与 constexpr/noexcept 映射（`type_traits_language.hpp`、`constexpr_spec.hpp`、`noexcept_spec.hpp`）、属性/语法扩展、内建、类型 trait 探测、原子后端探测、诊断 pragma、C++98 扩展类型 | 是 |
| `os/{posix,win32,single}/` | gthread 线程原语、clock 时钟原语、wait_address 地址等待原语 | 是 |
| `os/backend.hpp` | 当前 OS 后端 glue：`backend_clock` / `backend_wait_address`、时钟源单值 ID、`CXX14_CHRONO_HAS_MONOTONIC_CLOCK` | 否（只做 include 选择/派生） |
| `arch/` | cache line / 原子宽度判定 | 是 |
| `abi/` | Itanium EH / MSVC EH 后端、符号前缀、异常 ABI 选择、exception_ptr 宿主运行时后端单值选择 | 是 |

## 维度模型

**主维度（探测事实，detect.hpp）**：OS/线程后端（POSIX / Win32 / SINGLE）、编译器族
（GNU / Clang / MSVC）、架构（x86 / x86_64 / ARM / ARM64，未知族三者皆 0）、异常 ABI
（Itanium / MSVC）。对应能力宏 `CXX14_PLATFORM_*`、`CXX14_COMPILER_{GNU,CLANG,MSVC}`、
`CXX14_ARCH_*`、`CXX14_ABI_{ITANIUM,MSVC}`；OS 轴另导出单值 token
`CXX14_PLATFORM_ID`（`id_posix/id_win32/id_single`，TMP 分发用）。编译器/架构/ABI
三轴不导出预处理 ID token：能力宏 + 枚举（`select/platform_id.hpp`）已足够，避免
「定义后零引用」的导出面。

**派生选择（单值 ID，各一个 owner）**：

| 维度 | 单值选择宏 | owner | 取值 |
|---|---|---|---|
| 线程/OS 后端 | `CXX14_GTHREAD_{PTHREAD,WIN32,SINGLE}` + `CXX14_PLATFORM_ID` | `detect.hpp` | 三套 OS 后端 |
| 原子后端 | `CXX14_ATOMIC_BACKEND_ID` | `compiler/atomic_backend.hpp` | `LOCK/SYNC/ATOMIC/MSVC`（能力：`CXX14_HAS_{ATOMIC_BUILTINS,SYNC_BUILTINS,MSVC_ATOMIC,ALWAYS_LOCK_FREE}`） |
| 时钟源 | `CXX14_CLOCK_SOURCE_ID` | `os/backend.hpp`（POSIX 子档由 `os/posix/clock.hpp` 的 `CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID` 提供） | `GETTIMEOFDAY/SYSCALL_CLOCK_GETTIME/LIBC_CLOCK_GETTIME/WIN32_QPC/NONE` |
| exception_ptr 宿主运行时 | `CXX14_EP_BACKEND_ID` | `abi/select.hpp` | `HOST_LIBSTDCXX/LIBCXXABI/MSVC_VCRUNTIME/UNAVAILABLE` |
| libc++ exception_ptr ABI 代次 | `CXX14_EP_LIBCXX_ABI_ID` | `abi/select.hpp` | `OLD/NEW` |

派生链只允许「一次推导」：`os/backend.hpp` 由 `CXX14_CLOCK_SOURCE_ID` 派生
`CXX14_CHRONO_HAS_MONOTONIC_CLOCK`；公共 `chrono/chrono.hpp` 再由其派生文档化公开
能力宏 `CXX14_CHRONO_HAS_STEADY_CLOCK`（不得另起一套判断）。`atomic_backend.hpp`
按能力集直接消费 `CXX14_HAS_ATOMIC_BUILTINS` / `CXX14_HAS_SYNC_BUILTINS` /
`CXX14_HAS_MSVC_ATOMIC` / `CXX14_HAS_ALWAYS_LOCK_FREE`（无旧名派生层）。EH 维度由
`CXX14_HAS_ITANIUM_EH` / `CXX14_HAS_MSVC_EH` 能力 + `CXX14_EP_BACKEND_ID` 单值选择
共同表达。

**用户覆盖轴（-D，语义保持）**：`CXX14_GTHREAD_SINGLE`、`CXX14_PLATFORM_NO_POSIX`、
`CXX14_PLATFORM_NO_SYSCALL`、`CXX14_ATOMIC_FUTEX_NO_LINUX`、
`CXX14_FORCE_{ATOMIC,SYNC,LOCK}_BACKEND`、`CXX14_HAS_ITANIUM_EH` /
`CXX14_HAS_MSVC_EH`、`CXX14_EP_LIBCXX_ABI_ID`、`CXX14_CHRONO_HAS_STEADY_CLOCK`
及测试钩子 `CXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY` /
`CXX14_DETAIL_POSIX_CLOCK_TEST_MONOTONIC_FAIL`。

## 三层宏命名

1. **探测原始宏**（只有 `detect.hpp` 与各后端轴可见）：`_WIN32` / `__GNUC__` /
   `_MSC_VER` / `__EXCEPTIONS` / `__has_builtin` / 架构宏等。业务头零容忍（R1）。
2. **归一化层**：
   - 能力宏 `CXX14_HAS_<CAP>` / `CXX14_COMPILER_HAS_<CAP>` /
     `CXX14_COMPILER_<FAMILY>_{BEFORE,AT_LEAST}_<VER>` / `CXX14_TT_*` /
     `CXX14_CHRONO_HAS_*`（公共业务头只允许这一类进条件分支；白名单集中在
     `platform_guard.BUSINESS_ALLOWED_CAPABILITY_PATTERNS`）。
   - 单值选择 `CXX14_<AXIS>_ID`（每个宏只有一个定义文件，R6）。
3. **派生使用层**：`CXX14_HAS_ATOMIC_BUILTINS` 等能力宏、`CXX14_CHRONO_HAS_STEADY_CLOCK`、
   `CXX14_COMPILER_MEMORY_BARRIER` 等消费名；非导出的实现细节统一
   `CXX14_DETAIL_*`，并在包含窗口末尾 `#undef`（窗口宏）。
   `CXX14_DETAIL_CONSTEXPR` / `CXX14_DETAIL_NOEXCEPT` 等「声明修饰宏」是持久宏
   （随每个声明保留、不 `#undef`，逐声明被消费），不属于窗口宏/R7 死宏。

## 语言标准档与 constexpr/noexcept 映射（1.1.6）

语言标准档只在 `compiler/type_traits_language.hpp` 探测一次（R5 政策例外，唯一
允许原始 `__cplusplus` / `_MSVC_LANG` 的库头），再由 `constexpr_spec.hpp` /
`noexcept_spec.hpp` 映射为声明修饰宏：

| 宏 | 定义文件 | C++98 | C++11 | C++14+ | MSVC（VS2015+） |
|---|---|---|---|---|---|
| `CXX14_TT_CXX11` | `compiler/type_traits_language.hpp` | 0 | 1 | 1 | `_MSVC_LANG >= 201103L` 或 MSVC 兜底 1 |
| `CXX14_TT_CXX14` | 同上 | 0 | 0 | 1 | `_MSVC_LANG >= 201402L` 或 MSVC 兜底 1 |
| `CXX14_TT_CXX11_EXPR_PROBE` | 同上 | 0 | GCC ≥ 4.7 且非 Clang 为 1 | 同 C++11 | 0 |
| `CXX14_TT_CXX11_CONSTEXPR` | 同上 | 空 | `constexpr` | `constexpr` | `constexpr`（B5：仅 `integral_constant` 用） |
| `CXX14_DETAIL_CONSTEXPR` | `compiler/constexpr_spec.hpp` | 空 | 空 | `constexpr` | `constexpr` |
| `CXX14_DETAIL_NOEXCEPT` | `compiler/noexcept_spec.hpp` | `throw()`（GCC/Clang） | `noexcept` | `noexcept` | `noexcept` |

判定口径：

- `CXX14_TT_CXX14` 优先 `_MSVC_LANG >= 201402L`（VS2015 Update 3+ 定义），MSVC 回退到
  `CXX14_COMPILER_MSVC` 判定为 1（VS2015+ 无 `/std:c++98` 档，语言语义恒 C++14），
  其余编译器按 `__cplusplus >= 201402L`；`CXX14_TT_CXX11` 同理用 201103L。
- `CXX14_DETAIL_CONSTEXPR` 由 `CXX14_TT_CXX14` 驱动：C++14+ 展开 `constexpr`，
  C++98/C++11 展开为空（C++11 常量表达式语义不承诺，登记 B 类边界；公共头不写
  `#if __cplusplus`）。`CXX14_DETAIL_NOEXCEPT` 由 `CXX14_TT_CXX11` 驱动：C++11+
  与 MSVC 展开 `noexcept`，纯 C++98 GCC/Clang 展开 `throw()`（MSVC 的 `throw()`
  跨函数不强制 terminate，故走 `noexcept`）。
- include 关系：`constexpr_spec.hpp` 只 include `type_traits_language.hpp`；
  `noexcept_spec.hpp` include `type_traits_language.hpp` + `constexpr_spec.hpp`；
  `platform.hpp` 聚合 compiler 子头时直接 include `compiler/constexpr_spec.hpp`，
  不直接 include `noexcept_spec.hpp`（后者由各模块头与 abi/select/support 头按需
  直接 include）。`CXX14_TT_CXX14` 另被 `concurrency/mutex.hpp` 的条件分支消费
  （B#31 静态初始化/C++14 字面类型口径），`CXX14_TT_CXX11_CONSTEXPR` 被
  `type_traits/type_traits.hpp` 的 `integral_constant` 消费。

## 业务头纪律（platform_guard 机器校验）

R1 不得出现原始 OS/编译器/架构/ABI 宏；R2 不得包含平台系统头；R3 不得写裸
`__attribute__`/`__declspec`；R4 不得写内联汇编；R5 不得按语言标准版本分支
（`__cplusplus`/`_MSVC_LANG`/`CXX14_LANG_VERSION` **默认全仓零容忍**）。

**R5 政策例外（用户裁决 A1/A2/A3/A4/B5；1.1.6 扩为 C++14 档）**：type_traits 的
platform 层允许标准版本分支，但**精确到唯一文件** `compiler/type_traits_language.hpp`
（platform_guard 的 `tt_language` owner zone）；该文件把 `__cplusplus` / `_MSVC_LANG`
归一化为 `CXX14_TT_CXX11`（`>= 201103L`）、`CXX14_TT_CXX14`（`>= 201402L`，MSVC
`_MSVC_LANG` 优先、`CXX14_COMPILER_MSVC` 兜底）、`CXX14_TT_CXX11_CONSTEXPR`、
`CXX14_TT_CXX11_EXPR_PROBE`。公共业务头只用平台层映射出的 `CXX14_DETAIL_CONSTEXPR` /
`CXX14_DETAIL_NOEXCEPT`（声明修饰，不引入语言标准分支）与 `CXX14_TT_*` 平台宏，
不写 `#if __cplusplus` / `#if _MSVC_LANG`；detect/其它后端轴/select/平台核心与其它
16 个模块仍按「纯 C++98、零语言标准分支」零容忍。

R5+ 公共业务头（`include/cxx14/<module>/**`，非 detail）条件分支**禁止**直接使用
编译器身份/后端选择宏：`CXX14_COMPILER_{MSVC,GNU,CLANG,OTHER,VERSION}`、
`CXX14_GTHREAD_*`、`CXX14_ABI_*`、`CXX14_ATOMIC_{BACKEND,USE}_*`、
`CXX14_PLATFORM_*`；只允许能力宏（见上）。当前例外表只有
`platform_guard.R5_IDENTITY_EXCEPTIONS`：atomic 模块公开头本身即后端实现体，原子
分派与 GCC 原文代码同 TU（单值 ID/能力宏仍由平台层唯一探测），把分派下沉到 detail
属模块布局重构，不在宏分支重构范围。例外表是逐条 (文件, 宏, 理由) 三元组，禁止
目录级/前缀通配。

R6 选择宏单 owner：选择宏只允许一个文件 `#define`；include-window 宏必须登记
`SINGLE_OWNER_WINDOW_EXCEPTIONS`（当前为空）。R7 死宏：库头 `#define` 后全仓（去
注释/字符串的代码文本）零引用即 FAIL；自动排除生成族（数字后缀族/`##` 拼接表）、
窗口宏（同仓存在 `#undef`）与 `DEAD_MACRO_CONTRACT_EXCEPTIONS` 中的显式导出契约
（当前为空）。R9 警告级：同一复合条件在 ≥3 个文件重复 → 输出建议清单（不 FAIL）。

## 构建/回归

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j6
ctest --test-dir build --output-on-failure -j6                # 公开模块 403 项（1.1.6 工作树实测）

cmake -S . -B build-infra -DCMAKE_BUILD_TYPE=Release -DCXX14_ENABLE_INFRA_TESTS=ON
cmake --build build-infra -j6
ctest --test-dir build-infra --output-on-failure -j6          # 含门禁 416 项（+13 infra）
```

上述计数为 2026-12-21 当前工作树在 C++14 能力完整编译器上的实测值（269 单元、
17 集成、41 回归、76 C++14 标准模式）；C++14 能力不完整的旧编译器少注册
`tests/cxx14` 的 76 项（公开模块 327 项），coverage 独立配置另 +1（`coverage_gate`，
共 417 项）。

门禁（infra 组，也可手工跑）：

```bash
python3 gates/source_cross_platform/platform_guard.py --repo . --gate && python3 gates/source_cross_platform/platform_guard.py --selftest
python3 gates/header_invocation/layer_guard.py --repo . --gate
python3 gates/source_cross_platform/probe_std_deps.py --repo . --gate
python3 gates/license_and_legal/install_export_guard.py --repo . --gate
python3 gates/anti_fake_green/fake_green_guard.py --repo . --build-dir build-infra --cxx g++ --gate
python3 gates/header_invocation/check_layout.py --repo . && python3 gates/header_invocation/check_test_includes.py --repo .
python3 gates/test_cross_platform/check_contract_refs.py --repo . && python3 gates/test_cross_platform/test_purity.py --repo . --gate
python3 gates/test_cross_platform/run_negative_tests.py --repo . --cxx g++ --jobs 4
```

平台/特性退化编译（`probe_std_deps` 的 S8/S9 自动覆盖，也可手工复现）：

```bash
g++ -std=c++98 -Wall -Wextra -pedantic -I include -fsyntax-only \
    -DCXX14_GTHREAD_SINGLE -DCXX14_PLATFORM_NO_POSIX \
    tests/integration/composite/platform_test.cpp
g++ -std=c++98 -Wall -Wextra -pedantic -I include -fsyntax-only \
    -DCXX14_FORCE_LOCK_BACKEND -fno-rtti -fno-exceptions ...
g++ -std=c++98 -Wall -Wextra -pedantic -I include -fsyntax-only \
    -DCXX14_HAS_ITANIUM_EH=0 ...
```

`-DCXX14_GTHREAD_SINGLE` / `-DCXX14_PLATFORM_NO_POSIX` 下无平台系统头被包含
（SINGLE 后端只用 C 标准 `<time.h>`），线程原语退化为诚实单线程语义。
