# atomic 模块 1.1.7 审查报告（virtual / override / final 接口属性族）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.7 / **virtual / override / final（含析构、访问控制、异常规范）** |
| 模块 | `atomic`（`include/cxx14/atomic/atomic.hpp` 2764 行 + `detail/pre47_compat_include.hpp`、`detail/traits_minimal_include.hpp` 两个 8 行转发头；`tests/**/atomic/**`；`docs/test-contract/atomic.md`） |
| 任务 | `task-173`（owner worker-3；task-163 container、task-181 variadic 之后领取） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-111-base` / `ver117/integration` @ `e282d19b5fba33c2fce4a8ba4a09daaf740e40f1`（`main` 基线；只读基线、未 commit / 未切分支 / 未建 worktree） |
| 参考 | `接口属性审查范围.md` §4（1.1.7 行与 §4.2 atomic 行）、`docs/1.1.7计划书.md`（atomic 行：`P0 候选：__is_final/EBO` → 复核 `spinlock`/`LOCK_GUARD` 非虚析构与非法/合法派生；`全组 P0 候选已由 container/error/tuple 承担，atomic 主要核对基类/兼容设施`；估算 0.5 H）、`docs/铁面测试规范.md`、`tests/cxx14/README.md`；`docs/test-contract/atomic.md` §1/§9/§10（B 类兼容设施口径）、`docs/验证/1.1.6/atomic.md`；GCC 6.4 `third_party/gcc-6.4/`（atomic 为平台后端/兼容实现，无逐字对拍基线，C++14 侧只对拍标准强制且各实现一致的 trait/语义） |
| 编译器 / 矩阵 | 本机 `g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`clang++ 22.1.2`；严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors`（`-std=c++14` / `-std=c++98`）；`-Wsuggest-override` 仅作探针；全量 `ctest`/多机由 lead 最终轮统一执行 |
| 结论 | **P0 = 0；P1 = 0；P1-B = 0；B 类边界 0 新增；C 类 0 新增；P2 = 2**（① 新增 C++14 结构/负向/C++98 回归测试锁定「atomic 家族与公开兼容设施无多态面」；② 契约计数/§3/§7/新增 1.1.7 复核节与本报告同步）。`include/cxx14/atomic/**` **未改**（`git diff -- include/cxx14/atomic` 为空；1.1.6 MSVC x86 constexpr 修复未回退）；源码 `virtual`/`override`/`final` 均为 **0 处**（仅 `atomic.hpp:78` 注释提及 `__is_final`），用户声明析构仅 2 处且均非虚，无公开多态类/虚基类/虚析构；`-Wsuggest-override` C++14 严格探针 atomic-only 与聚合头均 **0 告警**。 |
| 测试 | 新增 `tests/cxx14/atomic/atomic_cxx14_virtual_final_test.cpp`（495 行、3 TEST、90 处 `static_assert`、76 处 `EXPECT_*`/`ASSERT_*`）；新增 `tests/unit/atomic/atomic_virtual_final_test.cpp`（252 行、3 TEST、76 处 `EXPECT_*`，C++98）；新增负向 5 条（§3 #14–#18：4 条 `not polymorphic` + 1 条 final 派生拒绝，均 `NEG-STD: c++14`）；既有 `tests/cxx14/atomic/` 3 TU、`tests/unit/atomic/` 13 TU 回归 |
| 源码改动 | `include/cxx14/atomic/**` **未改**；共享平台头/`tests/CMakeLists.txt`/tools/version/根文档 **未改**；仅改 `docs/test-contract/atomic.md`、新增 7 个测试文件与本报告 |
| 结果 | 严格档：`tests/cxx14/atomic/` 4 TU **14/14 PASS**（g++/clang++）；`tests/unit/atomic/` 14 TU **75/75 PASS**（C++98，g++/clang++）；负向 **21/21 PASS**（g++/clang++）；`-Wsuggest-override` 两编译器 atomic-only 与聚合头均 0 告警；`git diff --check` rc=0；门禁：purity 16/16、contract refs 5/5、includes PASS、license bad=0、layer PASS、platform 10/10、layout PASS。独立路径 `/tmp/cxx14-117-worker3`，未跑全量 `build-1.1.7`/ctest。 |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | `include/cxx14/atomic/**` 无任何 `virtual`/`override`/`final` 代码、无虚析构/虚基类/多态类、无库头硬错误；公开/用户 `final` 语义天然满足（见 §2）；1.1.6 MSVC x86 constexpr 修复未回退 |
| **P1 / P1-B** | **0** | 本模块无多态面可近似/未做项；C++98/C++11 无 `override`/`final` 关键字属既有 B 口径；无新增 B 边界 |
| **P2** | **2** | ① 证据补强：新增 C++14 结构测试（与 `std::atomic` 对拍、`__is_final`/`CXX14_DETAIL_IS_FINAL` 可见性、`override`/`final` 组合）、C++98 结构回归、5 条负向（4 条 `not polymorphic` + 1 条 `final` 派生拒绝）；② 契约同步（§0 计数、§3 16→21 与 #14–#18、§7 清单、新增 1.1.7 复核节）与本报告 |
| **C 类（明确不提供）** | **0 新增** | 沿用既有 C 类口径（`is_final` 公开 trait 不提供等），1.1.7 无新增 |

- **范围对照**：`接口属性审查范围.md` §4.2 atomic 行要求「复核 `spinlock`/`CXX14_ATOMIC_LOCK_GUARD` 非虚析构 + 回归 1.1.6 MSVC x86 constexpr；反对称/继承/多态面——主要核对基类/兼容设施」。本次只读审计确认：公开兼容设施 `spinlock`/`CXX14_ATOMIC_LOCK_GUARD` 析构非虚、类非多态；`CXX14_ATOMIC_BASE`/`CXX14_ATOMIC_FLAG_BASE`/`atomic<T>` 家族继承边全部公开非虚且无虚函数；`__is_final` 相关代码仅在 GCC<4.7 兼容头（`detail/pre47_compat_include.hpp`），atomic 头本身无 `__is_final` 使用点，1.1.7 无需改动。
- **与 `docs/1.1.7计划书.md` 的差异**：计划书 atomic 行 1.1.7 工作描述为「`spinlock`/`LOCK_GUARD` 为非标准公开兼容设施（B）→ 复核非虚析构/派生边界，报告」；本次实测确认**源码无需改动**（P0=0、P2 为测试/契约补强），未超出计划书估算口径；建议 lead 合并时在计划书 atomic 行备注「审计完成：源码未改，P2 测试/契约补强」。
- **验证概览**：见上表「结果」与 §5。

## 1. 审计口径与范围

### 1.1 P 级与判定口径（1.1.7）

- **P0**：公开接口或常用实例化出现硬编译错误/静默行为差异、C++14 模式下 `override`/`final` 语义与标准不符、多态删除/虚析构错误、访问控制越界等必须修复项。
- **P1**：非硬错误但语义/契约不完整；**P1-B**：受 C++98 语言限制以近似或 B 类边界收口。
- **P2**：契约/测试/文档同步与证据补强；不改变库行为。
- 语言基线：atomic 家族为 C++98 可用的平台后端/兼容实现（C++98 无 `override`/`final` 关键字，C++14 模式仅使用 T0 宏展开与语言关键字）；C++14 对拍只用标准强制且各实现一致的 trait（`is_polymorphic`/`has_virtual_destructor`/`is_abstract`/`is_final`/`is_base_of`/`is_convertible`）与标准继承语义，不写宿主 std 实现定义/布局字节数断言。

### 1.2 检查面与结构扫描

- 关键字/语法面：`virtual`、`override`（含 `CXX14_DETAIL_OVERRIDE`）、`final`（含 `CXX14_DETAIL_FINAL`）、`CXX14_DETAIL_IS_FINAL`、用户声明析构 `~X(`、继承基类列表、`protected`/`private` 访问控制。
- 接口面（`cxx14` 公开区，`atomic.hpp`）：
  - `spinlock`（`:180`，`~spinlock()` `:184` 非虚）；
  - `CXX14_ATOMIC_LOCK_GUARD<Lock>`（`:235`，`~CXX14_ATOMIC_LOCK_GUARD()` `:239` 非虚）；
  - `CXX14_ATOMIC_FLAG_BASE`（`:1223`）、`atomic_flag`（`:1230`，`: public CXX14_ATOMIC_FLAG_BASE`）；
  - `CXX14_ATOMIC_BASE<T>` 主模板（前向 `:1146`、定义 `:1270`）与 `CXX14_ATOMIC_BASE<_PTp*>` 偏特化（`:1531`）；
  - `atomic<bool>`（`:1733`，组合成员 `_M_base` `:1736`）、`atomic<_Tp*>`（`:1823`，组合成员 `_M_b` `:1827`）；
  - 12 个整型特化（`:1977`/`:2007`/`:2038`/`:2069`/`:2100`/`:2131`/`:2162`/`:2193`/`:2224`/`:2257`/`:2288`/`:2320`，`struct atomic<T> : CXX14_ATOMIC_BASE<T>` 默认公有继承）。
  - `namespace detail` 区间（`:248`–`:1037`、`:2605`–`:2740`）内的 `spinlock_pool`（`:266`）、`atomic_backend_id`（`:253`）、`atomic_lock_pool_tag`（`:283`）、`compile_time_lock_free`（`:294`）、`selected_backend`（`:322`）、`lock_free_check`（`:364`）、`atomic_ops`（`:402`）、`atomic_pointer_ops`、`atomic_builtin_shim`、`refcount_ops`、`CXX14_ATOMIC_FUTEX_UNSIGNED*`（`:2737`–`:2738`）均为**内部实现**，不属公开面；本次一并扫描确认无 `virtual`/继承/用户虚析构。
- 继承边枚举（13 条，全部非虚）：`atomic_flag` → `CXX14_ATOMIC_FLAG_BASE`（1 条）；12 个整型特化 → `CXX14_ATOMIC_BASE<T>`（12 条）。`atomic<bool>`/`atomic<T*>` 为组合，`CXX14_ATOMIC_BASE<T*>` 自身无基类；`spinlock`/`LOCK_GUARD` 无基类。
- 访问控制：公开基类 `value_type`/`difference_type`/值构造 public；拷贝/移动构造与赋值封印保持 private 未定义（`atomic_flag` `:1261` 起、`atomic<bool>` `:1812` 起、`atomic<T*>` `:1971` 起；整型特化同构，1.1.6 已审）；无 `protected` 面。
- 异常规范：`noexcept` 统一 `CXX14_DETAIL_NOEXCEPT`（1.1.5/1.1.6 已审）；1.1.6 MSVC x86 atomic constexpr 修复对应 `CXX14_DETAIL_CONSTEXPR` 标注保持原状（`git diff -- include/cxx14/atomic` 为空）。
- GCC 6.4 对照：`third_party/gcc-6.4/include/c++/6/bits/atomic_base.h` 的 `__atomic_base`/`__atomic_flag_base`/`atomic<T>` 无虚函数/虚析构、非 final；本库 `CXX14_ATOMIC_BASE` 为 GCC `std::__atomic_base` 对位兼容设施（§9/§10，B 保留），继承结构一致（`atomic_flag` 继承 flag base、整型特化继承 `CXX14_ATOMIC_BASE`、bool/指针为成员组合或对位结构）。GCC 6.4 `atomic_base.h` 无 `override`/`final` 标注（`__atomic_base` 非多态）。

## 2. 审计结果明细

| 检查项 | 结果 | 证据 |
|---|---|---|
| 公开/内部 `virtual` 声明 | **0 处**（仅 `:78` 注释提及 `__is_final`） | `grep -rnE "virtual\|override\|final" include/cxx14/atomic/` → 1 行注释 |
| `override` 关键字/`CXX14_DETAIL_OVERRIDE` | **0 处**（无覆写点） | 同上 grep；`grep -rn "CXX14_DETAIL_OVERRIDE" include/cxx14/atomic/` 空 |
| `final` 关键字/`CXX14_DETAIL_FINAL` | **0 处**（无内部类 final 标定；atomic 内部类无 final 需求） | 同上 grep；`CXX14_DETAIL_FINAL` 0 引用 |
| `CXX14_DETAIL_IS_FINAL`/`__is_final` | atomic 头 **0 使用点**；仅 `atomic.hpp:78` 注释 + 经 `pre47_compat_include.hpp` 在 GCC<4.7 的 `pre47_compat.hpp` 为 `__ATOMIC_*` 补齐顺带定义（不改变 atomic 面） | `grep -rn "__is_final\|CXX14_DETAIL_IS_FINAL" include/cxx14/atomic/` |
| 用户声明析构 | 2 处，均非虚：`~spinlock()` `:184`、`~CXX14_ATOMIC_LOCK_GUARD()` `:239` | 源码直读；`grep -rnE "~[A-Za-z_][A-Za-z0-9_]*\s*\("` 仅此 2 行 |
| 公开多态类/虚基类/虚析构 | **0**；`is_polymorphic`/`has_virtual_destructor`/`is_abstract` 对 atomic 家族、基类、`spinlock`、`LOCK_GUARD` 全 0 | 探针 + `tests/cxx14/atomic/atomic_cxx14_virtual_final_test.cpp` 与 `tests/unit/atomic/atomic_virtual_final_test.cpp` 的 `static_assert`/`EXPECT_*` |
| 与 `std::atomic` 对拍 | `std::atomic<int>/<bool>/<long long>/<int*>/std::atomic_flag` 同四项均 `poly=0/vdtor=0/abstract=0/final=0` | 同上 cxx14 测试（`std::` 为 oracle，不写实现定义布局断言） |
| 公开继承与 `override`/`final` 组合 | 13 条继承边公开非虚可上转；`atomic<int>*`→`CXX14_ATOMIC_BASE<int>*`、`atomic_flag*`→基类可隐式转换；用户 `override` 派生类覆写虚函数、`final` 类含 atomic 成员、`override` 派生自 `CXX14_ATOMIC_BASE` 等均成立 | cxx14 测试 `PublicInheritanceAndUserDerivationWork`、`OverrideAndFinalComposeWithAtomicMembers`；C++98 测试 `PublicInheritanceAndDerivationWorkInCxx98` |
| `atomic<bool>`/`atomic<T*>` 组合关系 | 非继承基类（`!is_base_of<CXX14_ATOMIC_BASE<bool>, atomic<bool>>`、`!is_base_of<CXX14_ATOMIC_BASE<int*>, atomic<int*>>`） | cxx14 测试 static_assert 锁定（不把非标准内部结构写成公开承诺） |
| 访问控制边界 | 拷贝/赋值 private 封印有效（既有负向 `neg_copy_constructor_private.cpp` PASS）；无 protected；公开基类成员 public | 负向 21/21 PASS；基类/`atomic_flag` 构造/`load`/`store` 公开可用 |
| 异常规范 | `~spinlock()`/`~CXX14_ATOMIC_LOCK_GUARD()` 非 `noexcept` 标注（C++98 无 noexcept；与 1.1.5 口径一致）；atomic 操作 `CXX14_DETAIL_NOEXCEPT` 未改 | 1.1.6 cxx14 noexcept 测试 4 TEST 回归 PASS |
| `-Wsuggest-override` | atomic-only TU **0 条**；聚合头 `#include <cxx14/cxx14.hpp>` C++14 严格档 **0 条**（g++/clang++） | 探针 `/tmp/cxx14-117-worker3/atomic117/probe.cpp` 与 umbrella TU；`-Wsuggest-override -Werror` 均 rc=0 |
| 用户 `final` 语言语义 | 含 atomic 成员的 `final` 类派生被 C++14 编译器拒绝（g++ `cannot derive from 'final' base` / clang++ `base ... is marked 'final'`） | 负向 `neg_atomic_final_holder_derivation.cpp`（`NEG-STD: c++14`）两编译器 PASS |
| 1.1.6 MSVC x86 constexpr 修复 | 未回退：`include/cxx14/atomic/**` 无工作树改动；`CXX14_DETAIL_CONSTEXPR` 标注保持原状 | `git diff --stat -- include/cxx14/atomic` 空；`atomic_cxx14_constexpr_test.cpp` 2 TEST 回归 PASS |

## 3. P0 / P1 / P2 处置

- **P0 = 0**：无改动。audit 结论：atomic 模块不存在 `virtual`/`override`/`final` 相关缺陷或库头硬错误；`spinlock`/`LOCK_GUARD` 非虚析构、`CXX14_ATOMIC_BASE` 继承结构、`atomic_flag` 公开继承均符合当前 B 类兼容设施口径与 C++14 可观察语义。
- **P1 = 0 / P1-B = 0**：无新增近似处理项。
- **P2-1（已做）**：新增 C++14 测试 `tests/cxx14/atomic/atomic_cxx14_virtual_final_test.cpp`（495 行、3 TEST、90 处 `static_assert`、76 处 `EXPECT_*`/`ASSERT_*`）——结构扫描证据、`std::atomic` trait 对拍、13 条继承边与组合关系、`override`/`final` 组合、`__is_final`/`CXX14_DETAIL_IS_FINAL` 宏可见性、负向等价的编译期断言；新增 C++98 测试 `tests/unit/atomic/atomic_virtual_final_test.cpp`（252 行、3 TEST、76 处 `EXPECT_*`）——C++98 下结构语义、继承边上转、用户派生、含 atomic 成员的多态包装类虚析构/覆写派发（C++98 档无 `override`/`final` 关键字，锁定其保护的结构语义）。
- **P2-2（已做）**：新增负向 5 条（§3 表格 #14–#18）：`neg_atomic_int_not_polymorphic.cpp`、`neg_atomic_flag_not_polymorphic.cpp`、`neg_atomic_base_not_polymorphic.cpp`、`neg_atomic_spinlock_not_polymorphic.cpp`（`NEG-STD: c++14`，`NEG-EXPECT: not polymorphic`，`dynamic_cast<void*>` 拒绝源类型非多态）、`neg_atomic_final_holder_derivation.cpp`（final 语言语义；`NEG-EXPECT: cannot derive from .final.|is marked .final.`）。选型理由：`is_polymorphic=0`/`is_final=0` 是正向 trait 断言，无法防止「未来给 atomic 家族加虚函数」类回归被 trait 测试自身同步改漏洞；负向用例从编译失败侧锁定「无多态面」，future 误加虚函数会使 `dynamic_cast<void*>` 转为合法、NEG-EXPECT 不再命中而失败。`final` 派生负向锁定 C++14 关键字语义未被原子设施破坏。
- **跨模块事项**：无。T0 `override_spec.hpp` 经 `platform.hpp` 对 atomic 可见（`CXX14_DETAIL_OVERRIDE/FINAL/IS_FINAL` 均可见），但 atomic 无使用点、无需改动；`CXX14_DETAIL_FINAL` 在平台门禁的零引用提示属 T0/tuple 已登记事项，与 atomic 无关（atomic 不引入 final 标注，也不新增该宏引用）。

## 4. 契约与测试同步

- `docs/test-contract/atomic.md`：
  - §0：`测试目录` 计数更新（unit 13→14 TU / 72→75 TEST；cxx14 3→4 TU / 11→14 TEST；负向 16→21）；`完成状态` 改为 **1.1.7 当前快照**；新增 `1.1.7 变更` 行；契约行数 52 行（A 32 / B 8 / C 8 / D 4；含 §1.8 兼容设施 5 行 A27–A31，不含兼容 47 行 = A27/B8/C8/D4；1.1.7 不增删契约行）。
  - §3：`16 个源文件`→`21 个源文件`；表格新增 #14–#18 五行（4 条 `not polymorphic` + 1 条 final 派生拒绝，附 `NEG-EXPECT` 摘要）。
  - §7：负向 16→21 条、unit/cxx14 计数、`ctest` 本轮预估（unit 14 + std14 4 = 18，以集成实际输出为准）。
  - 文末新增「## 1.1.7 virtual / override / final 复核（worker-3，task-173）」节：P0/P1/P2、结构事实（13 条继承边 + 组合）、trait 对拍、新增测试/负向、验证命令与结果、B 边界/残余风险。
- **未改动**：`include/cxx14/atomic/**`、`tests/CMakeLists.txt`、共享平台头、其他模块文件、根文档、`version.hpp`。
- 新测试文件符合 `tests/cxx14/README.md`：只用公开聚合头（`<cxx14/atomic/atomic.hpp>`、`<cxx14/type_traits/type_traits.hpp>`）、无 `#if`/平台宏/`CXX14_*` 非公开测试宏、无 `cxx14::detail::`、无 `using namespace std`、无空/恒真/条件跳过断言、文件名 `*_test.cpp` 由 CMake glob 自动注册（需 lead 集成重跑 CMake 生成）。

## 5. 验证命令与结果

> 独立构建路径 `/tmp/cxx14-117-worker3`（gtest 对象 `gtest-gcc`/`gtest-clang`/`gtest98-gcc`/`gtest98-clang`），未与其它 worker 共用/并发跑 `build-1.1.7`；全部真实执行，未用全量 ctest 替代。

| 项 | 命令（要点） | 结果 |
|---|---|---|
| 新 C++14 测试 + 既有 cxx14 回归 | `g++`/`clang++` 严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -isystem third_party/googletest/include`；4 TU（`atomic_cxx14_{virtual_final,constexpr,noexcept,traits}_test.cpp`）+ gtest | 两编译器均 **14/14 PASS**（constexpr 2 + noexcept 4 + traits 5 + virtual_final 3），rc=0 |
| 新 C++98 unit 测试 | `g++`/`clang++` `-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests -isystem third_party/googletest/include`；`tests/unit/atomic/atomic_virtual_final_test.cpp` | 两编译器均 **3/3 PASS**，rc=0 |
| unit 全量回归（C++98） | 同上严格档编译 `tests/unit/atomic/*_test.cpp`（14 TU）+ gtest98 对象 | 两编译器均 **14 TU / 75 TEST PASS**（基线 13 TU / 72 TEST，+1 TU/+3 TEST），rc=0 |
| 负向测试（atomic 21 条） | `python3 tools/run_negative_tests.py --repo . --module atomic --cxx g++ --gate`；`--cxx clang++ --gate` | 两编译器均 **21/21 PASS、FAIL 0**（新增 5 条全 PASS，旧 16 条无回归） |
| override 建议探针 | `g++`/`clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override -Iinclude -fsyntax-only`；atomic-only TU 与 `#include <cxx14/cxx14.hpp>` 聚合头 | 两编译器均 **0 告警**（rc=0） |
| trait/结构探针 | `/tmp/cxx14-117-worker3/atomic117/probe.cpp`（`std::` trait 对拍、`__is_final`/`CXX14_DETAIL_IS_FINAL` 可见性、`override`/`final` 组合、继承/转换断言） | g++/clang++ 严格档编译运行 rc=0 |
| 纯度门禁 | `python3 tools/test_purity.py --repo . --module atomic --gate` | 16 项 FAIL 0（R1–R16 全 0，exit 0） |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module atomic` | 5 项 FAIL 0（exit 0；新增/修改后复跑） |
| 测试包含粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（执行时 1276 条 cxx14 include、允许 21 头、0 条细粒度/detail、0 个 detail 测试目录） |
| 许可证头 | `python3 tools/check_license_headers.py --repo .` | 首次执行（19:47）`total=990 derived=68 self=922 bad=0`；复跑（19:51）`total=1002 derived=68 self=931 bad=3`——3 个 bad 全为并发 worker 新增的 typeindex 文件（`tests/negative/typeindex/neg_typeindex_not_polymorphic.cpp`、`neg_typeindex_private_member_not_accessible.cpp`、`tests/cxx14/typeindex/typeindex_cxx14_virtual_final_test.cpp`，不在本模块写域，非 atomic 引入）；本模块新增 7 个测试文件与报告均带标准许可头 |
| 分层守卫 | `python3 tools/layer_guard.py --repo . --gate` | PASS（执行时 161 头、违规 0、悬空 0） |
| 平台守卫 | `python3 tools/platform_guard.py --repo . --gate` | 10 项 FAIL 0（exit 0；R9 既有警告级提示非本轮引入） |
| 布局检查 | `python3 tools/check_layout.py --repo .` | PASS（L7 161 个头文件；两级公开面完整） |
| 空白检查 | `git diff --check -- include/cxx14/atomic tests/cxx14/atomic tests/unit/atomic tests/negative/atomic docs/test-contract/atomic.md docs/验证/1.1.7/atomic.md` | rc=0，无输出 |
| 源码未改确认 | `git diff --stat -- include/cxx14/atomic`；`git status --short -- include/cxx14/atomic` | 均无输出（`include/cxx14/atomic/**` 未改） |

> 未执行：全量 `ctest`/`build-1.1.7`、覆盖率 `coverage_report.py --module atomic --gate`（遵守独立构建约束，由 lead 合并后统一跑）；MSVC/`-m32`/TSan 多机矩阵未在本轮重跑（1.1.6 历史记录保留在 `docs/验证/1.1.6/atomic.md`，本轮源码未改不引入回归）。

## 6. 跨模块 / 残余风险

- **共享平台/根文档/CMake/tools**：未改。T0 `override_spec.hpp` 已在基线包含（`platform.hpp` 经 `override_spec.hpp` 暴露 `CXX14_DETAIL_OVERRIDE/FINAL/IS_FINAL`），atomic 0 使用，无需 lead 额外改动。
- **B 类边界（未改，已在 §1.8/§9/§10 与契约 1.1.7 节登记）**：
  1. C++98/C++11 无 `override`/`final` 关键字与 `is_final` 公开 trait（`is_final` 为 C 类不提供；`CXX14_DETAIL_IS_FINAL` 在 GCC<4.7 回退 0，现代 g++/clang++ C++98 下 `__is_final` 对普通类恒 0），本模块无使用点；
  2. `atomic<bool>`/`atomic<T*>` 为组合实现而非继承（公开面不承诺基类关系，非标准内部结构，1.1.7 不改）；
  3. `spinlock`/`CXX14_ATOMIC_LOCK_GUARD` 为非标准公开兼容设施（B5，`atomic.hpp:78` 附近与 §1.8 文档口径），非虚析构/非多态为现状，不承诺标准语义；用户从其派生合法且无需 `override`；
  4. `atomic` 1.1.6 MSVC x86 constexpr 修复仅在仓库源码层保持，未在 MSVC/多机复测（由 lead 集成矩阵执行）；
  5. GCC<4.7 的 `__is_final` 回退非 atomic 使用路径（`pre47_compat.hpp` 为 `__ATOMIC_*` 补齐顺带定义，atomic 自身无 `__is_final` 依赖）。
- **残余风险**：低。audit 面为纯结构/关键字/继承/访问控制，无多态语义需运行时验证；新测试锁定结构，若未来给 atomic 家族引入虚函数或虚基类，负向 `not polymorphic` 用例会失败提示契约回归。未跑全量 `ctest`/覆盖率与 MSVC 矩阵为流程性残余，由 lead 集成轮兜底。
- **测试有效性说明**：负向 5 条全部 `NEG-STD: c++14`（T1 机制，`run_negative_tests.py --selftest` 由 lead/task-162 覆盖，本模块未改工具）；4 条 `not polymorphic` 在修复前（无虚函数）即命中 `NEG-EXPECT`，final 派生负向在修复前后均由 C++14 编译器拒绝（其价值是锁定关键字语义而非先红后绿）。

## 7. 文件清单

新增（7 个测试 + 1 报告）：

- `tests/cxx14/atomic/atomic_cxx14_virtual_final_test.cpp`（495 行，3 TEST，90 处 `static_assert`，76 处 `EXPECT_*`/`ASSERT_*`）
- `tests/unit/atomic/atomic_virtual_final_test.cpp`（252 行，3 TEST，76 处 `EXPECT_*`，C++98）
- `tests/negative/atomic/neg_atomic_int_not_polymorphic.cpp`（22 行）
- `tests/negative/atomic/neg_atomic_flag_not_polymorphic.cpp`（20 行）
- `tests/negative/atomic/neg_atomic_base_not_polymorphic.cpp`（21 行）
- `tests/negative/atomic/neg_atomic_spinlock_not_polymorphic.cpp`（20 行）
- `tests/negative/atomic/neg_atomic_final_holder_derivation.cpp`（20 行）
- `docs/验证/1.1.7/atomic.md`（本报告）

修改：

- `docs/test-contract/atomic.md`（§0 计数/1.1.7 变更、§3 21 条与 #14–#18、§7 计数、新增 1.1.7 复核节）

未改：

- `include/cxx14/atomic/**`（`atomic.hpp` 2764 行原样；`detail/` 两个转发头原样）
- `tests/cxx14/atomic/` 既有 3 TU、`tests/unit/atomic/` 既有 13 TU、`tests/negative/atomic/` 既有 16 条（未弱化/跳过/删除）
- `tests/CMakeLists.txt`（新测试由既有 glob 自动注册；集成需重跑 CMake 生成）
- `docs/验证/1.1.6/atomic.md`（历史报告保留不回改）

## 8. 结论

`atomic` 模块 1.1.7 virtual / override / final 审查为 **无 P0/P1 的只读审计型通过**：公开与内部类均无多态面，2 处用户声明析构非虚且属非标准兼容设施（B 口径），13 条公开继承边全部非虚且可上转，拷贝/赋值 private 封印与 1.1.6 constexpr 修复保持原状；`override`/`final` 在 C++14 语言层与 atomic 成员/基类组合正常。本轮以 P2 测试（C++14 3 TEST / C++98 3 TEST / 负向 5 条）与契约/报告同步补强证据，验证全绿；残余仅流程性矩阵（全量 ctest、MSVC/多机）留待 lead 集成轮。
