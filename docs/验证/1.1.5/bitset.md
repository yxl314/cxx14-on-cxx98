# bitset 模块 · 1.1.5 属性审计报告（noexcept / throw / 异常规范）

| 项 | 值 |
|---|---|
| 版本 / 主题 | cxx14 1.1.5 · noexcept / throw / 异常规范 |
| worktree / 分支 / 基线 | `/home/honor/桌面/tmp/cxx14-115-worktrees/bitset` · `ver115/bitset` @ `84acc17ae` |
| 审计对象 | `include/cxx14/bitset/bitset.hpp`（1488 行，审计前 **0 处** `throw()`/`noexcept`） |
| 参考面 | `third_party/gcc-6.4/include/c++/6/bitset`（GCC 6.4）+ host `std`（GCC 13.3.0 `/usr/include/c++/13/bitset`）双列对拍 |
| 本机 | g++ 13.3.0（Ubuntu 13.3.0-6ubuntu2~24.04.2）、clang++ 18.1.3 |
| 探针 / 构建 | `/home/honor/桌面/tmp/cxx14-115-probes/bitset/` · `/home/honor/桌面/tmp/cxx14-115-builds/bitset` |
| 结论 | **P0 = 4 项（39 声明，已修复）**；P1/B = 0；P2 = 4（登记/说明）；基线 58 处 `noexcept` 不一致 → 修复后 **0** |

## 1. 审计口径与范围边界

- 依据 `docs/1.1.5计划书.md`：P0 = 标准/GCC 6.4 为**无条件 noexcept** 而 cxx14 缺失（退化），或可抛面被误标；P1/B = C++98 载体近似与条件 noexcept 无法表达；P2 = 真值对齐/测试/文档。参考选择沿用 1.1.4 口径：以 C++14 标准 + GCC 6.4 为准；GCC 6.4 与 GCC 13 不一致处登记漂移、不按 GCC 13 翻转。
- 范围：`bitset` 全部公开 API 的异常规范（构造/赋值/位运算/移位/查询比较/转换/流/`reference` 代理/SGI 扩展/hash）及承载它们的内部助手（`_Base_bitset`、`_Sanitize`、`_Sanitize_val`、`detail::bitset` 位置检查）。
- 边界：`detail::uint64_t`（platform）、`container::_Hash_impl`（container）、`detail::bitset::__throw_*`（error）不动；与 C++98 词汇政策一致，无条件 noexcept 以 C++98 兼容的 `throw()` 落回（C++14 档 `throw()` ≡ `noexcept(true)`），不引入 `noexcept` 关键字或语言模式分支。
- bitset 中**不存在**条件 noexcept（GCC 6.4/13 全为无条件），故无「条件 noexcept 被写成无条件 throw()」类问题；改动全部是**新增** `throw()`（真值对齐），无删除、无放宽。

## 2. 对拍结果

### 2.1 探针矩阵（`-std=c++14`，`probe_noexcept.cpp`，77 行输出）

| 阶段 | 结果 |
|---|---|
| 基线（`include/cxx14/bitset/bitset.hpp` 原样 + `-I $W/include`） | 76 项取值中 **58 项不一致**（std/GCC 6.4 真值=1，cxx14=0）；另 `ns=` 行 |
| 修复后 | 76 项 **全部一致**（`diff base_std.out fix_cxx14.out` 仅剩 `ns=` 行） |

- 探针按 `noexcept(expr)` 直接求值；对默认构造、`uint64` 构造（`0ULL`/`0UL`/`0`）、`&=`/`|=`/`^=`/`<<=`/`>>=`、`set()`/`reset()`/`flip()`、`operator~`、`count`/`size`/`all`/`any`/`none`/`==`/`!=`、成员 `<<(size_t)`/`>>(size_t)`、`_Find_first`/`_Find_next`、`_Unchecked_*` 5 个、`hash<bitset<8>>`/`hash<bitset<0>>`、自由 `&`/`|`/`^`、`reference` 的 `=(bool)`/`=(const reference&)`/`~`/`bool`/`flip` 逐项与 `std::bitset` 对拍；`bitset<0>` 特化单列重复验证同一声明（故 58 行差额 < 声明数重复计）。
- 一致项（无需修）：拷贝/移动构造与赋值、`string`/`char*` 构造、`set/reset/flip(pos)`、`test`、`operator[]` 两版、`to_ulong`/`to_ullong`/`to_string`、流 `>>`/`<<`、`~reference`（C++14 隐式 noexcept），均保持 potentially-throwing / 原有真值。
- 编译期红→绿（C++14 档代表 3 条）：基线头下 `static_assert(noexcept(cxx14::bitset<8>()))`、`noexcept(declval<B8&>() &= declval<const B8&>())`、`noexcept(declval<const B8&>().count())` 均 `static assertion failed`（exit=1）；修复后同 3 条 exit=0。新增 C++14 测试的 83 条 `static_assert`（68 正 + 15 负）即此红→绿的固化。

### 2.2 参考真值 vs 1.1.4 现状 vs 1.1.5 处置（GCC 6.4 行号 / GCC 13 行号）

| API 组 | 参考（GCC 6.4；GCC 13） | 1.1.4 现状 | 1.1.5 处置 |
|---|---|---|---|
| `bitset()` / `bitset(uint64)` | 861 / 866（`_GLIBCXX_NOEXCEPT`）；929 | 无规范 | **P0-1** `throw()` |
| `&= |= ^= <<= >>=` | 964 / 971 / 978 / 993 / 1006；1041/1049/1057/1073/1087 | 无规范 | **P0-1** `throw()` |
| `set()` / `reset()` / `flip()` / `operator~()` | 1067 / 1091 / 1115 / 1136；1153/1179/1205/1228 | 无规范 | **P0-1** `throw()` |
| `count` / `size` / `==` / `!=` / `all` / `any` / `none` | 1287 / 1292 / 1298 / 1302 / 1326 / 1334 / 1342；1362/1367/1374/1380/1407/1416/1425 | 无规范 | **P0-1** `throw()` |
| 成员 `<<(size_t)` / `>>(size_t)` | 1348 / 1352；1432/1437 | 无规范 | **P0-1** `throw()` |
| 自由 `&` / `|` / `^` | 1425 / 1434 / 1443；1553/1563/1573 | 无规范 | **P0-1** `throw()` |
| `_Find_first` / `_Find_next` | 1363 / 1374；1449/1461 | 无规范 | **P0-2** `throw()` |
| `_Unchecked_set(pos)` / `(pos,val)` / `_Unchecked_reset` / `_Unchecked_flip` / `_Unchecked_test` | 1026 / 1033 / 1043 / 1050 / 1057；1108/1116/1127/1135/1142 | 无规范 | **P0-2** `throw()` |
| `~reference` / `=(bool)` / `=(const reference&)` / `operator~` / `operator bool` / `flip` | 815 / 约 820 / 约 830 / 842 / 846 / 851；878/884/896/908/913/919 | 无规范（析构 C++14 隐式 noexcept） | **P0-3** `throw()`；拷贝构造保持隐式（GCC 13:872 `= default`，`is_nothrow_copy_constructible` 已为 1） |
| `hash<bitset<N>>::operator()` / `hash<bitset<0>>::operator()` | 1561-1568 / 1573 | 无规范 | **P0-4** `throw()` |
| 私有 `reference(bitset&, size_t)` | 约 809-811（`_GLIBCXX_NOEXCEPT`）；865 | 无规范、1.1.3 已 private | **P0-3** `throw()`（私有，仅真值对齐；见 P2-2） |
| `set/reset/flip(pos)`、`test`、`operator[]`、`to_ulong`/`to_ullong`/`to_string`、`string`/`char*` 构造、流 `>>`/`<<` | 均**无** noexcept（GCC 6.4 与 GCC 13 一致） | 无规范 | 保持可抛（负向锁定，未改） |
| `bitset(unsigned long)` C++98 分支 / `bitset(0UL)`/`bitset(0)` | C++14 档 GCC 仅 `unsigned long long` 构造（866）；`0UL`/`0` 经 ULL 转换 | 形参 `detail::uint64_t`（LP64=`unsigned long`） | 标 `throw()` 后 `noexcept(bitset(0UL/0))` = 1 = std（无漂移） |
| `_Base_bitset<_Nw>/<1>` 非抛助手、`_Sanitize`、`_Sanitize_val`、`__shift_position::_S_in_range` | GCC 6.4 均 `_GLIBCXX_NOEXCEPT`（78/82/…/188/199/208/377/382/465/470/474/523/527/612/616/620 等） | 无规范 | **随 P0 真值对齐**（87 声明 `throw()`，不改行为） |
| `_Base_bitset<0>::_M_getword(size_t)`（非 const，抛 `out_of_range`） | GCC 6.4:557-560、GCC 13:578-581 标 `_GLIBCXX_NOEXCEPT` 但体内 `__throw_out_of_range` | 无规范、正常抛出 | **不标**（保持可抛）；登记漂移，见 §4 |

### 2.3 参考漂移（GCC 6.4 ↔ GCC 13）

bitset 异常规范在两版 GCC 间**逐项一致**（含 `_Base_bitset<0>::_M_getword` 均 noexcept、两版均无 `swap`）。唯一刻意不跟随项见 §4-P2-1。

## 3. P0（已修复，`include/cxx14/bitset/bitset.hpp`，+128/−127 行，共 126 个 `throw()`）

- **P0-1 bitset 无条件 noexcept 面（23 公开声明）**：`bitset()`、`bitset(uint64)`、`&= |= ^= <<= >>=`、`set() reset() flip() operator~()`、`count size == != all any none`、成员 `<<(size_t)/>>(size_t)`、自由 `& | ^`。基线全部 `noexcept(expr)=false`（std=1）→ 现全部 true。内部同源助手（`_Base_bitset<_Nw>/<1>` 非抛成员、`_Sanitize`、`_Sanitize_val`、`_S_in_range`）同标 `throw()`。
- **P0-2 SGI 扩展面（7 公开声明）**：`_Find_first`、`_Find_next`、`_Unchecked_set(pos)`、`_Unchecked_set(pos,val)`、`_Unchecked_reset`、`_Unchecked_flip`、`_Unchecked_test`（GCC 6.4 1026-1057/1363/1374 为 public `_GLIBCXX_NOEXCEPT`）→ `throw()`。
- **P0-3 reference 代理面（7 声明：5 公开 + 私有构造 + 析构）**：`~reference()`、`=(bool)`、`=(const reference&)`、`operator~()`、`operator bool()`、`flip()`、私有 `reference(bitset&,size_t)` → `throw()`。C++14 档 `~reference` 原本已隐式 noexcept，补 `throw()` 统一两档；`bitset<0>` 越界 `operator[]` 行为变化见 P2-2。
- **P0-4 hash 面（2 声明）**：`hash<bitset<N>>::operator()`、`hash<bitset<0>>::operator()`（GCC 6.4:1561-1568/1573 `_GLIBCXX_NOEXCEPT`）→ `throw()`。
- 合计：**39 声明**（38 公开/可观察 + 1 私有）+ 87 内部助手声明 = 126 处 `throw()`；无一处删除既有规范、无行为代码改动（除 P2-2 所述前置条件违反路径因真值对齐而与 GCC 一致地 terminate）。`_Base_bitset<0>::_M_getword(size_t)`、general `_M_do_to_ulong/_M_do_to_ullong`、`__check_position::_S_check` 及全部可抛公开面**不标**。

## 4. P1 / B 登记、参考漂移与跨模块发现

- **P1 / B：0 项**。bitset 参考面无条件 noexcept，C++98 档 `throw()` 可 1:1 表达，无载体近似；无需 B 登记；C++98 档单一口径下 `noexcept(expr)` 不可观察的验证缺口由 C++14 测试补足（属测试面，非 B 语义差）。
- **参考漂移（登记，不修）**：
  - `_Base_bitset<0>::_M_getword(size_t)` 非 const：GCC 6.4:557-560 / GCC 13:578-581 标 `_GLIBCXX_NOEXCEPT` 却在体内 `__throw_out_of_range`（实际 terminate）；cxx14 保留可抛（不加 `throw()`），使 `bitset<0>` 的公开按位置 API（`set/reset/flip/test`，经 `_S_check` 先抛）与 `to_ulong/to_ullong` 语义清晰。影响仅限 cxx14 内部名 `noexcept(_Base_bitset<0>()._M_getword(0))`=false vs GCC=true；标准不要求。`_Unchecked_set` 等若在 `bitset<0>` 上调用越界，因已标 `throw()` 与 GCC 一致地 terminate（前置条件违反）。
- **跨模块发现：0 项新增**。bitset 仅使用 `container::_Hash_impl`（纯 FNV 字节哈希，不抛）、`detail::uint64_t`（platform 类型别名）、`detail::bitset::__throw_*`（error 抛出点）；无需改平台层/其它模块。与 1.1.5 `move`/`smart_ptr` 审计无交集（bitset 无 `swap`、无 `cxx14::move` 调用）。

## 5. P2（已做 / 建议）

- **P2-1（登记，已做）**：`_Base_bitset<0>::_M_getword(size_t)` 漂移说明（见 §4）；建议 1.1.6+ 若统一内部异常规范再评估，不随 GCC 改为 noexcept+throw 体内抛出。
- **P2-2（行为说明，已做）**：`bitset<0>()[0]` 在 1.1.4 会抛 `std::out_of_range`（经私有 `reference` 构造内 `_M_getword`）；1.1.5 起私有 `reference(bitset&, size_t)` 标 `throw()`，越界（前置条件违反，`pos >= N`）与 GCC 6.4/13 一致地 terminate；公开按位置 API（`set/reset/flip/test`）仍抛 `out_of_range`（经 `_S_check` 先检查）。本模块现有单元测试未依赖 `bitset<0>()[0]` 抛出；新增测试未覆盖该 UB 形态。
- **P2-3（建议，未做）**：`reference` 隐式拷贝构造在 C++14 档仍可能触发 `-Wdeprecated-copy`（1.1.4 P2-1 遗留）；C++98 无法写 `= default`，且显式「拷贝构造 + 拷贝赋值」会改变 C++14 隐式移动语义的真值；本轮仅补 `throw()`，`is_nothrow_copy_constructible` 已 = std。建议后续若允许标准分支再显式 default。
- **P2-4（建议，写范围外）**：`docs/API分析/api-surface/target/bitset.md` 若含异常规范列，需在文档轮同步；负向测试（`tests/negative/bitset/` 3 项）本轮未改访问控制、未重跑，1.1.4 已过。

## 6. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/bitset/bitset.hpp` | P0 修复 | 126 处 `throw()`（39 声明 + 87 内部助手）；头部注释补「无条件 noexcept → throw() 保留」 |
| `tests/cxx14/bitset/bitset_cxx14_noexcept_test.cpp` | 新增（372 行） | C++14 对拍：83 条 `static_assert`（68 正 + 15 负，含 std 对拍）+ 5 个 TEST（正向语义/代理/SGI+hash/异常传播/零宽跨字）；经公开聚合头，不依赖 `_Base_bitset` 内部名 |
| `tests/unit/bitset/bitset_throw_contract_test.cpp` | 新增（224 行） | C++98 运行期回归：6 个 TEST（noexcept 面正常路径不 terminate、代理、SGI 扩展、按位置/字符串/指针/整型溢出仍抛） |
| `tests/unit/bitset/*`（11 个测试 + 2 个支持头）、`tests/cxx14/bitset/*`（2 TU） | 修改 | 铁面整改：删宏/旧 support/detail 引用/闸门/`#if`，std 对拍迁 cxx14 或本库侧直接断言；见 §9 |
| `docs/验证/1.1.5/bitset.md` | 新增 | 本报告 |

未改 `tests/CMakeLists.txt`（GLOB 自动注册）；未改版本/伞头/CHANGELOG/平台层；只提 `ver115/bitset` 本模块范围。

## 7. 构建与验证（本机 g++ 13.3.0 / clang++ 18.1.3，串行 `-j2`）

```bash
W=/home/honor/桌面/tmp/cxx14-115-worktrees/bitset
P=/home/honor/桌面/tmp/cxx14-115-probes/bitset
B=/home/honor/桌面/tmp/cxx14-115-builds/bitset

# 1) 异常规范探针（基线红 58 项 → 修复后 0 项）
g++ -std=c++14 -O2 -DUSE_STD -o $P/probe_std $P/probe_noexcept.cpp && $P/probe_std > $P/base_std.out
g++ -std=c++14 -O2 -I $P/base_include -I $W/include -o $P/probe_cxx14_base $P/probe_noexcept.cpp && $P/probe_cxx14_base > $P/base_cxx14.out
diff $P/base_std.out $P/base_cxx14.out | grep -c '^[<>]'   # 基线：58
g++ -std=c++14 -O2 -I $W/include -o $P/probe_cxx14_fix $P/probe_noexcept.cpp && $P/probe_cxx14_fix > $P/fix_cxx14.out
diff $P/base_std.out $P/fix_cxx14.out                   # 仅 ns= 行

# 2) 严格档语法检查（头文件，两标准 × 两编译器）
g++     -std=c++98 -Wall -Wextra -Werror -pedantic-errors -Iinclude -fsyntax-only include/cxx14/bitset/bitset.hpp  # OK
g++     -std=c++14 -Wall -Wextra -Werror -pedantic-errors -Iinclude -fsyntax-only include/cxx14/bitset/bitset.hpp  # OK
clang++ -std=c++98 -Wall -Wextra -Werror -pedantic-errors -Iinclude -fsyntax-only include/cxx14/bitset/bitset.hpp  # OK
clang++ -std=c++14 -Wall -Wextra -Werror -pedantic-errors -Iinclude -fsyntax-only include/cxx14/bitset/bitset.hpp  # OK

# 3) 配置 + 仅 bitset 相关目标（-j2）
cmake -S $W -B $B -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCXX14_ENABLE_CXX14_TESTS=AUTO   # OK；C++14 标准模式 14 TU
ninja -C $B -j2 <13 个 bitset 测试目标>                                              # 32 步全绿
ctest --test-dir $B -j2 -R bitset --output-on-failure                                # 13/13 PASS
```

| 结果 | 值 |
|---|---|
| 探针 | 基线 58 不一致 → 修复后 **0**（76/76 与 std 一致） |
| ctest `-R bitset` | **13/13 PASS**（11 既有 unit + C++14 `a_review` + 新增 C++14 `noexcept`；其中 C++14 档 2 项） |
| 新测试用例 | C++14：5 TEST / 83 static_assert（68 正 + 15 负）；C++98 unit：6 TEST |
| 严格档 | g++/clang++ × c++98/c++14 头文件 `-Wall -Wextra -Werror -pedantic-errors` 全 OK；测试目标带项目严格旗标编译全绿 |
| 全量 327 | 按任务要求**未跑**；只做本模块相关构建/探针 |
| 铁面整改 | 严格档 45 文件 0 fail；G1 41 目标 gcc/clang ctest 41/41；purity G1 0 违规（见 §9） |

## 8. 后续交接 / 风险

1. 本轮为**纯异常规范补齐**（新增 `throw()`），不改变正常路径行为；唯一可观察行为变化是 P2-2：`bitset<0>()[0]` 从抛 `out_of_range` 变为与 GCC 一致地 terminate（前置条件违反/UB，无测试/公开契约依赖）。若 1.1.6 认为需要保留抛出，可回退私有 `reference` 构造的 `throw()`（但会与 GCC 6.4:809-811 / GCC 13:865 真值不一致并计入漂移）。
2. `_Base_bitset<0>::_M_getword` 漂移保持；`_Unchecked_*` 在 `bitset<0>` 越界调用 terminate（与 GCC 同）。
3. 未新增负向编译失败用例（访问控制/接口未变）；既有 `tests/negative/bitset/` 3 项未重跑，建议模块门禁全量时确认。
4. API 文档同步（P2-4）与 `reference` 显式 default（P2-3）留待文档轮/后续版本。

> **五机汇总轮补充（2026-12-19，MSVC）**：`tests/cxx14/bitset/bitset_cxx14_noexcept_test.cpp` 原对 `to_ulong`/`operator[]` 做 std 对拍（断言与 std 同为非 noexcept）。MSVC STL 对这两个成员标 `noexcept`（libstdc++/libc++ 未标），win11 MSVC x64/x86 报 C2338；已移除该两项 std 对拍，保留本库侧 `static_assert(!noexcept(...))`（L175–179）与 `set`/`test` 的 std 对拍。属宿主 std 漂移，bitset 库实现无需改动。

## 9. 铁面测试整改（1.1.5，task-63）

> 本节是铁面测试规范整改后的**最终测试面口径**；前文测试数量/旧 helper/闸门相关表述以本节为准。

- **规则与边界**：同 G1 统一口径（公开头、直接断言、无 `#if`/平台/分支、无 `tests/support` 旧 helper、无 `cxx14::detail`、std 对拍只在 `tests/cxx14/bitset/`、不弱化断言、库缺陷只报不改 `include/`）。
- **迁移/删除/新增计数（bitset 范围）**：
  - 删除：`CXX14_EXPECT_TRAIT_*` 15 处、`cxx14::detail::` 引用 3 处、旧 `tests/support` include 3 处、非 guard `#if` 2 处（HEAD → 现 0）。
  - C++98 单元 11 个测试 + 2 个支持头重构：`std::string`/`std::wstring`/`std::size_t` 等 oracle/宿主类型改为 `bstest::string`/`wstring`/`text`/`wtext`/`u64_t`/`mk64`/`cxx14::size_t` 等测试数据（`tests/unit/bitset/support_bitset_types.hpp` 提供）；`std::` 仅保留输入数据/异常类型（`std::invalid_argument` 等，purity 白名单）；`std::bitset` 对拍集中到 cxx14 TU；`std::min`/`std::max` 等改用本库侧/直接表达式。
  - 自赋值/别名测试（`special_members` 等）改为经 `bstest` 别名/临时对象写法，避免 `-Wself-assign-overloaded` 且不改语义；`conv_move_test` 浮点→整型探测改用变量（避免 `-Wliteral-conversion`）；`throw_contract_test` 补直接 EXPECT 探针；支持头 guard 改 `CXX14_TESTS_*`、`support_bitset_types.hpp` 的 `ino64_t` 改 `cxx14::uint64_t`。
  - cxx14 TU：`bitset_cxx14_a_review_test.cpp`（197 行；3 TEST/40 EXPECT）：补运行期 `EXPECT_EQ`（含 `count()` 对拍等），删旧 support 依赖/宏；`bitset_cxx14_noexcept_test.cpp`（369 行；5 TEST/73 EXPECT/81 static_assert）：删 `CXX14_TEST_*`/`detail` 引用，全部直接 `static_assert`；`to_ulong`/`operator[]` 不做 std 对拍（宿主 std 漂移，见文末 MSVC 注），由本库侧 `static_assert(!noexcept(...))`（L175–179）独立锁定；`set`/`test` 仍与 std 对拍。
  - 断言计数（改动文件，HEAD→NOW）：EXPECT 1001→1017、static_assert 81→81、TEST 109→109（15 个 bitset 范围文件）。
- **验证**：同 G1：严格档 45 文件 g++/clang++ 0 fail；G1 41 目标两编译器 build_rc=0、ctest **41/41 PASS**（bitset 13 项）；purity G1 0 违规。
- **风险/剩余**：`_Base_bitset<0>::_M_getword` 参考漂移（§4）与 P2-2 行为说明保持；旧机/CMake/README/负向/契约不在 G1 写范围；`tests/support` 旧 helper 由 gate owner 删除。
