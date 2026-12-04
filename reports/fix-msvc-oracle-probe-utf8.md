# MSVC oracle 探测补 `/utf-8`（win11 误 SKIP 2 个 smart_ptr oracle 测试）（task-167）

- 任务：task-167（v4 六机验收发现；最终交付前最后一项代码修复）
- 工作区：`wt-cleanup-msvc`（分支 `fix/msvc-oracle-probe-utf8`，基线 `a428cf7` = acceptance-20261204-4，clean）
- 真机：win11 MSVC 19.51（x64/x86，NMake Makefiles，`/utf-8 /EHsc /std:c++14`）、本机 ubuntu26（g++15.2）

## 0. 结论

| 项 | before（v4 `a428cf7`） | after（本 commit） |
|---|---|---|
| win11 public 注册数（`ctest -N -L cxx14_public`） | **217**（**11** 个 oracle 资产探测被 /utf-8 误判 SKIP，含 2 个 smart_ptr） | **228**（11 个全部恢复注册，SKIP=0；x64/x86 一致） |
| 两个目标 | `cxx14_test_unit_smart_ptr_unique_ptr_oracle_test`、`..._weak_ptr_oracle_test` 不注册 | 重建 + 运行 **2/2 PASS**（x64/x86） |
| 本机 Linux | — | configure 0 / build **0 error / 0 warning** / public **236/236 PASS** / integration 11/11 PASS |

## 1. 根因

task-163 给 `src/tests/unit/smart_ptr/oracle/*_oracle_cases.hpp` 新增**中文注释**；oracle 参考侧
探测命令在 MSVC 上**不带 `/utf-8`**：
- `src/CMakeLists.txt` 的能力探测用 `CMAKE_REQUIRED_FLAGS`（原值仅 `/std:c++14`）；
- 资产级探测用 `execute_process(cl /nologo /std:c++14 /c ...)`。
**`CMAKE_REQUIRED_FLAGS` 与 `execute_process` 都不继承全局 `CMAKE_CXX_FLAGS` 里的 `/utf-8`**
（`src/CMakeLists.txt:58` 的全局口径只作用于正式目标）→ cl 按本地代码页（936/GBK）解码 UTF-8 中文注释 →
C4819/C2143/C4430 → 探测返回非 0 → CMake 打印 `SKIP oracle 用例（参考侧资产在本机 std 实现上不可编）`，
该 oracle 测试**不再注册**（有审计行、非假绿，但导致 win11 注册数 219→217）。

已实证：手动 `cl /utf-8` 复编 `unique_ptr_oracle_stdref.cpp` → RC=0（资产本身无问题）。

## 2. 修法（两处探测命令，均与正式构建同口径）

1. **能力探测**（`CXX14_ORACLE_STDREF_SUPPORTED`）：
   - MSVC 分支 `CMAKE_REQUIRED_FLAGS = "/std:c++14 /utf-8"`；
   - 改为**保存/恢复**原 `CMAKE_REQUIRED_FLAGS`（`_cxx14_saved_required_flags`），不再裸 `unset`
     污染后续 `check_*`/`try_compile` 探测。
2. **资产级探测**（`execute_process` 真编译 `*_stdref.cpp`，根因处）：cl 命令补 **`/utf-8`**
   （`/nologo /std:c++14 /utf-8 /c`），与正式构建/`run_one.bat` 口径一致。

## 3. MSVC cl / 探测命令审计清单（全量 `grep try_compile|execute_process|CMAKE_REQUIRED_FLAGS`）

| 位置 | 用途 | 是否 MSVC 路径 | /utf-8 |
|---|---|---|---|
| `src/CMakeLists.txt:152-160`（AUD-001） | `check_cxx_source_compiles` atomic `is_lock_free` 裸链接探针 | 否（`if(NOT MSVC)`，`-std=c++98`） | 不适用 |
| `src/CMakeLists.txt:286-311`（C++14 能力探测） | `check_cxx_source_compiles` 泛型 lambda | 是 | **已补 `/utf-8`**（本次） |
| `src/CMakeLists.txt:399`（oracle 资产级探测，MSVC 分支） | `execute_process(cl /nologo /std:c++14 /c ...)` | 是 | **已补 `/utf-8`**（本次，根因） |
| `src/CMakeLists.txt:411`（oracle 资产级探测，非 MSVC 分支） | `execute_process(<cxx> -std=c++14 -fsyntax-only ...)` | 否 | 不适用 |
| `src/CMakeLists.txt:58` 全局 `CMAKE_CXX_FLAGS` | 正式目标口径 | 是 | 已有 `/utf-8 /EHsc /std:c++14`（不继承给 CMAKE_REQUIRED_FLAGS/execute_process，故探测处必须显式带） |
| 其它 `try_compile(` | — | 无（全文件仅上述 `check_cxx_source_compiles` 1 处） | — |

结论：MSVC 探测命令现已全部带 `/utf-8`；未来 oracle 资产新增中文注释不再触发同类静默 SKIP。

## 4. 验证

### 4.1 本机 Linux（ubuntu26，g++15.2 / cmake 4.x；本任务分支）
```text
configure：0；oracle stdref 启用；公开模块 236；Phase 2 集成 11
build -j8：0 error / 0 warning
ctest -L cxx14_public：236/236 PASS
ctest -L cxx14_integration：11/11 PASS
（GCC/Clang 路径为 no-op：改的是 MSVC 分支 + 保存/恢复逻辑）
```

### 4.2 win11 MSVC 19.51（NMake，`/utf-8 /EHsc /std:c++14`，专属 staging `C:\Users\wpx\pf167`）
```text
before（HEAD a428cf7 未修，x64）：
  ctest -N -L cxx14_public  Total Tests = 217
  SKIP oracle 用例 = 11 行（algorithm_oracle_diff / atomic_diff / bitset_oracle /
    iterator_diff / smart_ptr unique_ptr+weak_ptr ...；全因资产含中文注释被 GBK 解码）
after（本 commit）：
  x64：Total Tests = 228；SKIP oracle = 0 行
  x86：Total Tests = 228
  nmake 构建 2 个 oracle 目标 RC=0；ctest -R 运行 100% PASS（2/2），x64/x86 各一次
```
> 实测 after=**228**，而不是预期的 219：v4 的 11 个 oracle SKIP *全部*是 /utf-8 误判
> （task-163 的中文注释不止 smart_ptr 两处），补 /utf-8 后 11 个资产全部恢复可编；
> 228 = 236 源码 − 3 POSIX 专属 SKIP − 5 win32-emulation（不计入 public）。
> v5 验收应以 **win11 228** 为准（`ctest -N -L cxx14_public`），并留意与 v4 差异来自
> 11 个 oracle 资产的恢复而非 2 个。

## 5. 变更文件 / 提交

```text
src/CMakeLists.txt   # 能力探测 /utf-8 + 保存恢复；资产级探测 /utf-8（+注释说明）
```
- 显式 `git add src/CMakeLists.txt`；不 push、不动 main。
- 报告本文件（`reports/fix-msvc-oracle-probe-utf8.md`）。
