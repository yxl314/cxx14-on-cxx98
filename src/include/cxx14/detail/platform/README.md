# cxx14 平台层（detail/platform/）

本目录实现《平台层差异优化方案》的「探测边界 + 局部 TMP 分发 + 条件 include」
结构。P1 搭骨架，P2a/P2b/P3/P4a/P4b/P5 分头实现各轴，P6a 加机器门禁
（`src/tools/platform_guard.py`），P6b 做历史整合。**当前按零容忍口径**：
`config/violations_inventory.json` 仍有 **109 条必修**（平台 detail/基础 detail/跨模块 detail/raw 穿透/存量机制债务），
**当前门禁应 FAIL，全部归零后才恢复**；本目录不提供任何白名单/例外口径，历史清零记录不能当当前通过依据。

## 分层与职责（P6b 架构基线；当前违规清零状态见文首）

| 路径 | 职责 | 允许原始宏/系统头/属性/asm | 状态 |
|---|---|---|---|
| `detect.hpp` | 唯一探测边界：原始宏 → 归一化宏/平台 ID | **是（唯一探测点）** | 完成 |
| `platform.hpp` | 总伞头：detect + select/* + compiler 聚合 + os/backend glue（first batch/B2 扩展） | 否（经条件 include 带当前 OS 后端系统头） | 完成（B2 扩展） |
| `support/` | 原 detail/ 根下无主基础设施头的唯一 owner（ext_shim、cxx98_vocab、callable_store、traits_minimal、aligned_buffer 等 14 头）；模块头不得直连，需经各模块私有 detail 适配层 | 允许（平台层内部头；不含 OS 专属实现） | first batch 归属收口完成 |
| `select/` | 4 轴 ID、`platform_traits<id>` 能力查询、`platform_backend<id>` 后端类型、`exception_ptr_ops<id>` ABI 操作分发 | 否（不出现原始宏/系统头/裸属性） | 完成（P3/P4b/P5 补字段） |
| `compiler/` | 编译器族/版本、属性/语法扩展、内建函数、类型 trait 探测、原子后端探测、C++98 扩展类型、诊断 pragma | 是 | 完成（P4a + P6b 整合） |
| `os/{posix,win32,single}/` | gthread 线程原语、clock 时钟原语、wait_address 地址等待原语 | 是 | 完成（P2a/P2b + P5） |
| `os/backend.hpp`, `os/thread_ops.hpp` | 当前 OS 后端的统一 glue（`backend_clock` / `backend_wait_address` / 静态能力） | 否（只做 include 选择与 typedef） | 完成（P5） |
| `arch/` | cache line / 原子宽度判定（`is_native_atomic_width` 等） | 是 | 完成（P5） |
| `abi/` | Itanium EH / MSVC EH / 符号前缀；ABI 选择与兼容宏 | 是 | 完成（P4b） |

说明：

- `select/` 只消费 `detect.hpp` 的归一化宏/ID；需要平台事实时用
  `platform_traits<CXX14_PLATFORM_ID>` / `platform_backend<CXX14_PLATFORM_ID>`。
- 条件 include（选哪个后端）仍由预处理完成（模板不能条件包含头文件）；
  当前选择点集中在 `detail/concurrency/gthread.hpp`（线程）与
  `os/backend.hpp`（clock/wait_address），业务头不再自行判断平台。
- first batch（平台 facade/raw 收口）：`platform.hpp` 已聚合 compiler 设施与
  os/backend；公共模块头不再直连 `compiler/*`、`os/*`、`abi/*`、`select/*`。
  `support/` 为原 `detail/` 根 14 个无主头的唯一 owner；ext_shim 等需要
  push/pop 配对的宏头由模块私有 detail 适配层在原位置包含（facade 不能安全
  全局包含配对宏），完整 support 契约 API 留待后续门禁批次。
- 公开类型布局/ABI 不变：平台层只做选择/适配，不定义公开类型的存储。

## 业务头纪律（P6a platform_guard 机器校验）

`detail/platform/` 之外（业务头）：

1. **R1** 不得出现原始 OS/编译器/架构/ABI 宏（`_WIN32`/`__linux__`/`__GNUC__`/
   `_MSC_VER`/`__EXCEPTIONS`/`__has_builtin`/架构宏等）—— 归一化事实统一由
   `detect.hpp` 产出；
2. **R2** 不得包含平台系统头（`<pthread.h>`/`<windows.h>`/`<unistd.h>`/
   `<intrin.h>`/`<sys/...>` 等）；
3. **R3** 不得写裸 `__attribute__`/`__declspec`（用 `CXX14_NORETURN` /
   `CXX14_PURE` / `CXX14_FORCE_INLINE` 等平台属性宏）；
4. **R4** 不得写内联汇编（`__asm__`/`__asm`/`asm`；唯一例外：平台层
   `compiler/builtins.hpp` 的 `CXX14_COMPILER_MEMORY_BARRIER` 等宏定义处）；
5. **R5** 不得出现 `#if CXX14_PLATFORM_*` / `#if CXX14_HAS_*` 能力分支。

预处理级能力判断（无法用模板表达、如条件 include 与语法选择）消费平台层
**归一化消费名**（P6b 起）：`CXX14_COMPILER_*`、`CXX14_ABI_*`、
`CXX14_ATOMIC_USE_*`、`CXX14_TT_*`、`CXX14_CHRONO_*`；能力事实仍只在平台
后端探测，业务头不出现原始宏/平台能力宏名。模板可表达处（后端类型选择、
`exception_ptr` 操作、原子宽度判定）仍走 `platform_traits` / `platform_backend`
/ `exception_ptr_ops`。

## P6b 整合摘要

- **历史记录**：P6b 曾把 34 项存量白名单（P6b-P4a/P4b/P5/P2P3）迁入平台层并清空 `BASELINE_EXCEPTIONS`；
  这是历史清零证据，**不代表当前无违规**。当前 109 条必修未归零，门禁应 FAIL；不得再引入/保留白名单或例外。
- `atomic` 后端探测/无锁属性宏 → `compiler/atomic_backend.hpp`；MSVC 原子后端
  `msvc_atomic.hpp`、原子字（`_Atomic_word`）`atomicity.hpp`、定宽整型
  `stdint.hpp` 迁入 `compiler/`；`<chrono>` 时钟分支改消费 `backend_clock`
  （`os/*/clock.hpp`）；原子/异常/容器/智能指针等业务头只消费归一化名。
- `detail/concurrency/win32_thread.hpp`（P2b 已迁入 `os/win32/` 的旧文件）与
  P1 兼容转发文件（`detail/platform.hpp`、`detail/compiler/compiler.hpp`、
  `detail/exception/{abi,msvc_exception}.hpp`）已删除。
- 兼容宏 `CXX14_HAS_RTTI` / `CXX14_HAS_ITANIUM_EH` / `CXX14_HAS_TT_*` /
  `CXX14_HAS_ATOMIC_BUILTINS` 等**名字/取值/`-D` 覆盖语义不变**（测试/历史
  调用方继续可用）；业务头内部改消费上述归一化名。

## 构建/回归

```bash
cmake -S src -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
cd build && TMPDIR=<独立 tmp 目录> ctest -L cxx14_public -j1   # 公开模块 91 项
# 下列平台/布局/依赖门禁属 infra 单列组，需显式开启后单独跑：
cmake -S src -B build -DCXX14_ENABLE_INFRA_TESTS=ON
cd build && TMPDIR=<独立 tmp 目录> ctest -L cxx14_infra -j1    # infra 27 项
```

门禁测试（infra 单列组，ctest）：

- `platform_guard` / `platform_guard_selftest`：平台差异边界 + 自检（本目录纪律）
- `std_deps_guard`：宿主标准库依赖/逐头自足/平台与特性退化编译
- `layout_guard`：公开头/细头/消费者包含面与平台层布局

平台/特性退化编译（`std_deps_guard` S8/S9 自动覆盖，也可手工复现）：

```bash
g++ -std=c++98 -Wall -Wextra -pedantic -I src/include -fsyntax-only \
    -DCXX14_GTHREAD_SINGLE -DCXX14_PLATFORM_NO_POSIX src/tests/integration/composite/platform_test.cpp
g++ -std=c++98 -Wall -Wextra -pedantic -I src/include -fsyntax-only -fno-rtti ...
g++ -std=c++98 -Wall -Wextra -pedantic -I src/include -fsyntax-only -DCXX14_HAS_ITANIUM_EH=0 ...
```

`-DCXX14_GTHREAD_SINGLE` / `-DCXX14_PLATFORM_NO_POSIX` 下无任何平台系统头被
包含（SINGLE 后端只用 C 标准 `<time.h>`），线程原语退化为诚实单线程语义。
