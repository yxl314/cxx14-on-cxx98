# type_traits 模块缺陷狩猎报告（task-40）

- 模块：`type_traits`（单头 `include/cxx14/type_traits/type_traits.hpp` 4,5xx 行 + `detail/variadic_pp_include.hpp` 垫片；`tests/unit/type_traits/`、`tests/negative/type_traits/` 43 个负向）
- 工作树：`/home/wpx/桌面/tmp/main-project/_wt/fix-code-type_traits`（分支 `hunt/type_traits`，基于 main `d86bb70`）
- 方法：双标准差分（cxx14 C++98 vs std C++17，gcc/clang 两套标准库 + 旧编译器矩阵）、接受性/负向契约、32 位、`-O3 -Werror`、6 编译器族矩阵、gcc 4.4.7 C++98 模板缺陷专项
- 说明：**本任务含 1 处代码修改**（P1 的 long-long 告警修复，lead 明确要求「给根因与修法并验证」）；其余为狩猎产出

## 一、缺陷清单（P0 在前）

### P0：无

### P1 FIND-TT-001（已修）：GCC 5.4 下 `-std=c++98 -pedantic` 产生 **11 条 `-Wlong-long`**（ubuntu16 告警主源）

**根因（三层）**：

1. `type_traits.hpp` 原实现用 `CXX14_DETAIL_LONG_LONG_PUSH CXX14_EXTENSION template <> struct is_integral_impl<long long> ...` 的写法，试图以「`__extension__` + 版本分档 pragma」抑制 C++98 扩展整型告警；
2. **GCC 5.4 的 `#pragma GCC diagnostic ignored "-Wlong-long"` 对 `__extension__ template<>` 形态的 long long 静默无效**（GCC 5.4 实测；GCC 11.5/15.2 与 Clang 18/22 正常）——即平台层 `types.hpp` 的 push/ignored/pop 宏在该版本上不覆盖这些 token；
3. `__extension__` 只修饰 `template` 声明本身，**不覆盖模板实参里的 `long long` 记号**（`is_integral_impl<long long>` 的实参、`typedef long long type;` 的 typedef 均各自单独告警）。

实测：**ubuntu16 = gcc 5.4.0**（不是 gcc11/clang15+；gcc 11.5/15.2、clang 18/22 本机已是 0 告警）——lead 消息中的归因需更正为「GCC 5.4」。

**修法（已实施，未全局关告警）**：把所有 `long long` / `unsigned long long` 拼写**下沉平台层已归一的类型别名** `platform::compiler::long_long` / `unsigned_long_long`（其 typedef 自身位于 `detail/platform/compiler/types.hpp` 的 `__extension__`+版本分档 pragma 抑制区段，GCC 4.4.7/5.4/11/15、Clang 3.4–22、MSVC 实测零告警），并删除本头 4 处 `CXX14_DETAIL_LONG_LONG_PUSH/POP` 区段。**类型同一性不变**（别名即 long long），特化选择/`is_same`/`make_signed<long long>` 语义逐位一致（差分探针 `ULL/LL` 项两标准全等）。

**验证矩阵（关键）**：

| 编译器 | 优化/架构 | 结果 | 告警 |
|---|---|---|---|
| g++ 15.2.0（localhost） | O2 / 64 | 12/12 PASS | **0** |
| g++ 15.2.0 | **O3 / -m32 / -Werror** | 12/12 PASS | **0** |
| g++ 11.5 / clang 18.1 / clang 22.1（localhost，`-pedantic -Wall -Wextra -Werror` 编译头） | O2 | 通过 | **0** |
| g++ 5.4.0（ubuntu16） | O2 / 64 | 12/12 PASS | **11 → 0**（修复前 11） |
| clang 3.8（ubuntu16） | O2 / 64 | 12/12 PASS | **0** |
| g++ 4.4.7（centos6） | O2 / 64 | 11/11 PASS | 修复前 22 → **0** |
| clang 3.4（centos6） | O2 / 64 | 11/11 PASS | 666 条**全部为存量平台/测试头**（`arch/cache_line.hpp` 653 条等），`type_traits` 头 **0**，非本次改动引入 |

### 复核后确认「非缺陷」的文档化边界（differential 差异全部可解释）

双标准差分探针（`_hunt/tt/probe_traits.cpp`，2,145 行/类型×判定矩阵）gcc15 C++98 vs std C++17 共 **15 个值**差异，全部落在契约 §2.3 已登记 B 类边界：

| 差异 | std | cxx14 | 文档 |
|---|---|---|---|
| `is_destructible` / `is_nothrow_destructible` 对非平凡/虚析构类 | 1 | 0（假阴性） | §2.3 item 5（GCC 无该内建→保守近似） |
| `is_nothrow_{default,copy,move}_constructible` / `is_nothrow_constructible` 对多态（用户提供析构）类 | 1 | 0（假阴性） | §2.3 item 6（C++98 模式内建按 C++98 异常规格判定） |
| `add_rvalue_reference<T>::type` | `T&&` | `T&`（与 `add_lvalue_reference` 同值） | 头注释/§2 B 类（C++98 无右值引用） |
| `underlying_type` 老编译器（gcc4.4.7/clang3.4） | 有 type | 无 type（诚实失败） | 头注释「无内建不提供 type」 |

旧编译器（gcc 4.4.7 与 clang 3.4 输出**逐行相同**）相对现代 gcc15 的 **81 个值**差异全部为「经典集内建 vs 现代集内建」的 B 类近似（`is_trivially_copyable`、`is_standard_layout`、`is_{nothrow,trivially}_assignable`、constructible 族等），**0 硬错误、0 假阳性方向异常**；gcc 4.4.7 的 C++98 模板缺陷专项：探针在 gcc 4.4.7 上编译运行通过（早期「abstract 硬错误」为探针自身 `#ifndef __has_builtin` 兜底污染平台能力宏所致，已修探针；**非库缺陷**）。

## 二、方法/证据

- 差分探针：`_hunt/tt/gen_traits_probe.py` 生成 `probe_traits.cpp`（类型矩阵 44 × 判定/变换/常量矩阵；`LL/ULL` 用 typedef 规避告警；构造/赋值/析构判定按 std 前置条件限定对象/类类型）。
- 负向契约：`tests/negative/type_traits/` **43/43 PASS**（NEG-EXPECT 逐条命中：别名模板不提供、`enable_if<false>` 无 type、`aligned_storage` 越界/坏对齐、`common_type` 9 元/无公共类型、`is_pod`/`result_of` 等 D 类不提供、`make_signed<bool>` 拒绝、`underlying_type` 非枚举拒绝等）。
- 32 位：`-O3 -m32 -Werror` 12/12 PASS、0 告警；32 位差分输出与 64 位仅 ABI 对齐差异（`alignment_of<double>`/`int*` = 4 vs 8，i386 SysV vs x86_64，**预期**）。
- 6 编译器族矩阵：gcc 4.4.7/5.4/11.5/15.2、clang 3.4/3.8/18.1/22.1 全 PASS（见 §一表）；ASan 对本模块（纯编译期 trait、无运行时路径）不适用，运行时消费者由各模块矩阵覆盖。
- 未覆盖：ubuntu22（该机 load 高、矩阵任务超时无回填；本机 gcc 11.5/clang 22 已覆盖同族）、macOS/win11（远端不可达/未跑，交 lead 6 平台矩阵）。

## 三、结论

- **P0：无**；**P1：1 条（FIND-TT-001 `-Wlong-long`，已修复并验证 0 告警）**；无新增 P2 语义缺陷。
- 修复面：`include/cxx14/type_traits/type_traits.hpp`（11 处 long long 拼写下沉平台别名 + 删除本头 pragma 区段 + 根因注释）；不改变公开类型/特化/语义，不关闭任何告警。
- 建议后续：若接受该修法，可把 `types.hpp` 别名写进 type_traits 契约 §2 的「扩展整型」条目；clang3.4 存量 666 条平台/测试告警属独立平台清理任务（本次未触碰）。

## 四、修复闭环（task-41）

### 4.1 FIND-TT-001（P1，GCC 5.4 `-Wlong-long` 11 条）修复落地

- 分支 `hunt/type_traits-fix`（worktree `_wt/fix-code-ttype`，基于最新 main
  `d86bb70`）已从 `0040f5f` 取回修复后的 `include/cxx14/type_traits/type_traits.hpp`
  （main 不含该修复）：11 处 `long long`/`unsigned long long` 拼写下沉
  `platform::compiler::long_long`/`unsigned_long_long`，删除本头 4 处
  `CXX14_DETAIL_LONG_LONG_PUSH/POP`；类型同一性/特化语义不变。
- **验证**：本地 g++ 15.2 / 11 / 4.4.7、clang 18/22 全部 11 个测试 TU +
  头文件在 `-std=c++98 -Wall -Wextra -pedantic -Werror` 下 **0 告警**；
  type_traits 模块构建 0 warning、11/11 ctest PASS。

### 4.2 新增「头文件 0 告警」构建期门禁

- `tests/CMakeLists.txt`：对 `unit/type_traits/` 全部测试 TU 追加 `-Werror`
  （仅 POSIX 编译器；不全局关告警、不放宽其它模块；MSVC /W4 口径不并入）。
  矩阵每平台构建即复核 `-Wall -Wextra -pedantic` 0 告警；clang3.4 等老平台
  若牵出非本模块库头既有告警时按「库头告警由库/矩阵 owner 收口」处理（本轮
  实跑无此情况：type_traits 模块 0 告警）。

### 4.3 契约同步

- `docs/test-contract/type_traits.md`：新增 §2.4「B 类假阴性/近似边界登记」
  （is_destructible/nothrow-destructible 假阴性、is_nothrow_*constructible
  多态假阴性、add_rvalue_reference、老编译器 underlying_type 无 type 四项 +
  锁定方式 + 0 告警门禁说明）；§10 新增 FIND-TT-001 修复记录；§6 核对清单
  新增 0 告警门禁项。负向 43 条计数沿用并复核（43/43 PASS），D 类 6 项
  （is_pod/is_literal_type/result_of/has_trivial_*）负向在列。

### 4.4 回归/矩阵（本轮回填）

| 配置 | 结果 |
|---|---|
| localhost g++ 15.2 O2 模块构建/ctest | **0 warning，11/11 PASS** |
| localhost g++ 11 / g++ 4.4.7 / clang 18 / clang 22 `-Werror` 全 TU | **0 告警** |
| 负向 type_traits | **43/43 PASS** |
| centos6 gcc4.4.7 O2 64 | **11/11 PASS，warns=0** |
| centos6 gcc4.4.7 O2 `-m32` | **11/11 PASS，warns=0** |
| ubuntu16 gcc5.4 O2 64 | **12/12 PASS，warns=0**（修复前 11 条 `-Wlong-long`） |
| ubuntu16 clang3.8 O2 64 | **12/12 PASS，warns=0** |
| centos6 clang3.4 O2 64 | **11/11 PASS**，type_traits 告警 **0**（warns=658 全部为存量平台头 `cache_line.hpp` 等，非本模块） |
| 全量 ctest / gates | 见 4.5 |

### 4.5 全量回归回填

- 本地全量 build **0 warning**；ctest **335/335 PASS**；`run_all.py` **14/14 PASS**
  （violations 0）；负向 43/43 PASS。
- 改动面：`include/cxx14/type_traits/type_traits.hpp`（从 `0040f5f` 取回
  FIND-TT-001 修复：11 处 long long 拼写下沉平台别名 + 删除 4 处
  `CXX14_DETAIL_LONG_LONG_PUSH/POP`）、`tests/CMakeLists.txt`（type_traits
  测试 TU 逐 TU `-Werror` 头文件 0 告警门禁）、`docs/test-contract/type_traits.md`
  （§2.4 B 类假阴性登记 / §10 FIND-TT-001 / §6 门禁）、本 findings + 矩阵结果。
  **语义不变**：只改拼写与告警抑制结构，不关闭任何告警、不触公开类型/特化。
