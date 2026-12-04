# 修复报告：BUG-VARIADIC-001（文档 workaround 承诺修正收尾）

- 任务：`task-164`（收尾 A）
- 分支：`fix/bug-variadic-001`（基于冻结基线 `acceptance-20261204-3` = `f09bb96`，clean）
- 工作方式：本 session 沙箱 workspace 固定 `/tmp`（`/home` 只读），故 clone 到
  `/tmp/wt-fix-variadic-001` 内修改+提交；lead 在真实 worktree
  `git fetch /tmp/wt-fix-variadic-001 fix/bug-variadic-001 && git merge FETCH_HEAD` 合入。
- 改动性质：**文档 + 测试，库代码零改动（不改库语义）**。

## 0. 结论摘要（先给结论）

1. **复现确认**：`CXX14_TYPELIST((two<int, char>))`（括号 workaround）在 g++15/clang22 均
   **编译失败**（不是静默生成错误 typelist），失败原因为括号包裹的 type-id 非法；
   `typedef two<int,char> int_char; CXX14_TYPELIST(int_char)` 编译运行成功。
2. **基线核查发现：BUG-VARIADIC-001 的核心文档修复已在冻结基线内落地**——提交
   **`9dfdad6`（task-111，2026-12-03）** 已删除 `variadic.hpp` 旧承诺并改写
   `docs/cxx14兼容说明.md` §4；`9dfdad6` 是 `f09bb96` 的祖先。
3. 因此本次收尾的**真实残余**只有 3 处（均已修）：
   - `docs/test-contract/variadic.md` 仍按“未修/供 bugfix 任务”口径记录 VARIADIC-001
     （与基线事实不符）→ 更新为“已修复（9dfdad6）”，并补证据引用；
   - 契约文档曾声称“正向 `variadic_macro_test.cpp` 用 typedef 中转后成功”，但该正向
     用例**实际不存在**（B8 测试假声明/缺口）→ 新增 `TEST(VariadicMacro, CommaTypeViaTypedef)`；
   - 本报告。
4. **不改库代码**：`variadic.hpp` / `docs/cxx14兼容说明.md` 已是正确状态
   （复核通过，未改动）。

## 1. 复现确认

最小复现（`/tmp/verify164/repro.cpp`，仅用公开头）：

```cpp
#include <cxx14/variadic/variadic.hpp>

template <class A, class B> struct two { typedef A first; typedef B second; };

typedef two<int, char> int_char;                     /* 含裸模板逗号的类型 → typedef 中转 */
typedef CXX14_TYPELIST(int_char, long) via_typedef;  /* 正确写法：编译/运行通过 */

#ifdef TRY_PAREN_WORKAROUND
typedef CXX14_TYPELIST((two<int, char>)) via_parens; /* 旧文档承诺：语言层不成立 */
#endif

int main()
{
  return static_cast<int>(cxx14::tuple_size<via_typedef>::value) - 2;
}
```

命令与结果（`INC=/tmp/wt-fix-variadic-001/src/include`）：

| # | 命令 | 期望 | 实际 |
|---|---|---|---|
| ① | `g++ -std=c++98 -fsyntax-only -pedantic -I $INC -DTRY_PAREN_WORKAROUND repro.cpp` | 失败 | **失败**：`variadic.hpp:469: error: template argument 1 is invalid`（展开为 `typelist<(two<int, char>), ...>`，`(two<int,char>)` 不是合法 type-id） |
| ② | `clang++ -std=c++98 -fsyntax-only -pedantic -I $INC -DTRY_PAREN_WORKAROUND repro.cpp` | 失败 | **失败**：`repro.cpp:10:9: error: expected expression` |
| ③ | `g++ -std=c++98 -O1 -pedantic -Wall -Wextra -I $INC repro.cpp`（typedef 中转） | 成功 | **成功**，exit 0 |
| ④ | `clang++ -std=c++98 -O1 -pedantic -Wall -Wextra -I $INC repro.cpp` | 成功 | **成功**，exit 0 |

**确定结论**：括号只影响**预处理计数**（把裸逗号藏进 1 个宏实参），到 C++ 语言层
`typelist<(T), null_type>` 中 `(T)` 不是合法 type-id → 编译失败；不存在“静默错误
typelist”。唯一可用写法是先把含逗号类型 `typedef` 中转。此结论与 `variadic.hpp`
现注释、兼容说明 §4、两个负向用例（`neg_variadic_paren_workaround.cpp` /
`neg_variadic_bare_template_comma.cpp`）完全一致。

## 2. 基线核查：核心修复已由 `9dfdad6` 落地（`f09bb96` 祖先）

```text
$ git merge-base --is-ancestor 9dfdad6 HEAD && echo YES
YES
$ git log -1 --format='%h %ad %s' --date=short 9dfdad6
9dfdad6 2026-12-03 docs: 修正 VARIADIC-001 括号 workaround 承诺 + typelist reverse 注释 + 全库文档漂移（task-111）
```

- `src/include/cxx14/variadic/variadic.hpp`（当前 f09bb96）：旧句
  “或整体加一层括号后手动展开”已被删除，改为“**必须先用 typedef 起别名中转** …
  ‘整体加一层括号’不是可用的 workaround …（VARIADIC-001；负向
  neg_variadic_paren_workaround.cpp 固化该边界）”。
- `docs/cxx14兼容说明.md:102`：已补“实参含裸模板逗号（如 `std::pair<int,int>`）
  **必须先用 typedef 中转**；'整体加一层括号'不是 workaround”。
- 仓库内 `VARIADIC-001` 仅剩 4 处引用：头注释（已正确）、两个负向用例（已存在）、
  契约文档（本次更新）、兼容说明（已正确）。
- **注意（供 lead）**：workspace 级 `reports/FINAL-REPORT.md` / `reports/MASTER_BUGLIST.md`
  （不在本仓库、非 git 管辖）仍把 BUG-VARIADIC-001 标为“⏳ 未修”，该口径滞后于
  `9dfdad6`；合并本提交后建议同步改为“✅ 已修（9dfdad6 + task-164 收尾）”。

## 3. 本次改动明细（2 个文件 + 本报告）

### 3.1 `docs/test-contract/variadic.md`（契约文档状态同步，3 处）

1. §1 契约表 #32 行“测试证据”列：补“正向 `variadic_macro_test.cpp:CommaTypeViaTypedef`
   （typedef 中转成功）”。
2. §1.1 历史缺陷映射 VARIADIC-001 行“结论”列：把“修复建议仅删注释措辞（供 bugfix 任务）”
   改为“**修复状态：已修复。** `9dfdad6`（task-111）删除旧承诺并改为正确结论、兼容说明
   §4 同步；task-164 补正向用例并更新本行状态”。
3. §6 文档承诺 vs 实现事实第 1 条尾句：同步为“已修复（9dfdad6 …；task-164 复核并补正向
   用例 …），不新增语言层能力”。

### 3.2 `src/tests/unit/variadic/variadic_macro_test.cpp`（+40 行，补 B8 测试缺口）

新增 `TEST(VariadicMacro, CommaTypeViaTypedef)`，覆盖契约 #32 的**正向侧**
（此前文档声称存在、实际缺失）：
- `typedef two_types<int, char> int_char;` 后 `CXX14_TYPELIST(int_char)` 为 1 元表且
  `tuple_element<0>` 精确等于 `int_char`；
- 与普通类型混用：`CXX14_TYPELIST(int, int_char, char)` 为 3 元表、位置正确；
- 固定元数宏同一契约：`CXX14_TYPELIST_2(int_char, long)` 与手写表同型；
- 该中转类型可作为 `construct` 类型表元素（`typelist<int_char, null_type>`）。
辅助类型 `two_types<A,B>` 定义在测试文件匿名命名空间（C++98 不允许局部类型作模板实参，
故必须 namespace 域；纯 C++98、仅依赖公开头）。

### 3.3 `reports/fix-bug-variadic-001.md`

本报告。

### 未改动（复核通过）

- `src/include/cxx14/variadic/variadic.hpp`：已是正确结论，不改；
- `docs/cxx14兼容说明.md`：已是正确结论，不改；
- 库语义/API：零改动；无 `src/include` 变更（见 §4“改动文件”）。

## 4. 验证记录（本机 g++15.2 / clang++22.1，局部范围；236 全量按 lead 分工由集成侧跑）

> 构建在 `/tmp/build164`（cmake 4.2.3，`-DCXX14_BUILD_TESTS=ON`），只在 /tmp，未入库。
> 配置输出证实新增测试被自动注册：`公开模块 CTest 测试：236 个`。

| 项 | 命令 | 结果 |
|---|---|---|
| 改动文件 | `git diff --name-only` | 仅 `docs/test-contract/variadic.md`、`src/tests/unit/variadic/variadic_macro_test.cpp`（+报告）→ 无库代码变更 |
| 0E/0W 构建 | `cmake --build /tmp/build164 -j2 --target cxx14_test_unit_variadic_variadic_{macro,construct,forward,oracle,tag,typelist}_test cxx14_test_unit_cxx14_selfsuff_variadic_test` | `build_rc=0`；构建日志 `warning` 计数 **0** |
| 双重编译 0 告警 | `g++/clang++ -std=c++98 -Wall -Wextra -pedantic -fsyntax-only -I src/include -isystem src/third_party/googletest/include -I src/tests/unit/variadic/oracle src/tests/unit/variadic/variadic_macro_test.cpp` | 两编译器输出均 **0 行**（0 告警） |
| 模块 ctest | `cd /tmp/build164 && ctest -L cxx14_module_variadic --output-on-failure` | **6/6 PASS**（construct/forward/macro/oracle/tag/typelist） |
| 伞头自足（第 7 个 variadic 相关 TU） | 直接运行 `cxx14_test_unit_cxx14_selfsuff_variadic_test` | **2 tests PASS** |
| 负向全扫描（g++） | `python3 src/tools/run_negative_tests.py --repo src --module variadic --cxx g++ --cxxflags="-Wall -Wextra"` | **7/7 PASS**（`neg_variadic_{bare_template_comma,construct_arity_mismatch,construct_nine_args,empty_macro_call,macro_nine_args,paren_workaround,tuple_element_oob}`） |
| 负向全扫描（clang++） | 同上 `--cxx clang++` | **7/7 PASS** |
| 契约文档一致性（docs 一致性门禁） | `python3 src/tools/check_contract_refs.py --repo src` | **PASS**：无占位符、测试引用全部可解析（含新增 `variadic_macro_test.cpp:CommaTypeViaTypedef`）、计数与表行一致（variadic 34 行） |
| 头唯一性/owner 门禁 | `python3 src/tools/guards/module_guard.py --repo . --gate` | **FAIL：2 条存量违规**（`move/move.hpp:175`→`detail/iterator/addressof.hpp`；`smart_ptr/unique_ptr.hpp:108`→`detail/container/functional_hash.hpp`）——在**未改动的基线 worktree `f09bb96` 上同样 2 条**，与本次文档+测试改动无关（本提交不触碰头文件/include） |
| 残留旧口径扫描 | `grep -rn "供 bugfix 任务\|修复建议仅删注释" docs/ src/` | **0 命中**（旧“未修”措辞已清） |

## 5. 剩余风险 / 建议

1. **语言层无括号 workaround**（C 类边界，不可修）：`CXX14_TYPELIST((T<...>))` 永远编译失败；
   唯一路径 `typedef` 中转。已由负向（2 个）+ 正向（新增 1 个）双向固化。
2. **workspace 级 FINAL-REPORT.md / MASTER_BUGLIST.md 口径滞后**（不在仓库内）：仍标
   “⏳ 未修”，建议 lead 合并后改为“✅ 已修（9dfdad6 + task-164）”；`reports/board-cleanup.md`
   的 task-164 行同步关闭。
3. **module_guard 2 条存量违规**为基线既有（与本题无关），本提交未增减；若按零容忍口径
   需另开任务（涉及 move/smart_ptr 头），建议不要混入本次收尾提交。
4. **未复跑**：老编译器（CentOS6 g++4.4.7 / ubuntu16 g++5.4 / MSVC19.51）与六机增量；本次
   仅文档+测试改动（不触碰 `src/include`），冻结基线已六机 6/6 PASS，风险低；由 lead 在
   增量重跑中确认。
5. 若合并流程要求“报告不进入仓库”：本提交含 `reports/fix-bug-variadic-001.md`（按 lead
   指示放入 commit），合并后可从 `reports/` 移出到 workspace 级目录，不影响其余文件。

## 6. 交付/合并

- 分支：`fix/bug-variadic-001`（基于 `f09bb96`，单提交）
- clone：`/tmp/wt-fix-variadic-001`
- 合并：`git fetch /tmp/wt-fix-variadic-001 fix/bug-variadic-001 && git merge FETCH_HEAD`
- 提交 sha：见 lead 消息（本报告随该提交一起交付）
