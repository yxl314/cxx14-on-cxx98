# bitset 模块 · 1.1.5 属性审计报告（noexcept / throw / 异常规范）

| 项 | 值 |
|---|---|
| 版本 / 主题 | cxx14 1.1.5 · noexcept / throw / 异常规范 |
| 基线 / 集成 | 基线 `84acc17ae`；最终态为主仓 `ver115/integration`（库侧 P0 修复 `ddbe9beeb`、异常规范统一 `c35c77914`；测试整改 `dd94bbb2b` / `ver115/iron-g1`） |
| 审计对象 | `include/cxx14/bitset/bitset.hpp`（最终 1492 行；基线 1488 行、**0 处**不抛规范；最终 **126 处声明**用 `CXX14_DETAIL_NOEXCEPT`，另 1 处头注释） |
| 参考面 | `third_party/gcc-6.4/include/c++/6/bitset`（GCC 6.4）+ C++14 [bitset]（N4140）+ 宿主 `std`（GCC 13.3.0 `/usr/include/c++/13/bitset`）双列对拍 |
| 异常规范载体 | `CXX14_DETAIL_NOEXCEPT`（`detail/platform/compiler/noexcept_spec.hpp`）：C++11+/MSVC≥1900 → `noexcept`；纯 C++98 → `throw()` |
| 本机 | g++ 13.3.0（Ubuntu 13.3.0-6ubuntu2~24.04.2）、clang++ 18.1.3 |
| 探针 / 构建 | `/home/honor/桌面/tmp/cxx14-115-probes/bitset/` · `/home/honor/桌面/tmp/cxx14-iron-builds/g1-{gcc,clang}` |
| 结论 | **P0 = 4 项（39 公开/可观察声明 + 87 内部助手 = 126 处，已修复）**；P1/B = 0；P2 = 4（登记/说明）；基线 58 处 `noexcept` 不一致 → 修复后 **0**。**标准未规定 / 契约选择登记**：`to_ulong`/`operator[]` 等可抛成员标准未规定 noexcept、宿主漂移不入 std 对拍；`_Base_bitset<0>::_M_getword` 参考漂移；见 §4.2/§4.3 |

## 1. 审计口径与范围边界

- 依据 `docs/1.1.5计划书.md`：P0 = 标准/GCC 6.4 为**无条件 noexcept** 而 cxx14 缺失（退化），或可抛面被误标；P1/B = C++98 载体近似与条件 noexcept 无法表达；P2 = 真值对齐/测试/文档。参考选择沿用 1.1.4 口径：以 C++14 标准 + GCC 6.4 为准；GCC 6.4 与 GCC 13 不一致处登记漂移、不按 GCC 13 翻转。
- 范围：`bitset` 全部公开 API 的异常规范（构造/赋值/位运算/移位/查询比较/转换/流/`reference` 代理/SGI 扩展/hash）及承载它们的内部助手（`_Base_bitset`、`_Sanitize`、`_Sanitize_val`、`detail::bitset` 位置检查）。
- 边界：`detail::uint64_t`（platform）、`container::_Hash_impl`（container）、`detail::bitset::__throw_*`（error）不动；无条件不抛规范经 `CXX14_DETAIL_NOEXCEPT` 落到 C++98 兼容载体（C++14/MSVC 为 `noexcept`，纯 C++98 为 `throw()`），无语言模式分支；bitset 中**不存在**条件 noexcept（GCC 6.4/13 全为无条件），故无「条件 noexcept 被写成无条件」类问题；改动全部是**新增**不抛规范（基线 0 → 126 声明），无删除、无放宽。
- 标准未规定项：`to_ulong`/`to_ullong`/`to_string`/`operator[]`/`set/reset/flip(pos)`/`test`/字符串/指针构造/流 I/O 在 C++14 [bitset.members] 中**未规定** `noexcept`（其中 `to_ulong` 等抛 `overflow_error`、按位置 API 抛 `out_of_range`）；本库保持可抛，不以宿主 std 的实现细节作为规范真值（见 §4.3）。

## 2. 对拍结果

### 2.1 探针矩阵（`-std=c++14`，`probe_noexcept.cpp`，76 项取值）

| 阶段 | 结果 |
|---|---|
| 基线（`84acc17ae` 的 `bitset.hpp`） | 76 项取值中 **58 项不一致**（std/GCC 6.4 真值=1，cxx14=0）；另 `ns=` 行 |
| 修复后（`CXX14_DETAIL_NOEXCEPT` → C++14 模式 `noexcept`） | 76 项 **全部一致**（`diff base_std.out fix_cxx14.out` 仅剩 `ns=` 行） |

- 探针按 `noexcept(expr)` 直接求值；对默认构造、`uint64` 构造（`0ULL`/`0UL`/`0`）、`&=`/`|=`/`^=`/`<<=`/`>>=`、`set()`/`reset()`/`flip()`、`operator~`、`count`/`size`/`all`/`any`/`none`/`==`/`!=`、成员 `<<(size_t)`/`>>(size_t)`、`_Find_first`/`_Find_next`、`_Unchecked_*` 5 个、`hash<bitset<8>>`/`hash<bitset<0>>`、自由 `&`/`|`/`^`、`reference` 的 `=(bool)`/`=(const reference&)`/`~`/`bool`/`flip` 逐项与 `std::bitset` 对拍；`bitset<0>` 特化单列重复验证同一声明。
- 一致项（无需修）：拷贝/移动构造与赋值、`string`/`char*` 构造、`set/reset/flip(pos)`、`test`、`operator[]` 两版、`to_ulong`/`to_ullong`/`to_string`、流 `>>`/`<<`、`~reference`（C++14 隐式 noexcept），均保持 potentially-throwing / 原有真值。
- 编译期红→绿（C++14 档代表 3 条）：基线头下 `static_assert(noexcept(cxx14::bitset<8>()))`、`noexcept(declval<B8&>() &= declval<const B8&>())`、`noexcept(declval<const B8&>().count())` 均 `static assertion failed`（exit=1）；修复后同 3 条 exit=0。入库 C++14 测试的 **81 条 `static_assert`** 即此红→绿的固化。

### 2.2 参考真值 vs 最终实现 vs 处置（GCC 6.4 行号 / GCC 13 行号）

| API 组 | 参考（GCC 6.4；GCC 13） | 1.1.5 处置 |
|---|---|---|
| `bitset()` / `bitset(uint64)` | 861 / 866（`_GLIBCXX_NOEXCEPT`）；929 | **P0-1** `CXX14_DETAIL_NOEXCEPT` |
| `&= |= ^= <<= >>=` | 964 / 971 / 978 / 993 / 1006；1041/1049/1057/1073/1087 | **P0-1** `CXX14_DETAIL_NOEXCEPT` |
| `set()` / `reset()` / `flip()` / `operator~()` | 1067 / 1091 / 1115 / 1136；1153/1179/1205/1228 | **P0-1** `CXX14_DETAIL_NOEXCEPT` |
| `count` / `size` / `==` / `!=` / `all` / `any` / `none` | 1287 / 1292 / 1298 / 1302 / 1326 / 1334 / 1342；1362/1367/1374/1380/1407/1416/1425 | **P0-1** `CXX14_DETAIL_NOEXCEPT` |
| 成员 `<<(size_t)` / `>>(size_t)` | 1348 / 1352；1432/1437 | **P0-1** `CXX14_DETAIL_NOEXCEPT` |
| 自由 `&` / `|` / `^` | 1425 / 1434 / 1443；1553/1563/1573 | **P0-1** `CXX14_DETAIL_NOEXCEPT` |
| `_Find_first` / `_Find_next` | 1363 / 1374；1449/1461 | **P0-2** `CXX14_DETAIL_NOEXCEPT` |
| `_Unchecked_set(pos)` / `(pos,val)` / `_Unchecked_reset` / `_Unchecked_flip` / `_Unchecked_test` | 1026 / 1033 / 1043 / 1050 / 1057；1108/1116/1127/1135/1142 | **P0-2** `CXX14_DETAIL_NOEXCEPT` |
| `~reference` / `=(bool)` / `=(const reference&)` / `operator~` / `operator bool` / `flip` | 815 / 约 820 / 约 830 / 842 / 846 / 851；878/884/896/908/913/919 | **P0-3** `CXX14_DETAIL_NOEXCEPT`；拷贝构造保持隐式（GCC 13:872 `= default`，`is_nothrow_copy_constructible` 已为 1） |
| `hash<bitset<N>>::operator()` / `hash<bitset<0>>::operator()` | 1561-1568 / 1573 | **P0-4** `CXX14_DETAIL_NOEXCEPT` |
| 私有 `reference(bitset&, size_t)` | 约 809-811（`_GLIBCXX_NOEXCEPT`）；865 | **P0-3** `CXX14_DETAIL_NOEXCEPT`（私有，仅真值对齐；见 P2-2） |
| `set/reset/flip(pos)`、`test`、`operator[]`、`to_ulong`/`to_ullong`/`to_string`、`string`/`char*` 构造、流 `>>`/`<<` | 均**无** noexcept（GCC 6.4 与 GCC 13 一致） | 保持可抛（直接 `static_assert(!noexcept(...))` + 运行期抛出用例锁定，未改） |
| `bitset(unsigned long)` C++98 分支 / `bitset(0UL)`/`bitset(0)` | C++14 档 GCC 仅 `unsigned long long` 构造（866）；`0UL`/`0` 经 ULL 转换 | 形参 `detail::uint64_t`（LP64=`unsigned long`）；标不抛后 `noexcept(bitset(0UL/0))` = 1 = std（无漂移） |
| `_Base_bitset<_Nw>/<1>` 非抛助手、`_Sanitize`、`_Sanitize_val`、`__shift_position::_S_in_range` | GCC 6.4 均 `_GLIBCXX_NOEXCEPT`（78/82/…/188/199/208/377/382/465/470/474/523/527/612/616/620 等） | **随 P0 真值对齐**（87 声明，不改行为） |
| `_Base_bitset<0>::_M_getword(size_t)`（非 const，抛 `out_of_range`） | GCC 6.4:557-560、GCC 13:578-581 标 `_GLIBCXX_NOEXCEPT` 但体内 `__throw_out_of_range` | **不标**（保持可抛）；登记漂移，见 §4.2 |

### 2.3 参考漂移（GCC 6.4 ↔ GCC 13）

bitset 异常规范在两版 GCC 间**逐项一致**（含 `_Base_bitset<0>::_M_getword` 均 noexcept、两版均无 `swap`）。唯一刻意不跟随项见 §4.2-P2-1。

## 3. P0（已修复，`include/cxx14/bitset/bitset.hpp`，共 126 处声明）

- **P0-1 bitset 无条件不抛面（23 公开声明）**：`bitset()`、`bitset(uint64)`、`&= |= ^= <<= >>=`、`set() reset() flip() operator~()`、`count size == != all any none`、成员 `<<(size_t)/>>(size_t)`、自由 `& | ^`。基线全部 `noexcept(expr)=false`（std=1）→ 现全部 true。内部同源助手（`_Base_bitset<_Nw>/<1>` 非抛成员、`_Sanitize`、`_Sanitize_val`、`_S_in_range`）同标。
- **P0-2 SGI 扩展面（7 公开声明）**：`_Find_first`、`_Find_next`、`_Unchecked_set(pos)`、`_Unchecked_set(pos,val)`、`_Unchecked_reset`、`_Unchecked_flip`、`_Unchecked_test`（GCC 6.4 1026-1057/1363/1374 为 public `_GLIBCXX_NOEXCEPT`）。
- **P0-3 reference 代理面（7 声明：5 公开 + 私有构造 + 析构）**：`~reference()`、`=(bool)`、`=(const reference&)`、`operator~()`、`operator bool()`、`flip()`、私有 `reference(bitset&,size_t)`。C++14 档 `~reference` 原本已隐式 noexcept，补标统一两档；`bitset<0>` 越界 `operator[]` 行为见 P2-2。
- **P0-4 hash 面（2 声明）**：`hash<bitset<N>>::operator()`、`hash<bitset<0>>::operator()`（GCC 6.4:1561-1568/1573 `_GLIBCXX_NOEXCEPT`）。
- 合计：**39 声明**（38 公开/可观察 + 1 私有）+ **87 内部助手声明** = 126 处 `CXX14_DETAIL_NOEXCEPT`；无一处删除既有规范、无行为代码改动（除 P2-2 所述前置条件违反路径因真值对齐而与 GCC 一致地 terminate）。`_Base_bitset<0>::_M_getword(size_t)`、general `_M_do_to_ulong/_M_do_to_ullong`、`__check_position::_S_check` 及全部可抛公开面**不标**。

## 4. P1 / B 登记、参考漂移、跨模块与「标准未规定 / 契约选择」

- **P1 / B：0 项**。bitset 参考面无条件 noexcept，C++98 档 `throw()` 可 1:1 表达（C++14/MSVC 档 `noexcept`），无载体近似；无需 B 登记。

### 4.2 参考漂移（登记，不修）

- `_Base_bitset<0>::_M_getword(size_t)` 非 const：GCC 6.4:557-560 / GCC 13:578-581 标 `_GLIBCXX_NOEXCEPT` 却在体内 `__throw_out_of_range`；cxx14 保留可抛（不加不抛规范），使 `bitset<0>` 的公开按位置 API（`set/reset/flip/test`，经 `_S_check` 先抛）与 `to_ulong/to_ullong` 语义清晰。影响仅限 cxx14 内部名 `noexcept(_Base_bitset<0>()._M_getword(0))`=false vs GCC=true；标准不要求。`_Unchecked_set` 等若在 `bitset<0>` 上调用越界，因已标不抛而与 GCC 一致地 terminate（前置条件违反）。
- **跨模块发现：0 项新增**。bitset 仅使用 `container::_Hash_impl`（纯 FNV 字节哈希，不抛）、`detail::uint64_t`（platform 类型别名）、`detail::bitset::__throw_*`（error 抛出点）；无需改平台层/其它模块。`CXX14_DETAIL_NOEXCEPT` 由共享平台头 `noexcept_spec.hpp` 提供（汇总轮统一），bitset 只消费。

### 4.3 标准未规定 / 契约选择登记

| 项 | 标准状态（C++14） | 本库选择 / 证据 |
|---|---|---|
| `to_ulong`/`to_ullong`/`to_string` | [bitset.members] 未规定 `noexcept`；`to_ulong`/`to_ullong` 可抛 `overflow_error` | 保持可抛；直接 `static_assert(!noexcept(...))`（`bitset_cxx14_noexcept_test.cpp:175–178`）+ 运行期 `EXPECT_THROW` 锁定 |
| `operator[]`（const/非 const） | 未规定 `noexcept`（按位置 API 可抛 `out_of_range`） | 保持可抛；直接 `static_assert(!noexcept(...))` 锁定；不随宿主 std 的 `noexcept` 实现漂移 |
| `set/reset/flip(pos)`、`test(pos)` | 未规定 `noexcept`（可抛 `out_of_range`） | 保持可抛；`set`/`test` 另保留与 `std::bitset` 的负向对拍（两宿主均非 noexcept）；越界运行期抛出用例锁定 |
| `string`/`char*` 构造、流 `>>`/`<<` | 未规定 `noexcept`（可抛） | 保持可抛（运行期/负向用例覆盖） |
| `_Base_bitset<0>::_M_getword` | 标准不要求；GCC 6.4/13 实现标 `noexcept` 却可抛 | 记参考漂移（§4.2），保持可抛 |
| `CXX14_DETAIL_NOEXCEPT` 平台映射 | C++98 `throw()` / C++11+ `noexcept`；MSVC 对 C++98 `throw()` 不强强制 terminate | MSVC 走 `noexcept`、纯 C++98 走 `throw()`，与 GCC/Clang 及标准终止语义一致（`noexcept_spec.hpp`） |
| `hash<bitset>` 不抛 | GCC 6.4 标 `_GLIBCXX_NOEXCEPT`；标准 [bitset.hash] 未强制 noexcept | 按参考源对齐标不抛；哈希为纯字节 FNV-1a、无分配/抛点，不抛承诺真实 |
| `~reference()`（C++14 隐式 noexcept） | C++14 析构隐式 noexcept；C++98 无关键字 | 两档统一标 `CXX14_DETAIL_NOEXCEPT`；真实不抛 |

## 5. P2（已做 / 建议）

- **P2-1（登记，已做）**：`_Base_bitset<0>::_M_getword(size_t)` 漂移说明（§4.2）；建议后续版本若统一内部异常规范再评估，不随 GCC 改为 noexcept+throw 体内抛出。
- **P2-2（行为说明，已做）**：`bitset<0>()[0]` 在 1.1.4 会抛 `std::out_of_range`（经私有 `reference` 构造内 `_M_getword`）；1.1.5 起私有 `reference(bitset&, size_t)` 标不抛，越界（前置条件违反，`pos >= N`）与 GCC 6.4/13 一致地 terminate；公开按位置 API（`set/reset/flip/test`）仍抛 `out_of_range`（经 `_S_check` 先检查）。本模块单元测试未依赖 `bitset<0>()[0]` 抛出。
- **P2-3（建议，未做）**：`reference` 隐式拷贝构造在 C++14 档仍可能触发 `-Wdeprecated-copy`（1.1.4 P2-1 遗留）；C++98 无法写 `= default`，且显式「拷贝构造 + 拷贝赋值」会改变 C++14 隐式移动语义的真值；本轮仅补不抛规范，`is_nothrow_copy_constructible` 已 = std。建议后续若允许标准分支再显式 default。
- **P2-4（docs 同步，写范围外）**：`docs/test-contract/bitset.md` 旧计数（公开头 1474 行、6 unit TU/54 TEST）与现码（1492 行、11 unit TU/101 TEST + 2 cxx14 TU）不一致；`docs/API分析/api-surface/target/bitset.md` 若含异常规范列需同步；`tests/cxx14/README.md` 已由 gate owner 更新为铁面规则。负向 `tests/negative/bitset/` 3 项（`neg_bitset_assign_charptr.cpp`、`neg_bitset_implicit_charptr.cpp`、`neg_bitset_reference_default_ctor.cpp`）未随本轮改动；由负向门禁统一复跑。

## 6. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/bitset/bitset.hpp` | P0 修复 + 规范统一 | 126 处 `CXX14_DETAIL_NOEXCEPT`（39 公开/可观察声明 + 87 内部助手）；头部注释补「无条件 noexcept → CXX14_DETAIL_NOEXCEPT（C++14/MSVC 为 noexcept，C++98 为 throw()）」；`c35c77914` 统一把 `throw()` 记为 `CXX14_DETAIL_NOEXCEPT` |
| `tests/cxx14/bitset/bitset_cxx14_noexcept_test.cpp` | 新增 | C++14 对拍（369 行；5 TEST/73 EXPECT/81 static_assert）：std 对拍 + 本库侧直接断言；TEST：`AnnotatedNoexceptOpsRunAndMatchStd`、`ReferenceProxyAnnotatedOps`、`SgiExtensionsAndHash`、`ThrowingPathsStillPropagate`、`ZeroWidthAndMultiwordBasics` |
| `tests/cxx14/bitset/bitset_cxx14_a_review_test.cpp` | 修改 | 铁面整改：补运行期 `EXPECT_EQ`（含与 `std::bitset` 的 `count()` 等对拍），删旧 support 依赖；3 TEST/40 EXPECT（197 行） |
| `tests/unit/bitset/bitset_throw_contract_test.cpp` | 新增 | C++98 运行期回归（227 行；6 TEST/82 EXPECT）：`AnnotatedNoexceptOpsRunCorrectly`、`ReferenceProxyAnnotatedOps`、`SgiExtensionsAnnotatedOps`、`IndexedThrowPathsStillPropagate`、`StringPointerCtorThrowPaths`、`ToIntegralOverflowStillPropagates` |
| `tests/unit/bitset/*`（11 个测试 + 2 个支持头） | 修改 | 铁面整改：删旧宏/`tests/support`/`detail` 引用/`#if`；`std::string`/`wstring`/`size_t` 等 oracle 改 `bstest` 测试数据或 `cxx14::size_t`，`std::bitset` 对拍集中 cxx14 TU；自赋值改别名/临时写法；`ino64_t` 改 `cxx14::uint64_t`；guard 改 `CXX14_TESTS_*` |
| `docs/验证/1.1.5/bitset.md` | 修改 | 本报告（最终态口径） |

未改 `tests/CMakeLists.txt`（GLOB 自动注册）；未改版本/伞头/CHANGELOG/平台层（`noexcept_spec.hpp` 为汇总轮共享新增）；测试仅改 G1 范围文件。

## 7. 构建与验证（本机 g++ 13.3.0 / clang++ 18.1.3，串行 `-j2`）

```bash
P=/home/honor/桌面/tmp/cxx14-115-probes/bitset
# 1) 异常规范探针（基线红 58 项 → 修复后 0 项；C++14 档 CXX14_DETAIL_NOEXCEPT = noexcept）
g++ -std=c++14 -O2 -DUSE_STD -o $P/probe_std $P/probe_noexcept.cpp && $P/probe_std > $P/base_std.out
g++ -std=c++14 -O2 -I $P/base_include -I include -o $P/probe_cxx14_base $P/probe_noexcept.cpp && $P/probe_cxx14_base > $P/base_cxx14.out
diff $P/base_std.out $P/base_cxx14.out | grep -c '^[<>]'   # 基线：58
g++ -std=c++14 -O2 -I include -o $P/probe_cxx14_fix $P/probe_noexcept.cpp && $P/probe_cxx14_fix > $P/fix_cxx14.out
diff $P/base_std.out $P/fix_cxx14.out                   # 仅 ns= 行（0 差异）

# 2) G1 严格档 + 构建/ctest（见 atomic.md §7 同轮记录）
bash /home/honor/桌面/tmp/cxx14-iron-probes/g1/g1_strict_all.sh   # g++ 0 fail、clang++ 0 fail
ctest --test-dir /home/honor/桌面/tmp/cxx14-iron-builds/g1-gcc \
      -R "^cxx14_test_(unit_bitset_|cxx14_bitset_)" -j2          # bitset 13 项：11 unit + 2 cxx14
# → G1 41/41 PASS（gcc 与 clang 各一轮），build rc=0、0 warning
```

| 结果 | 值 |
|---|---|
| 探针 | 基线 58 不一致 → 修复后 **0**（76/76 与 std 一致） |
| ctest（bitset 范围） | **13/13 PASS**（11 既有 unit + C++14 `a_review` + 新增 C++14 `noexcept`）；G1 合计 **41/41 PASS**（两编译器） |
| 新测试用例 | C++14：`noexcept` 5 TEST/73 EXPECT/81 static_assert；`a_review` 3 TEST/40 EXPECT；C++98 unit：`throw_contract` 6 TEST/82 EXPECT |
| 严格档 | g++/clang++ × c++98/c++14 头文件与全部 G1 测试 `-pedantic-errors -Wall -Wextra -Werror` 0 告警；45 文件 0 fail |
| 全量 327 | 按任务要求**未跑**；只做本模块相关构建/探针 |
| 闸门 | `test_purity.py` G1 范围 0 违规；`check_test_includes.py` PASS；`check_license_headers.py` bad=0 |

## 8. 后续交接 / 风险

1. 本轮为**纯异常规范补齐**（新增不抛规范），不改变正常路径行为；唯一可观察行为变化是 P2-2：`bitset<0>()[0]` 从抛 `out_of_range` 变为与 GCC 一致地 terminate（前置条件违反/UB，无测试/公开契约依赖）。若后续版本认为需要保留抛出，可回退私有 `reference` 构造的不抛规范（但会与 GCC 6.4:809-811 / GCC 13:865 真值不一致并计入漂移）。
2. `_Base_bitset<0>::_M_getword` 漂移保持；`_Unchecked_*` 在 `bitset<0>` 越界调用 terminate（与 GCC 同）。
3. `tests/negative/bitset/` 3 项访问控制/隐式转换负向未改（接口/访问控制未变）；由负向门禁统一复跑。
4. API 文档同步（P2-4）与 `reference` 显式 default（P2-3）留待文档轮/后续版本；`CXX14_DETAIL_NOEXCEPT` 让 MSVC 与 GCC/Clang 在使用 `noexcept` 语义时同源（`noexcept_spec.hpp`），不再依赖 MSVC 对 C++98 `throw()` 的弱终止语义。
5. 跨平台矩阵：C++14 标准模式测试在支持 C++14 的所有平台注册并由同一源码/断言执行（MSVC/AppleClang 等由总验证轮矩阵覆盖）；C++98 单测为纯 C++98，无平台分支。
