# M-variadic 狩猎发现报告（task-46）

> 模块：`variadic`（`include/cxx14/variadic/variadic.hpp` 535 行 + `typelist.hpp` 396 行 +
> `detail/variadic_pp_include.hpp` + 平台层 `detail/platform/support/variadic_pp.hpp`；
> `tests/unit/variadic/` 6 TU + 2 组 oracle；负向 7 条）
> 仓库 HEAD：`d86bb70`（最新 main）；分支 `hunt/variadic`（worktree `_wt/fix-docs-variadic` 隔离）
> 方法：**只读代码**；差分探针（同源码 `-std=c++14 -DREF_SIDE`（std/变参模板）vs
> `-std=c++98 -I include`（cxx14））+ 预处理展开断言 + 负向 + ASan/UBSan + 32 位 + 多编译器 + 6 平台矩阵。
> 产出：本文件 + `probe/`。未改 `include/`、`tests/`。

## 0. 结论摘要

| 编号 | 严重度 | 结论 |
|---|---|---|
| — | — | **无 P0/P1**；未发现 variadic 运行时/类型层新缺陷 |
| **V-01** | **P3（测试设施告警，已知线索根因）** | `variadic_construct_test.cpp` 在 GCC ≤11 产生 5~6 条告警：`-Wvariadic-macros` 的本地 `#pragma GCC diagnostic` **在 GCC ≤11 无效**（GCC 15 生效、11/5.4/4.4.7 实测无效）；`-Wc++20-extensions` pragma 按 `__GNUC__>=11` 门控但 **GCC 11 不认识该选项** → `-Wpragmas: unknown option after '#pragma GCC diagnostic' kind`；空 `__VA_ARGS__` 调用（`CHECK_APPLY(0,0)` 等）触发 `-Wpedantic`「空宏实参未定义」。修法：测试宏改**固定元数**族（消除变参宏/空实参），或按编译器版本门控 suppression（禁止全局关告警）；GCC 4.4.7 诊断文本不同（C99 措辞），文本匹配门禁需版本化 |
| **V-02** | **P3（测试设施潜伏 UB）** | `vtest::storage<T>` 是 `union { char bytes[sizeof(T)]; void*; long; double; bool; }`，对齐 = 8；`alignof(long double)=16` → `in_place` 构造超对齐类型时 placement new 未对齐（UB；当前因栈地址碰巧 16 对齐，UBSan 未触发）。修法：union 加 `long double` 成员或 `__attribute__((aligned(__alignof__(T))))` |
| — | — | 已登记边界（元数 0~8、`CXX14_TYPELIST()` 空调用/嵌套/裸逗号、tag 移动载体、`const A&` 转发拷贝次数、CV 类型表只读查询、MSVC 传统预处理器恒等宏）全部按文档复现，**非缺陷** |

## 1. V-01（P3）：测试 TU 告警根因（lead 已知线索）

### 告警谱（`probe/warnings.sh`，`-std=c++98 -Wall -Wextra -pedantic`，含 oracle include 路径）

| 编译器 | 告警数 | 内容 |
|---|---|---|
| g++ 15.2 | **0** | pragma 生效 |
| g++ 11.4 | **6** | 3× `-Wvariadic-macros`（宏定义 49/79/183）、`-Wpedantic` 空实参（101）、`-Wpragmas: unknown option after '#pragma GCC diagnostic'`（24 行 `-Wc++20-extensions`） |
| clang 22 | 0 | clang pragma 分支有效 |
| gcc 5.4（ubuntu16） | **5** | 同 g++11 但无 `-Wpragmas`（`-Wc++20-extensions` 分支被 `__GNUC__>=11` 排除） |
| gcc 4.4.7（centos6） | **5** | 文本不同：`anonymous variadic macros were introduced in C99` / `ISO C99 requires rest arguments to be used` / `empty macro arguments are undefined in ISO C90 and ISO C++98` |

### 根因（逐条）

1. **`#pragma GCC diagnostic ignored "-Wvariadic-macros"` 在 GCC ≤11 对预处理器告警无效**：最小复现
   ```cpp
   #if defined(__GNUC__) && !defined(__clang__)
   # pragma GCC diagnostic ignored "-Wvariadic-macros"
   #endif
   #define M1(a, ...) (a)
   int main() { return M1(1); }
   ```
   `-Wvariadic-macros` 残留数：g++15 **0**、g++11 **1**、gcc5.4 **2**、gcc4.4.7 **1**
   （`probe/warnings.sh` 的 `PRAGMA` 行；GCC 12+ 才可 pragma 控制，本机仅 15 实测生效）。
2. **`-Wc++20-extensions` pragma 门控错误**：测试写 `#if __GNUC__ >= 11`，但该选项 GCC **12** 才引入 →
   GCC 11 报 `-Wpragmas`「unknown option after '#pragma GCC diagnostic' kind」（gcc11 的第 6 条）。
3. **空 `__VA_ARGS__` 调用**：`CHECK_APPLY(0, 0)`、`CHECK_THROW_ARITY(0, ...)` 以空变参调用 →
   `-Wpedantic`「ISO C++11 requires at least one argument for the "..."」「empty macro arguments are
   undefined in ISO C++98」；这两条**不受 `-Wvariadic-macros` 控制**，必须改宏结构。
4. **gcc 4.4.7 诊断文本不同**（C99 而非 C++11 措辞）→ 任何 grep 告警文本的门禁（含 `platform_warn_error_guard`）
   需按 `__GNUC__` 版本门控，否则老平台永远红。

### 修法（建议，测试侧；不改库头、不全局关告警）

- **首选**：把 3 个变参宏（`CHECK_APPLY`/`CHECK_IN_PLACE`/`CHECK_THROW_ARITY`）改成**固定元数族**：
  `CHECK_APPLY_0()`, `CHECK_APPLY_1(v1)`, …, `CHECK_APPLY_8(v1..v8)`（`CHECK_IN_PLACE_0..8` 同理；
  `CHECK_THROW_9(a1..a9)`）——彻底消除变参宏定义告警与空实参 `-Wpedantic`，GCC 4.4.7 文本差异也消失，
  且无需任何 suppression。
- 若保留变参宏：suppression 按版本门控——GCC **≥12** 才用 `-Wvariadic-macros`/`-Wc++20-extensions` pragma；
  GCC 4.4–11 用**逐 TU** 的 `-Wno-variadic-macros`/`-Wno-pedantic`（CMake `COMPILE_OPTIONS` + 版本条件），
  **禁止**全局 `-w`/`-Wno-*`。
- 告警文本门禁（`platform_warn_error_guard`）对 GCC 4.4 的 C99 措辞做版本化匹配。

## 2. V-02（P3）：`vtest::storage<T>` 对超对齐类型不满足对齐

```
alignof(vtest::storage<long double>) = 8
alignof(long double)                 = 16      // x86-64
```

- 定义：`tests/unit/variadic/oracle/variadic_oracle_targets.hpp:268` 的 `union storage { char
  bytes[sizeof(T)]; void*; long; double; bool; }` —— union 对齐 = max(8) 而 `sizeof(T)` 可能更大；
  `variadic::construct<T, TL>::in_place(&storage, ...)` 对 `long double`/超对齐 `T` 做 placement new 时
  存储未满足 `alignof(T)`（未定义行为）。当前未触发 UBSan 仅因栈地址碰巧 16 对齐（编译器对齐启发式）。
- 探针：`probe/align_test.cpp`（ASan+UBSan 跑通，打印上式对齐值）；复现命令见 `probe/README.md`。
- 修法：union 增加 `long double` 成员（C++98 可移植写法）或 `alignas`/`__attribute__((aligned(__alignof__(T))))`
  包装；仅在测试设施内，不影响库头。

## 3. 已登记边界复现（非缺陷）

| 编号 | 复现 | 结果 |
|---|---|---|
| 元数上限 0~8 | `construct` 9 元/`CXX14_TYPELIST(9 args)`/`make_tuple` 9 实参 | 编译失败且诊断稳定含 `CXX14_TYPELIST_ARITY_ERROR__ONLY_1_TO_8`（0~8 元全 PASS） |
| `CXX14_TYPELIST()` 空调用 | 空实参 | GNU 预处理器计为 1 个空实参 → 类型层报错（不静默）；`CXX14_PP_NARG()` = 1 |
| 嵌套/裸逗号 | `CXX14_TYPELIST(std::pair<int,int>, char)` | 内层逗号被计数（3 层，预处理器固有限制，需 typedef 中转）；`CXX14_TYPELIST_0` 不存在 |
| tag 移动载体 | `typelist<tag<T>>` + `cxx14::move(x)` | 源被搬空（-1）；直接传右值不承诺（C++98 无转发引用） |
| `const A&` 转发 | 0~8 元构造 | 拷贝次数与 std 变参模板不同（B 类语义等价，oracle 只比较可观察值） |
| CV 类型表 | `tuple_size/contains/index_of<const TL>` | 只读查询保持 CV、变换算法要求无限定表（按文档） |
| MSVC 传统预处理器 | `CXX14_PP_NARG`/`CXX14_TYPELIST` 的 `EXPAND` 恒等宏包装 | 头内已做（未开 `/Zc:preprocessor` 时 `__VA_ARGS__` 不拆分的规避）；**本机无 MSVC，未实测** |

## 4. 未发现缺陷的覆盖（可复跑，探针在 `probe/`）

| 探针 | 覆盖 | 结果 |
|---|---|---|
| `construct.cpp` | 0~8 元 `apply`（arity/sum/`ctor_calls`）、0/4/8 元 `in_place`（地址与字段）、引用元素写穿、const 元素、数组元素、函数类型元素、成员指针元素、tag 移动（源 -1）、`in_place` 对齐 | 两侧**逐字节一致**，fail=0 |
| `traits.cpp` | `tuple_size`（0/1/2/3/8/9 元 + cv 形态）、`tuple_element`（类型/引用/const/cv 表）、`contains`/`index_of`（命中/未命中哨兵/cv 表）、`push_front`/`push_back`/`concat`/`concat` 空表/`reverse` 变换类型 | 两侧**逐字节一致**，fail=0 |
| `macros.sh` | `CXX14_TYPELIST_1..8` 展开深度、`CXX14_TYPELIST(...)` 分派（1~8 实参）、9~16 元显式错误宏、`CXX14_TYPELIST_0` 不存在、空调用不静默、裸逗号计数、重复包含无重定义、宏卫生（实现头宏全部 `CXX14_` 前缀、无重复定义） | **18/18 PASS，0 FAIL** |
| `warnings.sh` | 5 个编译器告警谱 + pragma 生效性根因 | 见 §1（5/6/0 条） |
| 负向测试 | `python3 tools/run_negative_tests.py --repo . --module variadic` | **7/7 PASS** |
| 单元/oracle | `ctest -L cxx14_module_variadic` | **6/6 PASS**（2 组 oracle） |
| 多配置 | `-O3`、`-O3 -D_FORTIFY_SOURCE=2`、`-m32`、clang 22、gcc 11 下重跑 `construct`/`traits` | **10/10 逐字节一致** |
| sanitizer | ASan+UBSan+LeakSanitizer（`-O1 -g`，含 `align_test`） | rc=0，无报告 |

## 5. 平台矩阵（`_matrix/run_matrix.sh`，源码 `git archive HEAD`）

| 标签 | 平台/编译器 | 结果 |
|---|---|---|
| hunt-variadic-local-gcc15-O2-64 | localhost gcc 15.2 / O2 / 64 | **335/335 PASS, warns=0** |
| hunt-variadic-local-gcc15-O3-32 | localhost gcc 15.2 / O3 / **-m32** | **334/335**：唯一失败 `install_export_guard`（infra，32 位安装路径，非 variadic）；`warns=2` 在 `tests/unit/chrono/ratio_test.cpp`（非 variadic）；**variadic 6/6 PASS** |
| hunt-variadic-gcc54-O2-64 | ubuntu16 gcc 5.4 / O2 / 64 | **311/311 PASS**（`warns=17`，其中 variadic 5 条即 V-01） |
| hunt-variadic-gcc447-O2-64 | centos6 gcc 4.4.7 / CMake 2.8.12 | **275/275 PASS**（`warns=22`，含 V-01 的 C99 措辞） |
| hunt-variadic-gcc11-O2-64 | ubuntu22 gcc 11.4 / O2 / 64 | 快照传输失败（SSH banner 超时，主机负载；可重跑） |
| hunt-variadic-appleclang-O2-64 | macos AppleClang / O2 / 64 | 快照传输失败（SSH 超时；可重跑） |

> 说明：variadic 模块单测在各平台均 PASS；矩阵 `warns` 计数中的 variadic 告警即 V-01（已知线索），
> 其余告警属其它模块既有项。MSVC/win11 未接入（本机无 MSVC；`_matrix/run_win11.sh` 需 Windows 宿主，
> 传统预处理器 `/Zc:preprocessor` 差异**未实测**，登记为未验证风险）。

## 6. 给修复任务的建议（按优先级）

1. **V-01（P3，测试）**：`variadic_construct_test.cpp` 改固定元数宏（首选）或版本门控 suppression；
   同步 `platform_warn_error_guard` 的 GCC 4.4 文本；补 `-Wall -Wextra -pedantic` 0 告警门禁
   （gcc15/gcc11/gcc5.4/gcc4.4.7/clang 五档）。
2. **V-02（P3，测试设施）**：`vtest::storage` 对齐修复（union 加 `long double` 成员），
   补超对齐类型的 `in_place` 对齐断言。
3. 其余无运行时缺陷，**不要**为本报告未见问题做无依据改动；回归直接复用 `probe/` 差分探针与 `macros.sh`。
