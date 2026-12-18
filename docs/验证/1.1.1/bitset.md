# 1.1.1 bitset：const-volatile-mutable 属性审计与验证

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.1 第一轮（属性族：const-volatile-mutable） |
| 模块 | bitset（公开头 1 个：`include/cxx14/bitset/bitset.hpp`，1474 行） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-111-worktrees/bitset` / `ver111/bitset`（基于 1.1.0 `11c465f3` 新建独立 worktree，未复用其它模块分支） |
| 对照参考 | vendored GCC 6.4 `third_party/gcc-6.4/include/c++/6/bitset`（C++14 实现）；本机 `std::bitset`（-std=c++14）作为 C++14 语义对拍基准 |
| 审计维度 | const 成员 / const 对象 API / const reference 代理 / const 重载对 / const 传播；volatile、mutable；explicit/隐式转换、默认特殊成员、noexcept/constexpr、访问控制 |
| 结论 | **P0 = 0**（const 家族与 GCC 6.4 逐项一致：const 对象全 API 可用、const reference 代理可读不可写、operator[] const 重载正确、const/volatile 否定形态与 std 相同）；P1 = 2 项（noexcept / constexpr，C++98 不可精确表达，登记不改）；P2 = 3 项（const 专项测试缺口→本轮补；reference 默认构造诊断差异；B 类 uint64 载体复核不变） |
| 测试 | 新增 `tests/unit/bitset/const_test.cpp`（12 TEST，纯 C++98、黑盒、GLOB 自动注册） |
| 源码改动 | **无**（const 族未发现 P0；不做与 C++14 语义无对应关系的伪修复） |
| 结果 | bitset 单元 8/8 PASS（含新增 const_test）；全量 ctest **248/248 PASS**；属性探针 25/25 PASS；负向 3/3 PASS；测试纯净度 R1–R8 PASS；契约对账 5/5 PASS；include 粒度 PASS；license bad=0 |

## 1. 审计口径

- **P0**：C++14 合法用法在 cxx14 不可用（**const 对象 / const API 不可用一律 P0**）、可编译但 const 传播/语义错误、const 重载缺失、非 const 误暴露、volatile/const volatile 合法用法缺失、safe-bool/隐式转换越权、`=delete` 失效、move-only 变为可拷贝。
- **P1**：C++14 属性（noexcept / constexpr / throw()）在 C++98 不可精确表达或影响面受限 → 登记不改。
- **P2**：B 类载体边界、诊断差异、测试/契约缺口。
- **A / B / N/A**：A = 与 C++14/GCC 6.4 一致；B = 已登记 C++98 近似；N/A = C++14 bitset 公开面本无该属性。

对照方法（双轨）：

1. **声明级对拍**：从 cxx14 `bitset` 与 GCC 6.4 `bitset` 的类体内提取成员函数名 + 参数 + `const` 限定，逐项比较；公共成员 **无 const 限定差异**（差异仅 cxx14 的定制内部助手 `_M_check` 等，以及 GCC 的内部 `__N`/`__builtin_expect`）；
2. **行为级对拍**：同一 `bitset_const_matrix.cpp` 探针三档编译运行（cxx14/C++98、cxx14/C++14、std/C++14），逐行 diff；
3. **否定形态**：const 对象写、const 代理写、volatile bitset 调用 —— cxx14 与 std/C++14 **同档拒绝**，证明未多提供；
4. **实现内自洽**：`grep` 确认 cxx14 bitset 头无 `const_cast`、无 `mutable`/`volatile` 成员（C++14 std 也没有），不存在「const 成员内偷偷改对象」的风险。

探针与日志（只读审计资产，桌面 tmp、不入库）：
`/home/wpx/桌面/tmp/cxx14-111-probes/bitset/`（`bitset_const_matrix.cpp`、`neg/n01..n10*.cpp`、`run_probes.sh`、`logs/`）。

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | 未发现「C++14 要求 const 可用而 cxx14 不可用」或「const 重载缺失 / const 传播错误 / 非 const 误暴露 / volatile 缺失」类问题；§3/§4/§5 全部为 A |
| P1 | 2 | ① 全部成员缺 `noexcept`（GCC 6.4 参考 `_GLIBCXX_NOEXCEPT` 共 123 处）；② 构造/`operator[]`/`size` 等缺 `constexpr`（GCC 6.4 `_GLIBCXX_CONSTEXPR`）—— C++98 不可表达，按全库约定登记不改（§7） |
| P2 | 3 | ① const/volatile/mutable 专项测试缺口（本轮补 12 TEST）；② `reference` 默认构造在 C++14 为 `= delete`，cxx14 为 private 未定义（诊断差异，已有负向用例锁定）；③ B 类 `detail::uint64_t` 载体（#3/#29）复核不变（§7） |
| B 边界（保持） | 2 行 | `bitset(unsigned long long)` 构造 #3、`to_ullong()` #29 的公开载体为 `detail::uint64_t`（C++98 无 `long long` 词法）——与 const 轮无关，未改 |
| 头内无 mutable/volatile | — | `grep volatile\|mutable include/cxx14/bitset/bitset.hpp` = 0；GCC 6.4 `bitset` 同为 0 → C++14 bitset 公开面不含 volatile/mutable 成员，属 N/A |

## 3. const 对象 API 矩阵（P0 专项）

> 等级：**A** = 与 C++14/GCC 6.4 一致；**P1** = 属性族登记；**B** = 既有登记边界；**N/A** = C++14 无该属性。
> 测试列：`ConstTest` = 新增 `tests/unit/bitset/const_test.cpp` 用例；`矩阵` = `bitset_const_matrix.cpp` 三档对拍项。

| # | 接口 | C++14（GCC 6.4 参考） | cxx14 1.1.0 现状 | 等级 | 证据 |
|---|---|---|---|---|---|
| 1 | `size() const` | `constexpr size_t size() const noexcept` | `size_t size() const`（N=0/1/8/33/63/64/65/100/128 全档） | A（constexpr/noexcept 见 P1） | `ConstTest.ConstObjectObservers`；矩阵 N 扫描 |
| 2 | `count() const` | `size_t count() const noexcept` | `size_t count() const`；N=0 → 0 | A | 同上 |
| 3 | `all() const` | `bool all() const noexcept`（DR 693） | `bool all() const`；N=0 vacuous true | A | 同上 |
| 4 | `any() const` | `bool any() const noexcept` | `bool any() const`；N=0 false | A | 同上 |
| 5 | `none() const` | `bool none() const noexcept` | `bool none() const`；N=0 true | A | 同上 |
| 6 | `test(pos) const` | `bool test(size_t) const`（越界抛 out_of_range） | 一致；const 对象越界抛 out_of_range | A | `ConstTest.ConstObjectExceptions` |
| 7 | `operator[](pos) const` | `constexpr bool operator[](size_t) const`（返回 **bool**，非代理） | `bool operator[](size_t) const`；字边界 31/32/63/64/99 与 `test()` 同值 | A | `ConstTest.ConstSubscriptReturnsBool`、`ConstOverloadSelection` |
| 8 | `to_ulong() const` | `unsigned long to_ulong() const`（溢出抛 overflow_error） | 一致；N=128 高位 → overflow_error | A | `ConstTest.ConstObjectConversions/Exceptions` |
| 9 | `to_ullong() const` | `unsigned long long to_ullong() const` | `detail::uint64_t to_ullong() const`（B 载体 #29，语义 64 位）；溢出一致 | A（B 载体） | 同上 |
| 10 | `to_string<CharT,Traits,Alloc>() const` 等 7 个重载族 | `const`，长度 N、高位在前、N=0 空串 | 一致；默认/自定义 0-1 字符 + `char`/`wchar_t` 实例化 | A | `ConstTest.ConstObjectConversions` |
| 11 | `operator~() const` | `bitset operator~() const noexcept` | `bitset operator~() const`；N=0/1/8/65/128 | A | `ConstTest.ConstObjectBitwiseOperators`；矩阵 |
| 12 | `operator<<(size_t) const` / `operator>>(size_t) const` | `const` 成员，返回新值、不改原对象 | 一致 | A | 同上 |
| 13 | `operator==(const bitset&) const` / `!=` | `const`（GCC `_GLIBCXX_NOEXCEPT`） | 一致；const 对象与 const 引用均可比较 | A | 同上 |
| 14 | 非成员 `operator&/|/^` | `const bitset&` 形参，返回新值 | 一致（const 引用实参可用） | A | 同上；矩阵 |
| 15 | `operator<<(ostream&, const bitset&)` | const 形参 | 一致；`ostringstream << const bitset` 输出 == `to_string()`；N=0 空串 | A | `ConstTest.ConstObjectStreamOutput` |
| 16 | `hash<bitset<N>>::operator()` | `const`；相等对象同值；`bitset<0>` 恒 0 | 一致；const hash 对象 + const bitset 参数可用 | A | `ConstTest.ConstObjectCopyAndHash` |
| 17 | 拷贝构造 / 拷贝赋值（const 源） | 隐式 `bitset(const bitset&)` / `operator=(const bitset&)` | 一致：从 const 源拷贝构造/赋值可用 | A | 同上 |
| 18 | const string / const char* / const char[N] 源构造 | 字符串/字符数组构造函数（explicit）接受 const 输入；pos 越界 out_of_range、非法字符 invalid_argument | 一致（含从 `const std::string`、`const char*` 构造的异常形态） | A | `ConstTest.ConstStringConstruction`、`ConstObjectExceptions` |
| 19 | SGI 扩展 `_Find_first() const` / `_Find_next(size_t) const` | libstdc++ 扩展，`const` | 一致；N=0 返回 0，N=100 跨字查找 | A（B 扩展 #53/#54） | `ConstTest.ConstZeroWidthAndFindExtensions` |
| 20 | N=0 空集的 const 全 API | 空串/0 值/vacuous all | 一致 | A | `ConstTest.ConstZeroWidthAndFindExtensions`；矩阵 `[const N=0]` |

矩阵输出（三档逐行一致，节选）：

```text
[bitset N=0]   size=0   count=0 any=0 none=1 all=1   and=0 or=0 xor=0     find_first=0 find_next1=0
[bitset N=8]   size=8   count=0 any=0 none=1 all=0   and=0 or=8 xor=8     find_first=1 find_next1=2
[bitset N=100] size=100 count=0 any=0 none=1 all=0   and=0 or=100 xor=100 find_first=1 find_next1=2
[bitset N=128] size=128 count=0 any=0 none=1 all=0   and=0 or=128 xor=128 find_first=1 find_next1=2
[const reference proxy] proxy bool=1 ~=0; const [] = 0110
[const exceptions] test 越界 / 数值溢出 / 字符串异常形态与 std 一致（本档无崩溃、无输出差异）
[const N=0] size=0 count=0 all=1 any=0 none=1 ... find_first=0 find_next=0
```

> 注：上表打印的是 `zero`（全零对象）的观察者值，`from_value` 的计数/转换在断言中比较；三档输出逐行一致由 `run_probes.sh` diff 证明。

## 4. const reference 代理矩阵（P0 专项）

| # | 场景 | C++14（GCC 6.4 `bitset::reference`） | cxx14 现状 | 等级 | 证据 |
|---|---|---|---|---|---|
| 21 | `const reference` 从非 const bitset 下标取得 | 代理可拷贝构造为 const 对象；`operator bool() const` 只读 | 一致 | A | `ConstTest.ConstReferenceProxyReads` |
| 22 | `const reference` → bool、`operator~() const` | `bool operator~() const` / `operator bool() const` | 一致 | A | 同上 |
| 23 | `reference r = b[i]` 从 const 代理**赋值** | `reference& operator=(const reference&)`：拷贝位值（不共享、不重绑定） | 一致；源位 reset 后目标保持 | A | `ConstTest.ConstReferenceAssignCopiesValue` |
| 24 | 非 const 代理写：`b[i] = bool`、`b[i].flip()` | 写穿原 bitset；返回代理支持链式 | 一致（既有 #16/#20 测试 + 本轮 const 视角复核） | A | `ConstTest.ConstOverloadSelection`；既有 `ReferenceAssignBoolChains/ReferenceFlipReturnsProxy` |
| 25 | const 代理写 / const 代理 `flip()` | 拒绝（赋值/flip 均非 const） | **同档拒绝** | A（否定形态） | 探针 `neg/n05`、`neg/n06`（cxx14 与 std 均编译失败） |
| 26 | `reference` 默认构造 | C++14 声明为 deleted（GCC 实现为 private 未定义） | private 未定义；`reference()` 不可调用 | A（P2 诊断差异） | 既有负向 `neg_bitset_reference_default_ctor.cpp` |

## 5. const 重载对、const 传播与实现内常量性

| # | 场景 | C++14 属性 | cxx14 现状 | 等级 | 证据 |
|---|---|---|---|---|---|
| 27 | `operator[]` 重载对：非 const → `reference`；const → `bool` | `reference operator[](size_t);` + `constexpr bool operator[](size_t) const;` | 成对存在；重载选择探针：非 const 对象选 `reference`（kind=1）、const 视角选 `bool`（kind=2） | A | `ConstTest.ConstOverloadSelection` |
| 28 | 写经非 const 代理后 const 视角可见；const 视角不可写 | 代理指向原 bitset，const 视图随写变化 | 一致；`const bitset` 直接写/复合赋值/flip/set/reset 全部拒绝 | A | `ConstTest.ConstOverloadSelection`；探针 `neg/n01–n04、n07、n10` |
| 29 | const 位运算不修改原对象 | `operator~ / << / >>` 返回新值 | 一致（返回新 `bitset`，原对象不变） | A | `ConstTest.ConstObjectBitwiseOperators` |
| 30 | 实现内部 const 正确性 | 不得在 const 成员中写回对象 | `grep const_cast include/cxx14/bitset/bitset.hpp` = **0**；`grep mutable` = 0；`_M_getdata() const` 返回 `const _WordT*`（与 GCC 同形），`_M_getword(...) const` 按值返回（与 GCC 同形） | A | `grep`；源码对照 `bitset.hpp:174-186`、`:459-470` |
| 31 | const 成员集合与参考一致 | GCC 6.4 `bitset` 公共成员 const 限定 | 声明级对拍：公共成员 const 集合**无差异** | A | `third_party/gcc-6.4/include/c++/6/bitset` vs `include/cxx14/bitset/bitset.hpp` |

## 6. volatile / mutable / 否定形态

| 场景 | C++14（GCC 6.4） | cxx14 | 等级 | 证据 |
|---|---|---|---|---|
| `volatile bitset` 调用只读成员（`count` 等） | C++14 bitset 无 volatile 成员 → 拒绝 | **同样拒绝**（`discards qualifiers`） | A（N/A） | 探针 `neg/n08`（cxx14 与 std 均失败）；`grep volatile third_party/.../bitset` = 0 |
| `volatile bitset` 调用变异成员（`flip` 等） | 拒绝 | 同样拒绝 | A（N/A） | 探针 `neg/n09` |
| `mutable` 数据成员 | C++14 bitset 无 mutable 成员 | 无 | N/A | `grep mutable` 两侧均 0 |
| `const bitset` 写下标 / flip / set / reset / 移位复合赋值 / const 代理写 | 全部拒绝 | **全部同档拒绝** | A（否定形态） | 探针 `neg/n01–n07、n10`（20 条否定检查全部按预期失败） |

> 否定形态设计：同一 `.cpp` 以 `USE_STD` 宏切换 `cxx14::bitset` / `std::bitset`，**两侧都必须编译失败**才算通过（防止「探针本身无效」）；10 个否定用例 × 2 档 = 20 项全 PASS。

## 7. P1 / P2 登记（本轮未改源码）

### P1（C++98 不可精确表达，全库约定登记不改）

| # | 差异 | C++14（GCC 6.4 参考） | cxx14 | 证据 |
|---|---|---|---|---|
| P1-1 | `noexcept` 缺失 | 参考头 `bitset` 含 `_GLIBCXX_NOEXCEPT` 123 处：`reference` 的赋值/`~`/bool/flip（`bitset:820/831/842/846/851`）、默认构造与 uint64 构造（`:861/866`）、count/size/all/any/none/==/!=/成员移位/`_Find_*`（`:1287-1374`）等 | 头内**无 `noexcept`/`throw()` 声明**（C++98 目标档按全库约定用文档化不抛保证，不用 `throw()` 近似） | `grep -c 'noexcept\|throw()\|constexpr'` 仅命中 2 处注释 |
| P1-2 | `constexpr` 缺失 | 参考头对 `_Base_bitset()`、`bitset()`、`bitset(unsigned long long)`、`operator[] const`、`size()` 等标 `_GLIBCXX_CONSTEXPR`/`constexpr`（`bitset:78-128/861/866/1056-1059/1291`） | C++98 无 `constexpr`，不提供（C 类已登记） | 同上；`bitset.hpp` 顶部注释「constexpr/noexcept 去掉」 |

### P2（本轮处置 / 复核）

| # | 项 | 处置 |
|---|---|---|
| P2-1 | const/volatile/mutable 专项测试缺口：1.1.0 的 bitset 测试仅 `BitsetMembers.SubscriptReferenceAndConstBool` 覆盖 const 下标，未覆盖 const 对象全 API / const 代理 / const 重载选择 / const 异常 / N=0 const 全档 | **本轮修复**：新增 `tests/unit/bitset/const_test.cpp`（12 TEST） |
| P2-2 | `reference` 默认构造：C++14 为 `= delete`（诊断 "use of deleted function"），cxx14 为 private 未定义（诊断 "private"），属诊断差异 | 既有负向 `tests/negative/bitset/neg_bitset_reference_default_ctor.cpp` 已锁定「不可调用」；本轮负向 3/3 PASS，未改 |
| P2-3 | B 类 `detail::uint64_t` 载体（#3 构造 / #29 `to_ullong`） | 复核不变（与 const 轮无关）；本轮矩阵在 N>64 时同样覆盖 const 对象 `to_ulong/to_ullong` 行为 |

## 8. P0 判定依据

- **const 对象**：`const bitset<0/1/8/33/63/64/65/100/128>` 上 C++14 要求的全部观察者/转换/运算符/流输出/哈希/拷贝构造赋值均可用（§3 #1–#17），矩阵与 std/C++14 **逐行一致**。
- **const reference 代理**：const 代理可读（bool/`~`/拷贝），不可写（否定形态锁定）；从 const 代理赋值到非 const 代理是位值拷贝、不共享、不重绑定（§4 #21–#26）。
- **const 重载对**：`operator[]` 的非 const/const 两条路径均存在且选择正确，非 const 代理写回对 const 视图可见（§5 #27–#28）。
- **const 传播**：const 成员运算符不修改原对象；无 `const_cast`/`mutable`/`volatile` 实现内改写（§5 #29–#31）。
- **未多提供**：`volatile` bitset 调用、const 对象写、const 代理写全部与 std 同档拒绝（§6）。
- **结论：P0 = 0，不需要修改 `include/cxx14/bitset/**`。**

## 9. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/bitset/const_test.cpp` | 新增 | const/volatile/mutable 属性族专项测试（12 TEST，纯 C++98，GLOB 自动注册，无 CMake 改动） |
| `docs/验证/1.1.1/bitset.md` | 新增 | 本报告 |

`include/cxx14/bitset/**` **无源码改动**：const 族 P0 = 0。

## 10. 验证记录（串行执行）

构建与测试（`/home/wpx/桌面/tmp/cxx14-111-build-bitset`，g++ 15.2.0，Release，`-j4`）：

```text
cmake -S cxx14-111-worktrees/bitset -B cxx14-111-build-bitset -DCMAKE_BUILD_TYPE=Release   # OK
cmake --build cxx14-111-build-bitset -j4                                                   # OK
ctest -j4 -R bitset --output-on-failure                                                    # 8/8 PASS
ctest -j4                                                                                  # 248/248 PASS
```

门禁（worktree 根，只读检查）：

| 门禁 | 结果 |
|---|---|
| `python3 tools/test_purity.py --repo . --gate` | **PASS**（R1–R8 违规 0；新增 TU 仅聚合头、无平台/标准分支、无恒真断言） |
| `python3 tools/check_test_includes.py --repo .` | **PASS**（851 条 cxx14 include / 21 头，0 细头/detail） |
| `python3 tools/check_contract_refs.py --repo . --module bitset` | **PASS**（契约行/标记全部对上；新增 TEST 带 `// CONTRACT:` 标记） |
| `python3 tools/run_negative_tests.py --repo . --module bitset --jobs 2` | **3/3 PASS**（既有负向：explicit char\*、reference 默认构造、operator= char\*） |
| `python3 tools/check_license_headers.py --repo .` | **PASS**（759 文件，bad=0） |

属性探针（`/home/wpx/桌面/tmp/cxx14-111-probes/bitset/`）：

```text
bash run_probes.sh   # SUMMARY fail=0（25/25 PASS；日志在 logs/）
```

探针要点：const 矩阵三档编译+运行通过、cxx14/C++98 与 std/C++14 逐行一致、
cxx14 C++98/C++14 两档逐行一致；10 个 const/volatile 否定形态在 cxx14 与 std
两侧均按预期编译失败（20/20）。

## 11. 复现

```bash
# 构建与测试（桌面 tmp，串行 -j4）
cd /home/wpx/桌面/tmp
cmake -S cxx14-111-worktrees/bitset -B cxx14-111-build-bitset -DCMAKE_BUILD_TYPE=Release
cmake --build cxx14-111-build-bitset -j4
ctest --test-dir cxx14-111-build-bitset -j4 -R bitset --output-on-failure
ctest --test-dir cxx14-111-build-bitset -j4

# 属性探针（const 矩阵三档 + 否定形态）
cd /home/wpx/桌面/tmp/cxx14-111-probes/bitset
bash run_probes.sh
```

## 12. 后续（文档轮，本轮写范围外）

- 契约 `docs/test-contract/bitset.md` 无需改（P0=0，无接口变化）。
- `docs/API分析/api-surface/` 无需重生成（签名未变）。
- 若后续轮次统一处理 P1 属性族（noexcept/constexpr），bitset 与全库同口径，不在本模块单独改。
