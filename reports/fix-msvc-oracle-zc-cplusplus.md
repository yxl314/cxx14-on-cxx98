# MSVC oracle stdref 加 `/Zc:__cplusplus`（v5 win11 构建失败 + oracle 语义失效修复）（task-168）

- 任务：task-168（收尾 E；v5 六机验收 win11 构建失败）
- 工作区：`wt-cleanup-msvc`（分支 `fix/msvc-oracle-zc-cplusplus`，基线 `acceptance-20261204-5` = `8329ca7`）
- 真机：win11 MSVC 19.51（x64/x86，NMake Makefiles，`/utf-8 /EHsc /std:c++14`）；本机 ubuntu26 g++15.2

## 0. 结论

| 项 | before（v5 `8329ca7`） | after（本 commit） |
|---|---|---|
| win11 configure | Total=228、SKIP=0（task-167 `/utf-8` 生效）✔ | Total=228、SKIP=0 |
| win11 nmake build | **失败**：`atomic_diff_cases.hpp(36): fatal error C1083: 无法打开 "cxx14/atomic/atomic.hpp"` → 7 个测试 Not Run | **x64/x86 build 0 error**，7 个 Not Run 全部实跑 |
| oracle 语义 | stdref 参考侧在 MSVC 上误走 **C++98 分支** → 两侧都跑 cxx14 实现（假差分） | stdref 走真正 C++14 `std::` 分支（预处理探针：cxx14 include 命中数 1→0，`std::atomic<int>` 生效） |
| win11 ctest public | 228/228 不可达（7 Not Run） | **x64 228/228 PASS、x86 228/228 PASS** |
| 本机 Linux | — | 改动为 MSVC 分支 no-op：build 0E/0W、public 236/236 PASS |

## 1. 根因

v5 的 `/utf-8` 修复让 11 个 oracle 资产恢复注册，但 **首次真正构建** stdref 参考侧库时失败：

```
atomic_diff_cases.hpp(36): fatal error C1083: 无法打开包含文件: "cxx14/atomic/atomic.hpp"
```

- MSVC 在 `/std:c++14` 下 `__cplusplus` 仍为 **199711L**（除非 `/Zc:__cplusplus`）；
- 共享 oracle 用例头 `src/tests/unit/atomic/oracle/atomic_diff_cases.hpp:23`
  `#if __cplusplus >= 201103L` 切换两侧类型：
  - C++14 分支：`#include <atomic>` + `typedef std::atomic<int> ATOMIC_DIFF_INT;`（参考侧应走这里）
  - C++98 分支：`#include <cxx14/atomic/atomic.hpp>` + `typedef cxx14::atomic<int> ...`（被测侧走这里）
- 参考侧 stdref TU 因 `__cplusplus==199711L` **误走 C++98 分支** → 引用 `<cxx14/...>`；
  而 `add_library(cxx14_oracle_*_std)` 目标只有 `-I oracle`（参考侧禁止 repo include）→ C1083；
- **更严重（语义）**：若不修，MSVC 上所有双标准 oracle 的参考侧都跑 cxx14 实现 ⇒ 两侧同实现，
  oracle 差分退化为“自己和自己比”，**oracle 语义失效**（task-154 的侧宏只是绕过了部分头，
  `atomic_diff_cases.hpp` 这类直接 `#if __cplusplus` 的头无法绕过）。因此不能靠“给 stdref 加
  `-I include`”糊过去（能编过但语义仍错）。

## 2. 修法

MSVC 的 oracle 标准旗标/探测统一加 **`/Zc:__cplusplus`**：
1. `_cxx14_oracle_flag`（MSVC）= `/std:c++14 /Zc:__cplusplus` → 进入
   `CXX14_ORACLE_STDREF_FLAG`（`cxx14_oracle_*_std` 库目标编译选项）与能力探测
   `CMAKE_REQUIRED_FLAGS`（再拼 `/utf-8`）。
2. 资产级探测 `execute_process(cl ...)` 同步补 `/Zc:__cplusplus`（与正式参考侧库目标同口径）。
3. **探测 include 与正式目标对齐**：删掉探测命令里多余的 `-I <repo>/include`（参考侧本来就
   禁止 include `<cxx14/...>`；多余 include 会掩盖 C++98 分支回退，让“假可编”通过）。
   实测删除后本机 configure 仍 0 SKIP、236 注册，说明无资产依赖该 include。
4. **旗标必须是 CMake 列表（踩坑修复）**：首版写成
   `set(_cxx14_oracle_flag "/std:c++14 /Zc:__cplusplus")` 单字符串，`target_compile_options`
   会把整串当一个参数 → `flags.make` 生成 `"/std:c++14 /Zc:__cplusplus"`，cl 不识别该单参数、
   `/Zc:__cplusplus` 不生效 → win11 首次重建仍报同样 C1083。改为：
   - `_cxx14_oracle_flags` = **列表** `/std:c++14;/Zc:__cplusplus` → 进入
     `CXX14_ORACLE_STDREF_FLAG` 供 `target_compile_options` 逐项传给 cl（flags.make 中两个独立参数）；
   - `_cxx14_oracle_flag` = 字符串形式（`string(REPLACE ";" " ")`）供 `CMAKE_REQUIRED_FLAGS` /
     资产探测 / 日志使用。

## 3. 影响面审计（`/Zc:__cplusplus` 只加在 **参考侧**，被测侧不加）

| 类别 | 位置 | 结论 |
|---|---|---|
| `#if __cplusplus` 代码分支 | `atomic/oracle/atomic_diff_cases.hpp:23`（全仓 oracle 资产唯一一处） | **修复目标**：stdref 侧由 199711→201402，正确走 `<atomic>`/`std::atomic` 分支；被测侧（不加 /Zc）仍 199711 → C++98/cxx14 分支不变 |
| task-154 侧宏（4 组） | `TT_ORACLE_USE_STD`（type_traits）、`MV_ORACLE_USE_STD`（move）、`TI_ORACLE_USE_STD`（typeindex）、`TUPLE_MISC_ORACLE_USE_STD`（tuple） | 均为 stdref TU **显式 `#define`** 的宏，宏分支优先于任何 `__cplusplus` 判断 → 加 /Zc 后行为**不变**（仍正确走 std 侧）；保留无副作用 |
| `namespace ct = std` 别名模式（7 个 stdref） | functional/error/utility/chrono 等 | 与 `__cplusplus` 无关，不受影响 |
| `_MSC_VER` 分支（3 处） | type_traits `static_contract_matrix.hpp:230`、memory `*_cases.hpp:158/39` | 按编译器身份分支，不受 `__cplusplus` 影响 |
| 被测侧编译选项 | 测试 TU 目标（`cxx14_set_cxx_standard(...98)`） | **未加** /Zc：MSVC 上仍 199711 → C++98 侧语义/侧宏行为完全不变 |
| GCC/Clang | 非 MSVC 分支 | 旗标未变（`-std=c++14`），改动为 no-op |

## 4. 验证

### 4.1 本机 Linux（ubuntu26，g++15.2；本任务分支）
```text
configure：0；oracle stdref 启用（-std=c++14）；公开模块 236；Phase 2 集成 11；oracle SKIP = 0
build -j8：0 error / 0 warning
ctest -L cxx14_public：236/236 PASS
ctest -L cxx14_integration：11/11 PASS
（/Zc:__cplusplus 仅在 MSVC 分支；删除探测多余 -I include 后本机仍 0 SKIP → 非 MSVC 口径无影响）
```

### 4.2 win11 MSVC 19.51（NMake，`/utf-8 /EHsc /std:c++14`，staging `C:\Users\wpx\pf168`）
```text
configure（x64/x86）：CFG_RC=0
  -- oracle stdref：C++14 参考侧启用（/std:c++14 /Zc:__cplusplus，不依赖 CMake 版本）
  ctest -N -L cxx14_public：Total Tests = 228；SKIP oracle 用例 = 0
  参考侧库目标 flags.make 实测：
    CXX_FLAGS = ... /std:c++14 /Zc:__cplusplus /W4 /utf-8   ← 两个独立参数（列表），
    而不是首版的 "/std:c++14 /Zc:__cplusplus" 单参数

nmake 全量构建：
  x64：BUILD_RC=0，error C 诊断 0 条
  x86：BUILD_RC=0，error C 诊断 0 条
  （既有库侧告警约 1192 行 C4005 等，非 error；v5 的 C1083 已消失）

ctest -L cxx14_public：
  x64：100% tests passed out of 228   （228/228 PASS，0 ***Failed）
  x86：100% tests passed out of 228   （228/228 PASS，0 ***Failed）
  （v5 的 7 个 Not Run 全部实跑 PASS）

oracle 真差分探针（预处理，x64）：
  不加 /Zc:__cplusplus：cl /E atomic_diff_stdref.cpp → C1083（无法打开
    "cxx14/atomic/atomic.hpp"）——即 v5 构建失败的最小复现（C++98 分支泄漏）
  加 /Zc:__cplusplus：cl /E → 成功；输出 std::atomic 命中 12 处、cxx14::atomic 命中 0 处
    ⇒ stdref 参考侧真正走 C++14 `std::` 分支，oracle 双标准语义恢复
```

## 5. 变更文件 / 提交

```text
src/CMakeLists.txt   # /Zc:__cplusplus（能力探测 + CXX14_ORACLE_STDREF_FLAG + 资产级探测）；
                     # 探测 include 与正式参考侧目标对齐（去掉多余 -I include）
```
显式 `git add`；不 push、不动 main。报告本文件。
