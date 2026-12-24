# bitset 模块测试契约（`cxx14::bitset<N>`）

> 测试体系同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；§2/§4/§5 历史 oracle/mutation/覆盖率叙述已改为存档。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `bitset`（聚合头 `#include <cxx14/bitset/bitset.hpp>`；伞头亦转出） |
| 公开头文件 | `include/cxx14/bitset/bitset.hpp`（1494 行）；共 **1** 个公开头（排除 `detail/`；合计 1494 行） |
| 标准依据 | [template.bitset] 20.6（构造 [bitset.cons]、成员 [bitset.members]、运算符 [bitset.operators]）；LWG 396/434/853（to_string 字符参数/重载族）、DR 693（all）、DR 11（operator[] 无范围检查前置条件） |
| 测试目录 | `tests/unit/bitset/`（12 个 TU / 99 个 TEST）；`tests/cxx14/bitset/`（11 个 TU / 42 个 TEST，其中 2 个为 2-TU 用例的辅助 TU：`bitset_cxx14_linkage_test_tu2.cpp`、`bitset_cxx14_type_member_template_test_tu2.cpp`）；`tests/negative/bitset/`（8 条负向用例；1.1.11 负向修订后）；跨模块断言见 `tests/integration/` |
| 历史缺陷 | `bitset.md`（git 历史归档）的 BUG-BITSET-001（P1，32 位平台 64 位高位静默丢弃）、BUG-BITSET-002（P2，流提取误置 failbit）、BUG-BITSET-003（P2，头内宏泄漏）+ R12 测试形参截断（B8 测试假通过）；逐条映射见 §1.1 |
| 平台矩阵 | 本机 Linux LP64（`x86_64`，`unsigned long`=64 位）、本机 `-m32` ILP32（`unsigned long`=32 位）实跑；Windows LLP64（MinGW 交叉编译 + 修复任务 win11 实机证据，见 §6） |
| 完成状态 | **1.1.8 标准属性 / 对齐 / TLS 审查交付（§12；报告见 `docs/验证/1.1.8/bitset.md`）**：库实现 0 改动（P0=0）；新增 cxx14 TU 1 个（5 TEST）与负向 3 条（总 8 条）；契约 56 行不变（A 51 / B 5 / C 0 / D 0），另 §1.2 登记 B 类边界 3 行（B1–B3）；**1.1.9 声明与链接复核交付（§13；报告见 `docs/验证/1.1.9/bitset.md`）**：库实现 0 改动（P0=0、P1=0）；新增 2-TU 链接用例 1 个（8 TEST，另含辅助 TU 1 个）与负向 2 条（总 10 条）；契约 56 行不变，§1.2 B 边界 3 行不变；`tests/unit/bitset/` 11 个 TU / 95 TEST；`tests/cxx14/bitset/` 9 个 TU / 36 TEST；负向 10 条；契约对账 `python3 tools/check_contract_refs.py --repo . --module bitset`（以命令输出为准）；覆盖率以 `tools/coverage_report.py --module bitset --gate` 输出为准；**1.1.10 类型 / 成员 / 模板属性审查交付（§15；报告见 `docs/验证/1.1.10/bitset.md`）**：库实现 0 改动（P0=0；新增 B4 内部助手/载体差异登记）；新增 cxx14 类型/成员/模板测试 1 个（6 TEST；另辅助 TU 1 个）与 C++98 单元测试 1 个（4 TEST）、负向 4 条（总 14 条）；契约 56 行不变（A 51 / B 5 / C 0 / D 0），§1.2 B 边界 4 行（B1–B4）；`tests/unit/bitset/` 12 个 TU / 99 TEST；`tests/cxx14/bitset/` 11 个 TU / 42 TEST；负向 14 条（1.1.11 修订为 8 条，见 §16）；契约对账 `python3 tools/check_contract_refs.py --repo . --module bitset` 223 标记 / 17 文件；**1.1.11 负向测试修订交付（§16；报告见 `docs/验证/1.1.11/bitset.md`）**：库实现与既有正测 0 改动（P0=0）；14 条旧负向按 N1/N2/N3 分类 N1=8/N2=0/N3=6——保留 8 条并补 C++14 依据（旧 #1–#5/#9/#11/#12），删除 6 条 N3 形状/内部细节用例（旧 #6/#7/#8/#10/#13/#14，§16）；负向 g++/clang++ 均 8/8 PASS；契约 56 行不变（A 51/B 5/C 0/D 0）、B 边界 4 行不变，§1.2 B1、§3、§7 #12/#13、§8、§16 同步 |

**A/B/C/D 计数**：A 类 51 行、B 类 5 行、C 类 0 行、D 类 0 行（共 56 行）。

**1.1.8 B 类边界（3 行，不计入 56 行接口行）**：§1.2 独立登记 B1 对齐与布局、B2 标准属性零消费点、B3 TLS 载体；与 typeindex 契约把 B 边界另表登记的惯例一致（接口行仍为 56 行；`check_contract_refs.py` 对 bitset 输出「A/B 接口契约行 56；B 边界行 3」）。详见 `docs/验证/1.1.8/bitset.md` §4。

**1.0.5 B 复核（bitset B 组，6 行 diff）**：逐边界组复现结论见
`docs/API分析/api-surface/b-actions/meta-extensions.md` §5。
（a）`bitset(unsigned long long)` 构造（#3）与 `to_ullong()`（#29）的 B 边界为
**C++98 无 `unsigned long long` 词法**：公开载体为 `detail::uint64_t`（64 位定宽），
LP64/ILP32/LLP64 上均保持"取 64 位值低 N 位 / 返回 64 位值"语义，**不升级 A**
（返回/形参类型拼写与 std 不同型）；`-m32` ILP32 实跑与 hi/lo 拆分断言见
`probe`（b-actions §6）。
（b）`hash<bitset<N>>`（#52）**由 B 升级 A**：标准不规定具体哈希数值，相等→同值
已跨构造历史/位宽验证，`hash<bitset<0>>==0`；实现载体差异不构成语义差异。
C/D 类为 0 的原因：C++14 `std::bitset` 的全部公开接口（含 C++11 新增的
`all()`/`to_ullong()`/`to_string` 重载族/hash）本移植版**全部提供**，不存在
"未诚实的接口"；负向用例改用于锁定 A 类的前置约束（explicit 构造等）。

**1.0.8 B 收口（meta-extensions B 组，bitset 剩余 2 行）**：逐行处置见
`docs/API分析/api-surface/b-review/meta-extensions.md` §2/§3。B 类 2 行
（`bitset(unsigned long long)` 构造 #3、`to_ullong()` #29）
**保留 B 2 + fix 0 + upgrade 0**（另 4 行 `hash<bitset<N/0>>` 已在 1.0.5 升级 A，
不属本轮 B 面）。复核证据：
（a）C++98 LP64 `probes/p_bitset_uint64.cpp` 与 `-m32` ILP32 两档实跑，
输出与 1.0.5 记录（`probe-output.txt`/`probe-output-m32.txt`）逐行一致：
64 位低 N 位截断、N>64 高位清零、`to_ullong` 64 位往返、N=65 置 bit64 抛
`overflow_error`、`bitset<0>` 为 0、返回载体 `sizeof*8==64`；
（b）边界仍为 **C++98 无 `unsigned long long` 词法**（形参/返回载体类型拼写
与 std 不同型），无 `-m32`/LP64 行为差异，**不可升级 A**。

## 1. 接口契约表

> A = 语义等价；B = 有边界近似（边界已写并测）；C = 不可诚实模拟（未提供，负向证明）；D = 现代标准已废弃/移除（未提供）。
> 「测试证据」列由 `tests/` 中的 `// CONTRACT:` 标记回填（格式 `<相对 tests 路径>:TEST(Suite, Name)`）；`[x]` = 有测试标记。

| # | 接口签名 | A/B/C/D | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试证据 | 覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | `bitset<N>`（N 为 `size_t` 编译期常量；含 N=0/1/33/63/64/65/100/128） | A | [template.bitset] 20.6 | 定长 N 位；`size()==N`；N=0 合法 | 位宽/宿主字宽无关的绝对值断言（§6） | — | O(N/字宽) | `unit/bitset/bitset_construct_test.cpp:TEST(BitsetConstruct, SizeIsCompileTimeConstant)` | `[x]` |
| 2 | `bitset() ` 默认构造 | A | [bitset.cons] 20.6.1 | 全部位清零 | N=0/1/8/64/100 各档 | 不抛 | O(1)（零初始化） | `unit/bitset/bitset_construct_test.cpp:TEST(BitsetConstruct, DefaultConstructorZeroInitializes)` | `[x]` |
| 3 | `bitset(unsigned long long)` 64 位值构造 | **B** | [bitset.cons] | 取 64 位值低 N 位；N>64 高位清零；高半字在 32 位 `unsigned long` 平台不得丢弃（BUG-BITSET-001） | C++98 无 `long long` 词法：公开签名载体为 `cxx14::detail::uint64_t`（LP64 上即 64 位 `unsigned long`，ILP32/LLP64 上为定宽 64 位别名）；调用点传可精确转换的定宽值 | 不抛 | O(N/字宽) | `unit/bitset/bitset_construct_test.cpp:TEST(BitsetConstruct, FromUint64KeepsLowBitsAndHighHalf)` | `[x]` |
| 4 | `explicit bitset(const basic_string<CharT,Traits,Alloc>&, size_t pos=0)` | A | [bitset.cons] | 从字符串取 [pos, size())；`pos > size()` 抛 out_of_range；非 0/1 字符抛 invalid_argument | 模板 CharT/Alloc 全族；N 小于/大于串长均按标准截断/补零 | `out_of_range` / `invalid_argument` | O(N) | `unit/bitset/bitset_construct_test.cpp:TEST(BitsetConstruct, FromBasicString)` | `[x]` |
| 5 | `bitset(const string&, size_t pos, size_t n)` | A | [bitset.cons] | 取 [pos, pos+n) 与串长/N 的较小者；n=0 合法全零；n 超剩余取到结尾 | 区间外非法字符不触发（只校验取用区间） | 同上 | O(min(n,N)) | `unit/bitset/bitset_construct_test.cpp:TEST(BitsetConstruct, FromBasicStringSubrange)` | `[x]` |
| 6 | `bitset(const string&, size_t pos, size_t n, CharT zero, CharT one='1')` | A | [bitset.cons]（LWG 396/853） | 自定义 0/1 字符映射 | zero/one 相同/与 0/1 无关的字符集均按映射 | 同上 | O(min(n,N)) | `unit/bitset/bitset_construct_test.cpp:TEST(BitsetConstruct, FromBasicStringCustomZeroOne)` | `[x]` |
| 7 | `explicit bitset(const CharT* str, size_type n=npos, CharT zero='0', CharT one='1')` | A | [bitset.cons] | n=npos 自动 strlen；空指针 → logic_error；非法字符 → invalid_argument | char/wchar_t 两种实例化；n=0/截断 | `logic_error` / `invalid_argument` | O(n) | `unit/bitset/bitset_construct_test.cpp:TEST(BitsetConstruct, FromCharArray)` | `[x]` |
| 8 | `size_t size() const` | A | [bitset.members] | 恒 N（含 N=0） | — | 不抛 | O(1) | `unit/bitset/bitset_members_test.cpp:TEST(BitsetMembers, SizeIsN)` | `[x]` |
| 9 | `size_t count() const` | A | [bitset.members] | 置位数 | N=0/1/8/33/64/65/100/128 | 不抛 | O(N/字宽) | `unit/bitset/bitset_members_test.cpp:TEST(BitsetMembers, Count)` | `[x]` |
| 10 | `bool all() const` | A | [bitset.members]（C++11/DR 693） | 全 1；N=0 时 vacuous true | N=0/1/8/65 边界 | 不抛 | O(N/字宽) | `unit/bitset/bitset_members_test.cpp:TEST(BitsetMembers, All)` | `[x]` |
| 11 | `bool any() const` | A | [bitset.members] | 至少一位为 1 | N=0 恒 false | 不抛 | O(N/字宽) | `unit/bitset/bitset_members_test.cpp:TEST(BitsetMembers, Any)` | `[x]` |
| 12 | `bool none() const` | A | [bitset.members] | 全 0（等价 `!any()`） | N=0 恒 true | 不抛 | O(N/字宽) | `unit/bitset/bitset_members_test.cpp:TEST(BitsetMembers, None)` | `[x]` |
| 13 | `bool test(size_t pos) const` | A | [bitset.members] | 返回 pos 位；`pos >= N` 抛 out_of_range | N=0 任何位置越界 | `out_of_range` | O(1) | `unit/bitset/bitset_members_test.cpp:TEST(BitsetMembers, TestAndOutOfRange)` | `[x]` |
| 14 | `reference operator[](size_t pos)`（非 const） | A | [bitset.members] / DR 11 | 返回位代理 reference；前置条件 pos < N，不做范围检查、不抛（DR 11 现行规定） | 代理读写穿透原 bitset；跨字位置 31/32/63/64 | 不抛（前置条件） | O(1) | `unit/bitset/bitset_members_test.cpp:TEST(BitsetMembers, SubscriptReferenceAndConstBool)` | `[x]` |
| 15 | `bool operator[](size_t pos) const` | A | [bitset.members] / DR 11 | const 对象返回 bool 值 | 与 `test()` 值一致 | 不抛（前置条件） | O(1) | `unit/bitset/bitset_members_test.cpp:TEST(BitsetMembers, SubscriptReferenceAndConstBool)` | `[x]` |
| 16 | `reference::operator=(bool x)` | A | [bitset.reference] | 写位并返回 `*this`（支持链式） | 写 0/1；代理间赋值另见 #17 | 不抛 | O(1) | `unit/bitset/bitset_members_test.cpp:TEST(BitsetMembers, ReferenceAssignBoolChains)` | `[x]` |
| 17 | `reference::operator=(const reference& j)` | A | [bitset.reference] | 复制 j 的位值到本位（不共享） | j 与 this 不同位/同 bitset | 不抛 | O(1) | `unit/bitset/bitset_members_test.cpp:TEST(BitsetMembers, ReferenceAssignCopiesBitValue)` | `[x]` |
| 18 | `bool reference::operator~() const` | A | [bitset.reference] | 位的逻辑非 | — | 不抛 | O(1) | `unit/bitset/bitset_members_test.cpp:TEST(BitsetMembers, ReferenceLogicalNot)` | `[x]` |
| 19 | `reference::operator bool() const` | A | [bitset.reference] | 位值 | const bitset 与代理混用 | 不抛 | O(1) | `unit/bitset/bitset_members_test.cpp:TEST(BitsetMembers, ReferenceConvertsToBool)` | `[x]` |
| 20 | `reference& reference::flip()` | A | [bitset.reference] | 翻转本位并返回代理 | — | 不抛 | O(1) | `unit/bitset/bitset_members_test.cpp:TEST(BitsetMembers, ReferenceFlipReturnsProxy)` | `[x]` |
| 21 | `bitset& set()` | A | [bitset.members] | 全部置 1（N=0 保持空集） | 无参/带位/带值三形态 | 不抛 | O(N/字宽) | `unit/bitset/bitset_members_test.cpp:TEST(BitsetMembers, SetAll)` | `[x]` |
| 22 | `bitset& set(size_t pos, bool val=true)` | A | [bitset.members] | 置/清 pos 位；`pos >= N` 抛 out_of_range | 链式返回；N=0 抛 | `out_of_range` | O(1) | `unit/bitset/bitset_members_test.cpp:TEST(BitsetMembers, SetPositionAndValue)` | `[x]` |
| 23 | `bitset& reset()` | A | [bitset.members] | 全部清 0 | — | 不抛 | O(N/字宽) | `unit/bitset/bitset_members_test.cpp:TEST(BitsetMembers, ResetAll)` | `[x]` |
| 24 | `bitset& reset(size_t pos)` | A | [bitset.members] | 清 pos 位；越界抛 out_of_range | — | `out_of_range` | O(1) | `unit/bitset/bitset_members_test.cpp:TEST(BitsetMembers, ResetPosition)` | `[x]` |
| 25 | `bitset& flip()` | A | [bitset.members] | 全部取反（N>字宽时高位按 N 截断） | N=63/65/100/128 sanitize | 不抛 | O(N/字宽) | `unit/bitset/bitset_ops_test.cpp:TEST(BitsetOps, FlipAll)` | `[x]` |
| 26 | `bitset& flip(size_t pos)` | A | [bitset.members] | 翻转 pos 位；越界抛 out_of_range | — | `out_of_range` | O(1) | `unit/bitset/bitset_members_test.cpp:TEST(BitsetMembers, FlipPosition)` | `[x]` |
| 27 | `bitset operator~() const` | A | [bitset.members] | 逐位取反（按 N 截断） | N=0/65 边界 | 不抛 | O(N/字宽) | `unit/bitset/bitset_ops_test.cpp:TEST(BitsetOps, Complement)` | `[x]` |
| 28 | `unsigned long to_ulong() const` | A | [bitset.members] | 数值转换；超出 `unsigned long` 表示范围抛 overflow_error | **平台相关阈值**：LP64 上 64 位可表示、ILP32/LLP64 上 >32 位抛；条件编译两侧真断言（§6） | `overflow_error` | O(N/字宽) | `unit/bitset/bitset_convert_test.cpp:TEST(BitsetConvert, ToULong)` | `[x]` |
| 29 | `detail::uint64_t to_ullong() const` | **B** | [bitset.members]（C++11） | 数值转换；超出 64 位抛 overflow_error | 返回值载体为 `detail::uint64_t`（C++98 无 `unsigned long long` 词法；语义 64 位，拆 hi/lo 断言） | `overflow_error` | O(N/字宽) | `unit/bitset/bitset_convert_test.cpp:TEST(BitsetConvert, ToULLong)` | `[x]` |
| 30 | `to_string<CharT,Traits,Alloc>() const` | A | [bitset.members]（LWG 434/853） | 高位在前的 0/1 串（长度 N） | 全模板参数显式；N=0 空串 | 可能 `bad_alloc` | O(N) | `unit/bitset/bitset_convert_test.cpp:TEST(BitsetConvert, ToStringTemplateThreeParams)` | `[x]` |
| 31 | `to_string<CharT,Traits,Alloc>(CharT zero, CharT one='1') const` | A | [bitset.members]（LWG 396/853） | 自定义 0/1 字符 | 单参数时 one 默认 '1' | 同上 | O(N) | `unit/bitset/bitset_convert_test.cpp:TEST(BitsetConvert, ToStringTemplateThreeParamsCustomChars)` | `[x]` |
| 32 | `to_string<CharT,Traits>() const`（默认 allocator 重载） | A | LWG 434 | 同上，allocator 默认 | — | 同上 | O(N) | `unit/bitset/bitset_convert_test.cpp:TEST(BitsetConvert, ToStringTemplateTwoParams)` | `[x]` |
| 33 | `to_string<CharT,Traits>(CharT,CharT) const` | A | LWG 434/853 | 同上 | — | 同上 | O(N) | `unit/bitset/bitset_convert_test.cpp:TEST(BitsetConvert, ToStringTemplateTwoParamsCustomChars)` | `[x]` |
| 34 | `to_string<CharT>() const`（默认 traits/allocator） | A | LWG 434 | 同上 | char/wchar_t 实例化 | 同上 | O(N) | `unit/bitset/bitset_convert_test.cpp:TEST(BitsetConvert, ToStringTemplateOneParam)` | `[x]` |
| 35 | `to_string<CharT>(CharT,CharT) const` | A | LWG 434/853 | 同上 | — | 同上 | O(N) | `unit/bitset/bitset_convert_test.cpp:TEST(BitsetConvert, ToStringTemplateOneParamCustomChars)` | `[x]` |
| 36 | `to_string() const`（char 非模板） | A | LWG 434 | 返回 `std::string` | N=0 空串；64/100 位长度 | 同上 | O(N) | `unit/bitset/bitset_convert_test.cpp:TEST(BitsetConvert, ToStringChar)` | `[x]` |
| 37 | `to_string(char zero, char one='1') const` | A | LWG 853 | 返回 `std::string`，自定义字符 | — | 同上 | O(N) | `unit/bitset/bitset_convert_test.cpp:TEST(BitsetConvert, ToStringCharCustomChars)` | `[x]` |
| 38 | `bitset& operator&=(const bitset&)` | A | [bitset.members] | 按位与并返回 `*this` | N=0/65 跨字 | 不抛 | O(N/字宽) | `unit/bitset/bitset_ops_test.cpp:TEST(BitsetOps, AndAssign)` | `[x]` |
| 39 | `bitset& operator\|=(const bitset&)` | A | [bitset.members] | 按位或并返回 `*this` | 同上 | 不抛 | O(N/字宽) | `unit/bitset/bitset_ops_test.cpp:TEST(BitsetOps, OrAssign)` | `[x]` |
| 40 | `bitset& operator^=(const bitset&)` | A | [bitset.members] | 按位异或并返回 `*this` | 同上 | 不抛 | O(N/字宽) | `unit/bitset/bitset_ops_test.cpp:TEST(BitsetOps, XorAssign)` | `[x]` |
| 41 | `bitset& operator<<=(size_t pos)` | A | [bitset.members] | 左移；`pos >= N` 全清（不是 UB）；高位按 N 截断 | pos=0/1/字宽倍数/跨字/N-1/N/超界；N=1/33/63/64/65/100/128 | 不抛 | O(N/字宽) | `unit/bitset/bitset_ops_test.cpp:TEST(BitsetOps, LeftShiftAssign)` | `[x]` |
| 42 | `bitset& operator>>=(size_t pos)` | A | [bitset.members] | 右移；`pos >= N` 全清；逻辑右移高位补 0 | 同上 + 非整字 offset 跨字组合 | 不抛 | O(N/字宽) | `unit/bitset/bitset_ops_test.cpp:TEST(BitsetOps, RightShiftAssign)` | `[x]` |
| 43 | `bool operator==(const bitset&) const` | A | [bitset.members] | 逐位相等 | 跨字/空集 | 不抛 | O(N/字宽) | `unit/bitset/bitset_ops_test.cpp:TEST(BitsetOps, Equality)` | `[x]` |
| 44 | `bool operator!=(const bitset&) const` | A | [bitset.members] | 逐位不等 | — | 不抛 | O(N/字宽) | `unit/bitset/bitset_ops_test.cpp:TEST(BitsetOps, Equality)` | `[x]` |
| 45 | `bitset operator&(const bitset&, const bitset&)`（自由函数） | A | [bitset.operators] | 按位与返回新值 | N=0/65 | 不抛 | O(N/字宽) | `unit/bitset/bitset_ops_test.cpp:TEST(BitsetOps, FreeBitwiseOperators)` | `[x]` |
| 46 | `bitset operator\|(const bitset&, const bitset&)` | A | [bitset.operators] | 按位或 | 同上 | 不抛 | O(N/字宽) | `unit/bitset/bitset_ops_test.cpp:TEST(BitsetOps, FreeBitwiseOperators)` | `[x]` |
| 47 | `bitset operator^(const bitset&, const bitset&)` | A | [bitset.operators] | 按位异或 | 同上 | 不抛 | O(N/字宽) | `unit/bitset/bitset_ops_test.cpp:TEST(BitsetOps, FreeBitwiseOperators)` | `[x]` |
| 48 | `bitset operator<<(size_t pos) const`（成员；**无自由移位运算符**——更正：std::bitset 的移位只有成员形态，[bitset.operators] 仅含 &/\|/^ 与流 I/O） | A | [bitset.members] | 左移返回新值（不改原对象） | 0/跨字/超界 | 不抛 | O(N/字宽) | `unit/bitset/bitset_ops_test.cpp:TEST(BitsetOps, LeftShiftMember)` | `[x]` |
| 49 | `bitset operator>>(size_t pos) const`（成员；**无自由移位运算符**，同上更正） | A | [bitset.members] | 右移返回新值 | 同上 | 不抛 | O(N/字宽) | `unit/bitset/bitset_ops_test.cpp:TEST(BitsetOps, RightShiftMember)` | `[x]` |
| 50 | `basic_istream& operator>>(basic_istream&, bitset&)` | A | [bitset.operators] | 取 N 个 0/1 字符：**遇非 0/1 只终止、不置 failbit、字符保留**（BUG-BITSET-002）；一个都没取到才置 failbit；不足 N 遇 EOF 置 eofbit 不置 failbit；内部流异常 → catch(...) → badbit | char/wchar_t 流；N=0 不取字符不置 fail；坏 streambuf 异常路径 | 不抛（内部异常转 badbit） | O(N) | `unit/bitset/bitset_io_test.cpp:TEST(BitsetIo, InputExtractsZeroOneCharacters)`；`unit/bitset/bitset_io_test.cpp:TEST(BitsetIo, InputInternalStreamExceptionSetsBadbit)`；`unit/bitset/bitset_io_test.cpp:TEST(BitsetIo, WideInput)` | `[x]` |
| 51 | `basic_ostream& operator<<(basic_ostream&, const bitset&)` | A | [bitset.operators] | 输出与 to_string 一致的 0/1 串；char/wchar_t 流 | N=0/65；流状态正常 | 流异常按 iostream 惯例 | O(N) | `unit/bitset/bitset_io_test.cpp:TEST(BitsetIo, Output)` | `[x]` |
| 52 | `hash<bitset<N>>`（C++11 容器哈希设施） | **A** | [unord.hash] 20.5.3（DR 1182） | 相等对象 hash 相同；`hash<bitset<0>>` 恒 0；返回 size_t | **1.0.5 复核由 B 升级 A**：标准不规定具体值（[unord.hash] 仅要求相等对象同值、程序期内稳定），实现载体 FNV-1a 与 libstdc++ `_Hash_bytes` 数值不同属**表示差异**（同 typeindex hash 的 A 口径）；C++98 无 `noexcept` 按项目「noexcept→文档化不抛保证」A 口径（同 §1#8/9/10/11/12/18/19/27/43/44/48/49）；`bitset<0>` 恒 0。边界复现：`bitset.md` §4-B + b-actions 探针（相等→同值跨构造历史/位宽 0/5/8/65/100/128） | 不抛 | O(N/字宽) | `unit/bitset/bitset_hash_test.cpp:TEST(BitsetHash, HashOfBitset)`；`unit/bitset/bitset_hash_test.cpp:TEST(BitsetHash, HashEqualityAcrossConstructionHistories)` | `[x]` |
| 53 | `size_t _Find_first() const`（SGI 扩展） | **B** | SGI bitset 扩展（非 C++14 标准，GCC 6.4 保留） | 第一个置位位置或 N；N=0 返回 0 | 与 `_Find_next` 配合；单字/泛型两条实现路径 | 不抛 | O(N/字宽) | `unit/bitset/bitset_members_test.cpp:TEST(BitsetMembers, FindFirst)` | `[x]` |
| 54 | `size_t _Find_next(size_t pos) const`（SGI 扩展） | **B** | 同上 | pos 之后第一个置位或 N；pos >= N 返回 N | 边界 prev=N-1/N/N+1；泛型越界提前返回 | 不抛 | O(N/字宽) | `unit/bitset/bitset_members_test.cpp:TEST(BitsetMembers, FindNext)` | `[x]` |
| 55 | 头内宏卫生：`CXX14_BITSET_WORDS` / `_BITS_PER_WORD` / `_BITS_PER_ULL` 在 include 后已 `#undef` | A | [template.bitset]（实现卫生；BUG-BITSET-003） | 不泄漏到用户 TU 的预处理命名空间 | 编译期 `#ifdef` 探针 + `#error` | — | — | `unit/bitset/bitset_hash_test.cpp:TEST(BitsetHash, HeaderInternalMacrosDoNotLeak)` | `[x]` |
| 56 | C++14 `constexpr` 常量求值子集：默认构造、`bitset(uint64_t)` 值构造、const `operator[](size_t)`、`size()`、`_Unchecked_test`（及内部 `_Base_bitset` 构造/静态助手/const 字访问链） | **B** | [template.bitset] 20.6；GCC 6.4 `bitset` 的 `_GLIBCXX_CONSTEXPR` 站点（:78/:82/:94/:114/:128、:377/:382/:389/:409/:423、:523/:527/:533/:563/:567、:669/:677、:861/:866/:1056/:1158/:1291） | C++14 模式下支持 GCC 6.4 的 constexpr 集合：`constexpr bitset<N> z;`、`constexpr bitset<N> b(v);`，常量求值中 `b[i]`/`b.size()`/`b._Unchecked_test(i)` 与 std::bitset 逐位一致 | C++11 档 `CXX14_DETAIL_CONSTEXPR` 为空（GCC 6.4 在 C++11 亦启用 constexpr；1.1.6 口径以 C++14 标准模式对照，C++11 不承诺）；C++14 下与 GCC 6.4 同集合，**不含** `count/all/any/none/test/set/reset/flip`、位运算与移位、比较、`to_*`、流 I/O、`_Find_*`、`hash`、`reference` 全族（GCC 6.4 均非 constexpr）；C++98 无 constexpr 词法；值构造只填充低 64 位（#3/#29 载体边界） | 不抛（`CXX14_DETAIL_NOEXCEPT` 不变） | 编译期 O(1)/O(N) | `cxx14/bitset/bitset_cxx14_constexpr_test.cpp:TEST(BitsetConstexpr, DefaultConstructionInConstantEvaluation)` | `[x]` |

### 1.1 历史逃逸缺陷逐条映射

| 历史缺陷 | 契约行 | 测试用例（先红后绿） | 修后证据 |
|---|---|---|---|
| **BUG-BITSET-001**（P1）32 位 `unsigned long` 平台（Windows LLP64 / Linux `-m32`）`bitset<N≥33>(64 位值)` 只写低 32 位，bit32..63 静默丢弃 | #3 | `bitset_64bit_test.cpp:HighBitsPreserved/EachHighBit/ToULongWidth/BoundaryValues`（宽度无关绝对值断言）；`bitset_construct_test.cpp:FromUint64` | 回退高半字写入 → `-m32` 下 4/4 测试 FAILED（263 条断言失败）；修复头 → 4/4 PASSED（§5.3） |
| **BUG-BITSET-002**（P2）`operator>>` 遇非 0/1 字符误置 failbit（所有参考实现均不置位） | #50 | `bitset_io_test.cpp:Input`（"1102" 停止/不置 fail/字符保留/后续 int 提取成功） | 注入 `__state \|= failbit; break;` → mutation KILLED（§5 M4） |
| **BUG-BITSET-003**（P2）头内 `CXX14_BITSET_*` 宏未 `#undef` 泄漏 | #55 | `bitset_hash_macro_test.cpp` 文件头 3 个 `#ifdef → #error` 探针 | 去掉任一 `#undef` → 编译失败（KILLED-BY-BUILD，§5 M5） |
| **R12**（B8 测试假通过）原门禁测试形参 `unsigned long` 把 64 位字面量截成 32 位，高位断言退化为恒真 | #3 | 本模块全部 64 位值用 `detail::uint64_t` + `mk64(hi,lo)` 构造；形参/成员统一 64 位载体；`bitset_64bit_test.cpp` 逐位断言 | LP64 与 `-m32` 双平台同断言真跑（`-m32` 下才可能复现高位缺陷） |

### 1.2 B 类边界（标准属性 / 对齐 / TLS；1.1.8 登记，不计入 56 行接口行）

| # | 契约点 | 类 | 标准条款 | 边界说明（原因） | 测试/登记 |
|---|---|---|---|---|---|
| B1 | 对齐与布局（自然对齐/大小/`reference`/`hash`/over-aligned） | B | [template.bitset] / [basic.align] / [expr.new] | 标准不规定 `bitset<N>` 内存布局，实现定义项锁 GCC 6.4：私有继承 `_Base_bitset<WORDS(N)>`，存储字 `unsigned long _M_w[]`（`third_party/gcc-6.4/include/c++/6/bitset:73-76`、`:746-751`），`_Base_bitset<0>` 无数据成员（:519-520），`reference` 含 `_WordT* _M_wp; size_t _M_bpos;`（:798-803），`hash` 空继承 `__hash_base`（:1561-1568）。故 N≥1 对齐 == `alignof(unsigned long)`、大小 == `ceil(N/字宽)*sizeof(unsigned long)`；`bitset<0>` 1/1；`reference` 对齐 == 指针对齐、大小 == 指针+`size_t`；`hash` 1/1。自然对齐 ≤ `max_align_t` → 非 over-aligned，普通 `operator new` 满足对齐；`alignas(32/64)` 容器/`aligned_storage` 的栈/静态存储对齐由编译器保证。**边界**：C++14 无 aligned-new，over-aligned 堆分配不由库提供/承诺（B 登记）；本机 `unsigned long` LP64=8 / ILP32=4，`-m32` 实跑锁定；`bitset<0>`/`reference`/`hash` 不与宿主 std 对拍（非标准强制布局，GCC 6.4 为唯一基准）；`reference` 取址/类型为既有实现定义项（§7 #6） | `tests/cxx14/bitset/bitset_cxx14_align_attr_tls_test.cpp:TEST(BitsetCxx14AlignAttrTls, LayoutAndAlignmentMatchGcc64Baseline)`；`tests/cxx14/bitset/bitset_cxx14_align_attr_tls_test.cpp:TEST(BitsetCxx14AlignAttrTls, ReferenceAndHashLayoutFollowGcc64Baseline)`；`tests/cxx14/bitset/bitset_cxx14_align_attr_tls_test.cpp:TEST(BitsetCxx14AlignAttrTls, AlignasAlignedStorageAndOperatorNewKeepAlignment)`；（旧负向 #6/#7/#8 于 1.1.11 删除；形状由上述正测锁定，见 §16）；报告 `docs/验证/1.1.8/bitset.md` §2 |
| B2 | 标准属性 `[[noreturn]]` / `[[deprecated]]` / `[[carries_dependency]]` 的公开消费点 | B | [dcl.attr.noreturn] / [dcl.attr.deprecated] / [dcl.attr.depend] | 公开头 `bitset.hpp` **0 消费点**：`[[` 0 命中、`CXX14_NORETURN`/`CXX14_ALIGNAS`/`CXX14_ALIGNOF` 0 命中（`alignas`/`alignof`/`thread_local`/`__thread` 亦 0）；bitset 无 noreturn 声明点（流/转换异常由 `detail::error::__throw_*` 转发的错误层 `[[noreturn]]` 承担，不属 bitset 公开面）、无 deprecated 接口、无 carries_dependency 消费点；**不伪造可选设施**。编译期哨兵：-Werror 下完整调用公开面（未来误加 `[[deprecated]]`/`[[noreturn]]` 会编译失败）；同时验证 include 后用户侧 `[[noreturn]]`/`[[deprecated]]` 拼写仍可用（头内无关键字宏窗口）。用户侧 `[[carries_dependency]]` 在 g++ 严格档会 `-Werror=attributes`，故不放入 -Werror TU 断言（grep 证据见报告 §1） | `tests/cxx14/bitset/bitset_cxx14_align_attr_tls_test.cpp:TEST(BitsetCxx14AlignAttrTls, PublicSurfaceIsFullyUsableWithoutStandardAttributeConsumption)`；报告 `docs/验证/1.1.8/bitset.md` §1 |
| B3 | `thread_local` TLS 载体 | B | [template.bitset] / [basic.stc.thread] / [dcl.stc] | 公开头 `thread_local`/`__thread` **0 命中**；模块无静态数据成员、无函数局部 static 缓存、无内部 TLS 载体（42 处 `static` 全为静态成员函数/静态常量）；标准 [template.bitset] 无 TLS 公开 API → 无缺口需补、**不新增公开 TLS API**。用户侧：C++11+ 可自建 `thread_local cxx14::bitset<N>`（每线程独立实例、默认零初始化、带初值构造每线程首次调用一次、线程间互不串扰，`-pthread` 两编译器实跑）；**C++98 无 `thread_local`**（范围 §5 D；`__thread` 不承载动态初始化对象，B 登记） | `tests/cxx14/bitset/bitset_cxx14_align_attr_tls_test.cpp:TEST(BitsetCxx14AlignAttrTls, ThreadLocalBitsetInstancesArePerThreadAndIsolated)`；报告 `docs/验证/1.1.8/bitset.md` §3 |
| B4 | 内部助手异常规范、C++98 可用性与构造载体差异（1.1.10 类型/成员/模板属性审查；公开面无差异） | B | [class.mem] / [except.spec] / [temp.bitset] | 公开面属性与 GCC 6.4/宿主 std 对拍一致；差异仅在实现设施：(a) `_Base_bitset<0>::_M_getword(size_t)` 非 const 保持可抛（不标 `noexcept`；1.1.5 §4.2 P2-1 漂移维持；GCC 6.4:557 标 `_GLIBCXX_NOEXCEPT` 却在体内抛 `out_of_range`），仅内部名 `noexcept(...)`=false vs GCC=true；`_Unchecked_*` 在 `bitset<0>` 越界仍与 GCC 一致 terminate。(b) `bitset::_M_do_sanitize()`（private，:758）未标 `noexcept`（GCC 6.4:775 标）；外部不可命名、公开调用方已 `noexcept`，无可观察差异。(c) `_Sanitize_val::_S_do_sanitize_val`（内部助手，:709-722）标 `CXX14_DETAIL_NOEXCEPT` 且 C++98 档亦提供（GCC 6.4:669-683 仅 C++11+ 定义、无 `noexcept`）；系 1.1.5 “内部同源助手同标”与 B#3 值构造 64 位载体所需，仅内部名可观察。(d) `_Base_bitset` 值构造载体 `detail::uint64_t`（GCC 6.4 C++98 为 `unsigned long`、C++11+ 为 `unsigned long long`；B#3 延续） | `tests/cxx14/bitset/bitset_cxx14_type_member_template_test.cpp:TEST(BitsetTypeMemberTemplate, InternalHelperNoexceptClassificationLocked)`；`tests/unit/bitset/type_member_test.cpp:TEST(BitsetTypeMember, TemplateDefaultsAndPartialSpecializationsInCxx98Mode)`；报告 `docs/验证/1.1.10/bitset.md` §5 |

## 2. oracle 双标准差分

> **历史记录**：旧 `tests/unit/bitset/oracle/` 双标准差分资产已随测试重写移除；
> 本轮契约证据见 §1「测试用例」列的 `// CONTRACT:` 标记对账（`python3 tools/check_contract_refs.py --repo . --module bitset`）。

## 3. 负向测试清单（8 个 TU，每项恰好 1 条 NEG-EXPECT + NEG-LINE，措辞无关；1.1.11 负向修订）

> C/D 类为 0（C++14 bitset 接口全部提供），负向用例锁定 A 类约束与"禁止的用法"。
> 1.1.11 修订：14 条旧用例按 N1/N2/N3 分类后保留 8 条 N1（旧 #1–#5、#9、#11、#12，补 C++14 条款/GCC 6.4/宿主证据），删除 6 条 N3 实现细节/形状用例（旧 #6/#7/#8/#10/#13/#14，见 §16）；本表编号按现行文件名/保留顺序重排。

| # | 被拒绝用法 | 文件 | NEG-EXPECT（措辞无关） | 期望 |
|---|---|---|---|---|
| 1 | 隐式 `const char*` → bitset（`[bitset.cons]` 构造函数 explicit；旧 #1） | `neg_bitset_implicit_charptr.cpp` | `(no match\|no matching\|explicit\|converted\|conversion\|invalid conversion)` | 编译失败 |
| 2 | 默认构造 `bitset<N>::reference`（`[bitset.reference]` 无公开默认构造、`[member.functions]/1`；旧 #2） | `neg_bitset_reference_default_ctor.cpp` | `(is private\|private within\|no matching\|no default\|deleted\|not declared\|protect)` | 编译失败 |
| 3 | `bitset = "10101010"`（`[bitset.members]` 无 `operator=(const CharT*)`，explicit 构造阻断隐式转换；旧 #3） | `neg_bitset_assign_charptr.cpp` | `(no match\|no matching\|no operator\|converted\|invalid conversion\|ambiguous)` | 编译失败 |
| 4 | 对非多态 `bitset<N>` 做 `dynamic_cast<void*>`（`[bitset]` 无虚成员 + `[expr.dynamic.cast]/6`；旧 #4） | `neg_bitset_not_polymorphic.cpp` | `not polymorphic` | 编译失败 |
| 5 | 对非多态位代理 `bitset<N>::reference` 做 `dynamic_cast<void*>`（同上；旧 #5） | `neg_bitset_reference_not_polymorphic.cpp` | `not polymorphic` | 编译失败 |
| 6 | `cxx14::bitset<8>::npos`（`[bitset]` 无 `npos` 静态成员；默认实参取 `basic_string::npos`；旧 #9） | `neg_bitset_npos_not_member.cpp` | `(not a member of\|no member named\|has no member\|no member)` | 编译失败 |
| 7 | 聚合初始化 `bitset<8> b = {1UL, 2UL}`（`[bitset.cons]` 用户提供构造 + `[dcl.init.aggr]/1` 非聚合；旧 #11） | `neg_bitset_not_aggregate_cxx14.cpp` | `(no matching\|too many initializers\|excess elements\|could not convert\|cannot convert\|conversion)` | 编译失败 |
| 8 | `cxx14::bitset<>` 缺 `_Nb` 模板实参（`[bitset]` `template<size_t N>` 无默认实参；旧 #12） | `neg_bitset_template_argument_required.cpp` | `(wrong number of template arguments\|too few template arguments\|template argument)` | 编译失败 |

1.1.11 修订删除 6 条（N3，逐条依据见 §16.2）：旧 #6 对齐/旧 #7 over-aligned/旧 #8 reference 对齐（形状改由 §1.2 B1 与正测 `bitset_cxx14_align_attr_tls_test.cpp:TEST(BitsetCxx14AlignAttrTls, LayoutAndAlignmentMatchGcc64Baseline)`、`ReferenceAndHashLayoutFollowGcc64Baseline`、`AlignasAlignedStorageAndOperatorNewKeepAlignment` 锁）；旧 #10 `_Find_next` 缺参（SGI 扩展无默认实参，正测 `unit/bitset/bitset_members_test.cpp:TEST(BitsetMembers, FindNext)` 锁）；旧 #13 私有基类 `_Base_bitset`（形状由正测类型属性/成员访问与 §7 #13 说明锁）；旧 #14 `reference` 私有构造（1.1.3 P0 形状，正测 `bitset_cxx14_special_members_test.cpp:67/80/82` `!is_constructible<reference,...>` 与 §15.3 锁）。

运行器证据：`python3 tools/run_negative_tests.py --repo . --module bitset --cxx g++` → `8 项，FAIL 0 项`；`--cxx clang++` 同为 `8 项，FAIL 0 项`（1.1.11 实测，见 `docs/验证/1.1.11/bitset.md` §6）。历史：1.1.7 5 项、1.1.8 8 项（6/7/8 为 C++14 静态断言哨兵）、1.1.9 10 项、1.1.10 14 项（旧编号与 1.1.11 修订对照见 §16.2；旧 §12/§13/§15 中旧编号为历史记录）。

## 4. 覆盖率记录（剔除前 / 剔除后两套数字）

> **历史记录**：以下为测试重写前的覆盖率数字（旧测试体系），已失效、不再维护。
> 本轮重写后的实测以 `python3 tools/coverage_report.py --module bitset --gate` 输出为准；本文件不固化新数字。

## 5. 先红后绿（mutation）证据

> **历史记录**：旧先红后绿（mutation）证据由已移除的变异工具采集，仅存档、不再执行；
> 本轮测试有效性由契约标记对账（§1）与覆盖率门禁（§4）承担。

## 6. 三平台 / 字节宽度矩阵（64 位构造专项）

| 平台 | `sizeof(unsigned long)` | 64 位构造证据 | 覆盖率 | 备注 |
|---|---|---|---|---|
| 本机 Linux LP64（`x86_64`，g++ 15.2） | 8 | `bitset_64bit_test` 4/4 PASS；`to_ulong` 64 位可表示分支真断言 | line 100% / branch 100%（gate） | 高半字写入分支为平台死代码，已登记（§4） |
| 本机 Linux ILP32（`g++ -m32`，同源同头） | 4 | **8 个 TU 全部实跑 PASS**（含 `bitset_64bit_test` 逐位/计数断言）；`to_ulong` 溢出分支真断言；先红后绿见 §5 | line 100% / branch 100%（gate，独立 build-cov32） | `:148` 高半字写入在 ILP32 实测执行 |
| Windows LLP64（win11 MinGW g++16.2 / MSVC 19.51 x64） | 4 | 交叉编译：`x86_64-w64-mingw32-g++ -std=c++98 -Wall -Wextra -pedantic` 编译本测试的 64 位构造静态断言探针（`sizeof(unsigned long)==4` 编译期断言）**0 告警通过**；运行期与 std 一致证据引用 `fix_bitset.md`（git 历史归档）BUG-BITSET-001（修前丢高位/修后 SAME，MinGW+MSVC 实机） | 环境不可用（本容器无 Windows/wine） | 六机验收时由旁路跑 `bitset_64bit_test` 复验（测试已按宽度无关写死断言，无需改代码） |

`-m32` 变体运行方式（本仓库 CMake 未内置 32 位 CTest 目标，CMakeLists 属基建 owner
task-95，模块任务不改）——与报告一起给出的手工命令：

```bash
# gtest 源码与全部 bitset 测试 TU 同 -m32 编译并运行（工作副本 build-m32/）
g++ -m32 -std=c++98 -O1 -isystem third_party/googletest/include \
    -I include -I tests/unit/bitset/oracle \
    -c tests/unit/bitset/bitset_64bit_test.cpp -o build-m32/obj/bitset_64bit_test.o
g++ -m32 build-m32/obj/bitset_64bit_test.o build-m32/obj/gtest-all.o \
    build-m32/obj/gtest_main.o -lpthread -o build-m32/bitset_64bit_test.bin
./build-m32/bitset_64bit_test.bin    # [ PASSED ] 4 tests
```

> 基建建议（报 lead/task-95）：可加 `CXX14_ENABLE_M32_TEST_VARIANTS=ON` 选项，把
> `tests/unit/<模块>/*_test.cpp` 额外注册为 `-m32` 变体目标，使 32 位回归进 CI
> 常规矩阵（本模块测试已满足"同 TU 两种宽度都真断言"的前提，无需改测试）。

## 7. 已知边界（非缺陷，B 类登记）

1. **64 位构造参数载体**：C++98 无 `long long` 词法，公开构造函数参数为
   `cxx14::detail::uint64_t`（宿主 `<stdint.h>` 定宽别名）；LP64 上即 64 位
   `unsigned long`，ILP32/LLP64 上为编译器扩展 64 位整型。调用点应传能精确表达
   64 位的值（测试统一用 `mk64(hi,lo)`），避免 R12 式隐式截断。语义（低 N 位、
   高半字保留、超出 N 截断）与 C++14 std 一致。
2. **`to_ullong()` 返回类型**为 `detail::uint64_t`（C++14 为 `unsigned long long`）；
   数值语义一致（64 位、溢出抛 `overflow_error`）。
3. **iostream 依赖宿主**：本库未重写 `<iostream>`；`operator<<`/`operator>>` 是模板，
   实例化时需调用点提供完整流类型。混用不同标准库实现的流对象不属于契约面。
4. **`hash<bitset>` 具体数值未规定**：标准只要求相等对象 hash 相等；本库经容器支撑层
   FNV-1a 计算，数值与 libstdc++ 不承诺一致（oracle 不比对数值）。
5. **`_Find_first/_Find_next` 为 SGI 扩展**（GCC 6.4 保留），非 C++14 标准接口；
   与 std::bitset 无对拍（单元测试固定语义）。
6. **`reference` 的取址/类型**是实现定义（libc++ 用迭代器）；契约只保证位语义与代理
   表达式，不保证 `&b[i]` 的类型。
7. **`operator[]`/`_Unchecked_*` 的前置条件**：pos < N（DR 11），违反为 UB，库不做
   范围检查；越界规避只能靠 `test()/set()/reset()/flip()`（这些有检查并抛
   `out_of_range`）。
8. **N=0**：`bitset<0>` 合法；`all()` 为 true（vacuous）、`to_string()` 空串、
   `_Find_first()` 为 0；任何位置访问都是 UB。
9. **libstdc++ 宽流提取的 alloca 尺寸缺陷（宿主环境，非本库）**：
   `std::bitset<N>::operator>>(std::wistream&)` 在 libstdc++ 中用
   `__builtin_alloca(N)` 但按字节分配（应为 `N*sizeof(wchar_t)`），
   `N <= 256` 时栈缓冲区溢出（ASan 可复现；clang 上常以
   `std::invalid_argument` 失败）。因此 oracle 的 `stream_in_wide` 必须用
   `N = 300` 避开 std 侧缺陷；cxx14 实现不依赖 alloca，宽流小 N
   （0/1/64/65）由 `bitset_io_test.cpp:WideStreamSmallN` 独立覆盖。
   **`bitset<0>` 的移位/流实例化在 GCC 4.4 的 `-Wtype-limits` 下曾告警**
   （bitset.hpp 越界比较/流循环），已改为 tag 分派与 `!=` 循环（语义不变，
   gcc4.4/5.4/11/15、clang17~22 `-Werror` 0 告警）。

10. **C++14 `constexpr` 能力边界（B #56，1.1.6 登记）**：C++14 档 `CXX14_DETAIL_CONSTEXPR` 展开为 `constexpr`，仅恢复 GCC 6.4 `bitset` 的 constexpr 站点（默认/值构造、const `operator[]`、`size()`、`_Unchecked_test` 及内部 const 字访问链）；其余接口与 GCC 6.4 相同均非 constexpr（`count/all/any/none/test/set/reset/flip`、位运算/移位、比较、`to_*`、流 I/O、`_Find_*`、`hash`、`reference` 全族）。C++11 档宏为空（C++11 不承诺 constexpr 对拍）；C++98 无 constexpr 词法。模式判定集中于 `detail/platform/compiler/constexpr_spec.hpp`，公共头无 `#if __cplusplus`。

11. **1.1.8 标准属性 / 对齐 / TLS 边界（B1–B3，§1.2）**：标准属性在 bitset 公开面 0 消费点（不伪造可选设施）；布局/对齐锁 GCC 6.4 源与 ABI（`unsigned long` 存储字，自然对齐 ≤ `max_align_t` 非 over-aligned；C++14 无 aligned-new，over-aligned 堆不由库提供/承诺；`reference` 对齐 == 指针对齐、大小 == 指针+`size_t`；`hash` 空类 1/1）；`thread_local` 无公开 TLS API，仅支持用户侧自建每线程 `bitset<N>`（C++98 无 `thread_local`）。测试与证据见 `docs/验证/1.1.8/bitset.md` §1–§3。

12. **1.1.9 声明与链接边界**：公开面仅单头 `include/cxx14/bitset/bitset.hpp`（内部 `detail/*.hpp` 不属公开面）；所有公开成员函数为类内定义、自由运算符/流/哈希为 `inline` 函数模板，无 `extern` 定义、无 `extern template`/显式实例化、无静态数据成员、无匿名命名空间、无 `using` 导出；`bitset` 无 `npos` 成员（默认实参取 `basic_string::npos`），SGI 扩展 `_Find_next(pos)` 无默认实参（`npos` 不存在由负向 #6 锁定；`_Find_next(pos)` 无默认实参由正测/旧负向 #10 锁，旧负向已删见 §16）；`to_ullong()` 返回 `detail::uint64_t` 与 GCC 6.4 `unsigned long long` 的签名差异沿用 B #29，`bitset(unsigned long long)` 构造载体沿用 B #3；2-TU 地址一致与 `-m32`/x86-64 的 `sizeof(bitset<65>)`/`alignof` 行为见 §13。

13. **1.1.10 类型 / 成员 / 模板属性边界（B4，§1.2）**：公开类型属性与宿主 std 对拍一致（`bitset<0/1/8/32/33/63/64/65/100/128>`、`reference<8>`、`hash<bitset<8>>`/`hash<bitset<0>>` 13 组 × 24 项标准 trait + 聚合性全 SAME；`x86_64` 与 `-m32` 四档；`bitset` 非聚合/非 final/非多态/字面类型、`reference` 非默认可构造且 `reference(bitset&, size_t)` 私有、私有继承 `_Base_bitset`）；公开头无 static/constexpr 数据成员与变量模板；模板面 `bitset<_Nb>` 的 `_Nb` 无默认实参（负向 #8）、`_Sanitize_val<_Nb, bool=(_Nb<64)>` 默认实参与偏特化（内部，正向用例锁）、`to_string` 8 重载族与 `_CharT` 推导与 GCC 6.4 同形；C++14 显式实例化/`extern template`（`bitset<65>`、`hash<bitset<65>>`、`_Base_bitset<2>`、`_Sanitize_val<8>/<64>`、`to_string<wchar_t>` 成员模板）跨 TU 合并与地址一致，C++98 无该设施（B）；内部助手异常规范与 C++98 `_Sanitize_val` 可用性见 B4（不改变公开面）。

## 8. 验收清单

- [x] `docs/test-contract/bitset.md` 覆盖 `bitset<N>` 全部公开成员/运算符（56 行，A51/B5/C0/D0）
- [x] `bitset.md`（git 历史归档）的 3 条历史缺陷 + R12 逐条映射（§1.1）
- [x] 11 个单元 TU / 95 TEST，LP64 全绿（历史 `-m32` 矩阵见 §6.1，2026-12-11 于 main `519a21bf` 实测单元 6 TU / 54 TEST）；1.1.7 后 `tests/cxx14/bitset/` 6 TU / 23 TEST（11 unit + 6 cxx14 共 17 个二进制全 PASS，见 §11.4）
- [x] oracle 双标准差分 1 组 35 用例全 SAME（§2）
- [x] 负向 5 个 TU，`run_negative_tests.py --module bitset` PASS 5/5（§3）
- [x] 覆盖率 line/branch 双 100%（LP64 gate PASS：460/460、146/146；`-m32`：464/464、145/145），例外 20 条逐行原因（§4）
- [x] mutation 6 条全 KILLED（5 断言 + 1 编译级）；BUG-001 `-m32` 先红后绿补证（§5）
- [x] 三平台 64 位构造表：LP64 实跑 / `-m32` 实跑 / LLP64 交叉编译 + 修复任务实机证据（§6）
- [x] `test_purity.py --repo . --module bitset --gate` PASS
- [x] 历史 1.0.x：未改库实现、未 push、未动 main（分支 `feat/test-bitset`，基线 `feat/test-rewrite@1f937a2`）；1.1.6 复核仅在 `include/cxx14/bitset/bitset.hpp` 补 `CXX14_DETAIL_CONSTEXPR` 宏与注释（成员函数体/行为/noexcept 零变化），见 §10 与 `docs/验证/1.1.6/bitset.md`
- [x] 1.1.7 属性审查：`include/cxx14/bitset/**` 库实现 0 改动（无 virtual/override/final 可补；新增测试/负向/契约/报告），见 §11 与 `docs/验证/1.1.7/bitset.md`
- [x] 1.1.8 标准属性 / 对齐 / TLS 审查：`include/cxx14/bitset/**` 库实现 0 改动；新增 cxx14 TU 1 个（5 TEST / 40 `static_assert` / 140 `EXPECT_*`）与负向 3 条（总 8 条）；§1.2 登记 B1–B3、§0/§3/§8/§12 同步；负向 g++/clang++ 均 8/8 PASS；新 TU g++/clang++ 严格档（x64 与 `-m32` 共 4 档）5/5 PASS；`test_purity.py --module bitset --gate` 与 `check_contract_refs.py --repo .` PASS，见 §12 与 `docs/验证/1.1.8/bitset.md`
- [x] 1.1.9 声明与链接复核：`include/cxx14/bitset/**` 库实现 0 改动（P0=0、P1=0）；新增 2-TU 链接用例（`bitset_cxx14_linkage_test.cpp` + `_tu2.cpp` + 共享头，8 TEST / 41 标记，覆盖 32 个 A/B 行）与负向 2 条（总 10 条，`NEG-STD: c++14`）；§0/§3/§7 #12/§8/§13 同步；负向 g++/clang++ 均 10/10 PASS；cxx14 8 个测试 TU 共 36 TEST、C++98 11 TU 共 95 TEST 两编译器全 PASS；独立 Ninja 构建 `ctest -R bitset` 19/19 PASS；`test_purity.py --module bitset --gate` 与 `check_contract_refs.py --repo . --module bitset` PASS，见 §13 与 `docs/验证/1.1.9/bitset.md`
- [x] 1.1.10 类型 / 成员 / 模板属性审查：`include/cxx14/bitset/**` 库实现 0 改动（P0=0；新增 B4 内部助手/carrier 差异登记）；新增 cxx14 类型/成员/模板测试 1 个（`bitset_cxx14_type_member_template_test.cpp`，6 TEST，另辅助 TU `bitset_cxx14_type_member_template_test_tu2.cpp`）与 C++98 单元测试 1 个（`type_member_test.cpp`，4 TEST）、负向 4 条（总 14 条）；公开类型属性 13 组对拍全 SAME（`x86_64`+`-m32` 两编译器）；§1.2 B4、§3 11–14、§7 #13、§15 同步；负向 g++/clang++ 均 14/14 PASS；cxx14 9 个测试 TU 共 42 TEST、unit 12 TU 共 99 TEST 两编译器全 PASS；独立 Ninja 构建 `ctest -R bitset` 21/21 PASS；`test_purity.py --module bitset --gate` 与 `check_contract_refs.py --repo . --module bitset`（223 标记 / 17 文件）PASS，见 §15 与 `docs/验证/1.1.10/bitset.md`
- [x] 1.1.11 负向测试修订：`include/cxx14/bitset/**` 与既有正测 0 改动；14 条旧负向分类 N1=8/N2=0/N3=6，保留 8 条补 C++14 依据、删除 6 条 N3（旧 #6/#7/#8/#10/#13/#14）；§0/§1.2 B1/§3/§7 #12/#13/§8/§15/§16 同步；负向 g++/clang++ 均 8/8 PASS；`test_purity.py --module bitset --gate` 与 `check_contract_refs.py --repo . --module bitset` PASS，见 §16 与 `docs/验证/1.1.11/bitset.md`

## 9. 1.0.7 A 复审（meta/extensions 组 · bitset 16 A 行）

> 任务：task-34「1.0.7 A 复审：meta 组（342 行）」；逐行记录见
> `docs/API分析/api-surface/a-review/meta-extensions.csv`/`meta-extensions.md`。
> 覆盖 bitset.csv 的 12 个 A 行 + 1.0.5 B→A 的 hash 族 4 行（位宽 N 偏特化、
> `operator()`、`bitset<0>` 特化）。

### 9.1 方法：C++14 标准模式逐位 std 对拍

`tests/cxx14/bitset/bitset_cxx14_a_review_test.cpp` 对位宽
**0/1/7/8/31/32/33/63/64/65/100/129** 逐位比较 `cxx14::bitset<N>` 与
`std::bitset<N>`：`all/any/count/none/size`、`operator[]`→`reference` 的
`bool`/`~` 语义、`==/!=`、`&|^~`、`<<`/`>>`（0/1/7/8/63/64/65/100 位移）、
`<<=`/`>>=`/`&=`/`|=`/`^=`、`set/reset/flip`（含带位置与自交换）、`to_string`
（默认与填充字符）、`test`、流输入输出、string/字面量/部分字符串构造；
另验证 `hash<bitset<0>>==0`、相等对象同值、跨构造历史同值（且不比较与
libstdc++ 不同的具体 FNV-1a/Murmur 数值）。

### 9.2 结论

- 16 A 行全部 PASS，未发现语义 bug，无需降级。
- noexcept 未表达属既有「noexcept→文档化不抛保证」A 口径（§1 各行登记），
  hash 实现载体差异属表示差异，均不构成 A 面语义差异。

## 10. 1.1.6 constexpr / auto / 返回类型审查（task-111，worker-4）

审查对象：`include/cxx14/bitset/bitset.hpp`；参照 GCC 6.4 `bitset`（`third_party/gcc-6.4/include/c++/6/bitset`）与 N4140（`[template.bitset]`/`[bitset.*]`）；方法为逐接口 `static_assert`/`decltype` 对拍 + 编译探针（详见 `docs/验证/1.1.6/bitset.md`）。

### 10.1 P0（1 文件、1 类根因）

- **现象（缺少 constexpr）**：1.1.5 基线的 `bitset.hpp` 为 C++98 词汇移植，GCC 6.4 的 constexpr 构造/观察接口被整体剥除（0 处 constexpr），C++14 模式下 `constexpr bitset<8> b;` 报 `not literal`（`no constexpr constructor ...`），`constexpr` 变量 `b[0]`/`b.size()` 不可常量求值；基线探针失败。
- **修复**：为 GCC 6.4 的 `_GLIBCXX_CONSTEXPR` 站点补 `CXX14_DETAIL_CONSTEXPR`（C++14+/MSVC → `constexpr`；C++98/C++11 → 空；定义见 `detail/platform/compiler/constexpr_spec.hpp`，公共头无 `#if __cplusplus`）：
  - `_Base_bitset<_Nw>`：默认构造、`uint64_t` 值构造、`_S_init_hi_word`、`_S_whichword/_S_whichbyte/_S_whichbit/_S_maskbit`、const `_M_getword/_M_hiword`；
  - `_Base_bitset<1>`、`_Base_bitset<0>`：同上（`<0>` 无 const 外 `_M_hiword`）；
  - `_Sanitize_val` 两个 `_S_do_sanitize_val` 特化；
  - `bitset`：默认构造、`bitset(uint64_t)` 值构造、`_Unchecked_test`、const `operator[]`、`size()`。
- **明确保持非 constexpr（与 GCC 6.4 相同）**：`count/all/any/none/test`、`set/reset/flip`、`~ & | ^ << >>` 与复合赋值、`==/!=`、`to_ulong/to_ullong/to_string`、流 I/O、`_Find_first/_Find_next`、`hash`、`reference` 全族；所有成员函数体未改（`bitset.hpp` 仅加宏/改注释，行为与 noexcept 零变化）。
- **返回类型 / auto**：公开头 0 处 `auto`/尾置返回；成员移位 `operator<<`/`>>` 返回 `bitset<_Nb>`（值非引用）、自由 `&|^` 返回 `bitset<_Nb>`、`size/count/_Find_*` 返回 `size_t`、`to_ulong` 返回 `unsigned long`、`to_ullong` 返回 `detail::uint64_t`（B #29）、`to_string` 8 重载返回 `basic_string`、`hash` 返回 `size_t`、`==/!=` 返回 bool，均与 GCC 6.4/N4140 一致（新增测试 73 条可执行 `static_assert`，源文件 74 处含 `:327` 注释；含常量求值逐位对拍与 `decltype`/`is_same`/`is_constructible`/`is_convertible` 返回类型/构造关系对拍）。

### 10.2 边界（B 类）

- 新增 B #56（C++14 constexpr 子集 + C++11 档不可承诺），详见 §7 第 10 条与 §1 #56；
- 既有 B #3/#29（`uint64_t` 载体）、#53/#54（SGI `_Find_*`）维持不变；`bitset<0>` 的 constexpr 默认/值构造与 `size()` 一并覆盖（`all()` 非 constexpr，保持 GCC 6.4 口径）。

### 10.3 测试与验证（摘要，详情见 `docs/验证/1.1.6/bitset.md`）

- 新增 `tests/cxx14/bitset/bitset_cxx14_constexpr_test.cpp`（5 TEST：默认构造、值构造与 32/64 位字边界/净化、const 元素访问、`_Unchecked_test`、返回类型与构造关系对拍）；`tests/cxx14/bitset/` 合计 5 TU / 19 TEST。
- 基线（修复前）C++14 探针失败 → 修复后 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors` 编译+运行通过；C++98/C++11/C++14 头文件语法与运行期探针两编译器通过。
- 自有构建 `/home/wpx/桌面/tmp/cxx14-116-worker4`（task-148 复跑；原 `/tmp/cxx14-116-worker4` 与 `/tmp/w4_*` 探针约 15:00 被 tmpfs 清理，构建/ctest 已在持久路径重跑）：bitset 16/16 测试全通过（11 unit + 5 cxx14；unit 95 TEST、cxx14 19 TEST）；负向 3 条、门禁（purity/contract/includes/license/layout/platform/api_guard）均 PASS。
- 审查方式限制：GCC 6.4 仅有仓库源码对照，未实机运行；跨平台 6 机矩阵未重跑（仅本机 x86_64 Linux，g++ 15.2.0 / clang++ 22.1.2）；C++11 模式未做 constexpr 对拍（1.1.6 口径外）。

## 11. 1.1.7 virtual/override/final 属性审查（task-174，worker-4）

审查对象：`include/cxx14/bitset/bitset.hpp`（1494 行）；参照 N4140 `[template.bitset]`/`[bitset.*]`/`[bitset.reference]` 与 GCC 6.4 `bitset`（`third_party/gcc-6.4/include/c++/6/bitset`、`stl_bvector.h`）；方法为源码穷举 + `static_assert` 特征断言 + 派生/访问/异常层次探针 + 负向 `dynamic_cast` 编译失败（详见 `docs/验证/1.1.7/bitset.md`）。

### 11.1 结论（P0=0，库实现 0 改动）

- bitset 库实现**不含任何 `virtual`/`override`/`final`/`protected`/`dynamic_cast`/`typeid`**，也不含 `#pragma GCC system_header` 与关键字宏窗口；N4140 的 `bitset` 标准面（`bitset<N>`、`reference`、`hash<bitset<N>>`）**不要求多态**，GCC 6.4 参考实现同样无虚函数/虚析构/虚基类。
- 因此 1.1.7 无可补 `CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL`/`CXX14_DETAIL_IS_FINAL` 的站点；**未改 `include/cxx14/bitset/**`**（`git diff -- include/cxx14/bitset` 为空）。本轮只补公开面属性的显式证据：新增 cxx14 测试 1 TU 与负向 2 条。
- `-Wsuggest-override`（g++）/`-Winconsistent-missing-override`（clang）在 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors` 下对新增与既有 bitset cxx14 TU 均 0 告警；库内无 override 可漏。
- B/C 边界：本模块无新增 B/C 类登记；既有 B #3/#29/#53/#54/#56 与 A #52 hash 载体约定不变；1.1.6 B #31（mutex/once_flag 非字面）与本模块无关且未触碰。

### 11.2 公开面属性矩阵（C++14 实测）

| 类型 | 非多态 | 无虚析构 | 非抽象 | 非 final | 可派生 | 析构公开 noexcept | 备注 |
|---|---|---|---|---|---|---|---|
| `bitset<0>` / `bitset<8>` / `bitset<100>` | 是 | 是 | 是 | 是 | 是（`derived_bitset`/`final_bitset`） | 是 | 私有继承 `_Base_bitset<WORDS(_Nb)>` 为内部实现 |
| `bitset<N>::reference` | 是 | 是 | 是 | 是 | 不另设派生用例（见 §11.5） | 是 | 构造私有（1.1.3 P0，host 15 同）；`dynamic_cast` 负向锁定非多态 |
| `hash<bitset<N>>` | 是 | 是 | 是 | 是 | 是（`derived_hash`/`final_derived_hash`） | 是 | 公开继承 `container::__hash_base`（A #52 载体约定）；`operator()` noexcept |

- std 对拍仅用共同可观察 trait（`is_polymorphic`/`has_virtual_destructor`/`is_abstract`；`std::bitset<0/8/100>`、`std::hash<std::bitset<8>>`），不把宿主实现定义当作基准；A #52 的哈希具体值载体差异（FNV-1a vs libstdc++ `_Hash_bytes`）维持既有表示差异口径。
- 访问控制：`reference` 默认构造与 `(bitset&, size_t)` 构造均私有（`!is_constructible` 断言）；非 const `operator[]` 返回 `reference`、const `operator[]` 与 `test()` 返回 `bool`、`count()`/`size()` 返回 `size_t`；bitset 的 `friend` 仅 `hash`/`reference` 两处，无新增暴露。
- 异常层次：越界（`test/set/reset/flip` 位置 ≥ N，含 `bitset<0>::test(0)`）抛 `std::out_of_range`（可被 `std::logic_error` 捕获）；`bitset<100>` 全 1 的 `to_ulong()/to_ullong()` 抛 `std::overflow_error`（可被 `std::runtime_error` 捕获）；与 GCC 6.4 的 `__throw_out_of_range`/`__throw_overflow_error` 流向一致，1.1.7 未改动异常类型。

### 11.3 新增测试与负向

- `tests/cxx14/bitset/bitset_cxx14_virtual_final_test.cpp`（394 行 / 4 TEST / 41 条可执行 `static_assert`（另 1 处注释提及）/ 75 条 `EXPECT_*` / 4 条 `// CONTRACT: bitset:1,14,19,52` 标记）：
  1. `PublicTypesAreNonPolymorphicLikeStdOracle`（#1）：bitset 0/8/100、reference、hash 的非多态/无虚析构/非抽象/非 final；std 对拍；
  2. `ReferencesKeepAccessControlAndNonPolymorphism`（#14/#19）：代理读写穿透、const 下标 `bool`、越界/溢出异常为 std 标准异常；
  3. `PublicTypesRemainDerivableAndHashable`（#52）：`derived_bitset`/`final_bitset`、`derived_hash`/`final_derived_hash`、hash 同值与 `bitset<0>` 恒 0、公开成员可达；
  4. `UserOverrideFinalAndExceptionSemanticsStayIntact`：include 后用户 `override/final/constexpr/noexcept` 仍有效、异常按标准基类可捕获。
- 负向：`tests/negative/bitset/neg_bitset_not_polymorphic.cpp`（21 行）与 `neg_bitset_reference_not_polymorphic.cpp`（22 行），`NEG-STD: c++14`、`NEG-EXPECT: not polymorphic`；g++ 诊断 `source type is not polymorphic`、clang++ 诊断 `is not polymorphic`，二者均命中正则。
- 既有 cxx14 bitset 5 TU 与既有 3 条负向未改动；未改动 1.1.11 既有负向。

### 11.4 验证与门禁（实测，详见报告 §6）

- 自有构建 `/tmp/cxx14-117-worker4`（Debug，`CXX14_BUILD_TESTS=ON`、`CXX14_ENABLE_CXX14_TESTS=ON`）：17 个 bitset 目标（11 unit + 6 cxx14）`ninja -j1` 构建 rc=0；`ctest -R bitset` → **17/17 PASS**（0.34s；`cxx14_std14` 6 个）。
- 新增 TU 两编译器严格档（g++ 15.2.0 `-Wsuggest-override` / clang++ 22.1.2 `-Winconsistent-missing-override`，`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors`）编译+运行：4/4 PASS；既有 5 个 cxx14 TU 严格档 `-fsyntax-only` 两编译器均 rc=0。
- 负向：`run_negative_tests.py --module bitset --gate`（g++/clang++，`--jobs 3`）均 **5/5 PASS**。
- 属性探针：`w4_bs_vf_probe.cpp` 两编译器严格档（含 `-Wsuggest-override` 类告警）编译+运行 rc=0；`-Wsuggest-override`/`-Winconsistent-missing-override` 对既有与新增 cxx14 bitset TU 0 告警；C++98/C++11/C++14 头文件探针 6/6（`-Wsuggest-override` 仅 C++14 档）；C++98 运行探针（用户派生 bitset）两编译器 rc=0。
- 门禁：`check_contract_refs.py --module bitset` PASS（56 行 A/B；新标记 4 条）；`test_purity.py --module bitset --gate` PASS；includes/license/layout/platform_guard/api_guard PASS；`git diff --check` 通过。

### 11.5 边界与残余风险

- **`reference` 不设派生用例**：g++ `-Werror=deprecated-copy` 对"以 `const reference` 左值初始化派生类基类"告警（`reference` 有用户 `operator=(const reference&)`、隐式拷贝 ctor 被弃用；GCC 6.4 同设计缺 `= default` 拷贝 ctor，host 15 已补 `= default`）。非 1.1.7 属性面问题；负向 `dynamic_cast` 与 `!is_final<reference>` 已足以锁定非多态/非 final。
- **std 差异**：host libstdc++ 15 的 `std::bitset<N>::reference` 构造亦为 private（与本库 1.1.3 P0 后一致）；GCC 6.4 的 `(bitset&, size_t)` 为 public 属历史扩展，已由既有 B 记录，本轮未改。
- **未跨平台实跑**：本机 Linux x86_64（g++ 15.2.0 / clang++ 22.1.2）实跑；Win32/LLP64 与 32 位未新跑（1.1.7 无库代码改动，仅测试新增；C++14 标准模式测试与平台无关）。
- **宿主 `std` 对拍口径**：仅对共同可观察 trait 做相等断言，不断言 `std::hash` 具体数值或实现定义布局。

### 11.6 文件清单

- 库实现：无（`include/cxx14/bitset/**` 0 改动）。
- 新增测试：`tests/cxx14/bitset/bitset_cxx14_virtual_final_test.cpp`；负向 `tests/negative/bitset/neg_bitset_not_polymorphic.cpp`、`tests/negative/bitset/neg_bitset_reference_not_polymorphic.cpp`。
- 文档：本文件（头部计数、§3、§8、§11）；`docs/验证/1.1.7/bitset.md`。

## 12. 1.1.8 标准属性 / 对齐 / TLS 审查（task-188，worker w118b-3）

审查对象：`include/cxx14/bitset/bitset.hpp`（1494 行）；参照 N4140 `[template.bitset]`/`[bitset.*]`/`[bitset.reference]`/`[basic.align]` 与 GCC 6.4 `bitset`（`third_party/gcc-6.4/include/c++/6/bitset`）；方法为源码穷举 + grep + 跨编译器/ABI 探针 + 40 条 `static_assert` + 运行时断言 + 负向静态断言哨兵（详见 `docs/验证/1.1.8/bitset.md`）。

### 12.1 结论（P0=0，库实现 0 改动）

- **标准属性（B2）**：公开头对 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 与 `CXX14_NORETURN`/`CXX14_ALIGNAS`/`CXX14_ALIGNOF` 均 **0 消费点**；bitset 无 noreturn 声明点、无废弃接口、无依赖序消费点，不伪造可选设施；库内 `CXX14_DETAIL_NOEXCEPT`（127 处）不抛 ≠ 不返回。未改 `include/cxx14/bitset/**`、未新增宏/API。
- **对齐（B1）**：布局锁 GCC 6.4 源与 ABI——`_Base_bitset<WORDS(N)>` 以 `unsigned long _M_w[]` 为唯一数据成员；N≥1 时 `alignof(bitset<N>) == alignof(unsigned long)`、`sizeof == ceil(N/字宽)*sizeof(unsigned long)`；`bitset<0>` 空类 1/1；`reference` 对齐 == 指针对齐、大小 == 指针+`size_t`；`hash` 空类 1/1；自然对齐 ≤ `max_align_t`（非 over-aligned，普通 `operator new` 满足对齐）；`alignas(32/64)` 容器/`aligned_storage` 由编译器保证。C++14 无 aligned-new，over-aligned 堆分配不由库提供/承诺。
- **TLS（B3）**：公开头 `thread_local`/`__thread` 0 命中，无静态数据成员/内部 TLS 载体；标准无 TLS 公开 API → 维持不新增公开 TLS API；C++11+ 用户可自建 `thread_local cxx14::bitset<N>`（每线程独立、默认零初始化、带初值构造每线程一次）；C++98 无 `thread_local`。
- **C/D 类不变**（C=0、D=0；1.1.8 无新增 C/D）。既有 A #52 hash 载体约定与 #3/#29/#53/#54/#56 B 行不变。

### 12.2 对齐/布局实测矩阵（C++14，g++ 15.2.0 / clang++ 22.1.2，`-m32` 为 ILP32）

| N | x86_64（`unsigned long`=8）align / size | i386（`unsigned long`=4）align / size | `reference` align/size | `hash` align/size |
|---|---|---|---|---|
| 0 | 1 / 1 | 1 / 1 | 8/16（x64）、4/8（i386） | 1/1 |
| 1 | 8 / 8 | 4 / 4 | 8/16、4/8 | 1/1 |
| 33 | 8 / 8 | 4 / 8 | 8/16、4/8 | 1/1 |
| 64 | 8 / 8 | 4 / 8 | 8/16、4/8 | 1/1 |
| 65 | 8 / 16 | 4 / 12 | 8/16、4/8 | 1/1 |
| 100 | 8 / 16 | 4 / 16 | 8/16、4/8 | 1/1 |

（同 ABI 下与宿主 `std::bitset<N>` 的 N≥1 布局一致，仅作本机 ABI 旁证；`bitset<0>`/`reference`/`hash` 以 GCC 6.4 源为唯一基准，不与宿主 std 对拍。`check_contract_refs.py` 对 bitset：A/B 接口 56 条 + B 边界 3 条；标记 178 个 / 15 文件。）

### 12.3 测试与负向

- 新增 `tests/cxx14/bitset/bitset_cxx14_align_attr_tls_test.cpp`（558 行 / 5 TEST / 40 `static_assert` / 140 `EXPECT_*`）；`tests/cxx14/bitset/` 合计 **7 TU / 28 TEST**。
- 新增负向 3 条：`neg_bitset_align_not_weaker_than_word.cpp`、`neg_bitset_not_overaligned.cpp`、`neg_bitset_reference_align_not_weaker_than_pointer.cpp`（均 `NEG-STD: c++14`、`NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>`；§3 #6–#8）；`tests/negative/bitset/` 合计 **8 条**。
- `run_negative_tests.py --module bitset`：g++ 8/8 PASS、clang++ 8/8 PASS。
- 既有 6 个 cxx14 TU 与 11 个 unit TU 未改动；独立 Ninja 构建 `ctest -R bitset` **18/18 PASS**。

### 12.4 验证与门禁

- 新 TU 严格档（`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`）：g++/clang++ × x64/`-m32` 四档各 **5/5 PASS**、compile rc=0、0 告警；7 个 cxx14 bitset TU 严格档两编译器各 **28/28 PASS**。
- `test_purity.py --repo . --module bitset --gate` 与全量 `--gate`：**16/16 PASS**（R1–R16 全 0）；`check_contract_refs.py --repo .` 23/23 PASS；includes/license/layer PASS；`platform_guard.py` 唯一 FAIL 为 `include/cxx14/error/exception.hpp:419/:548` 的 `CXX14_COMPILER_CLANG` 身份分支（非 bitset；交 lead/error 模块 owner，见报告 §8）。
- `git diff -- include/cxx14/bitset` 为空；`git diff --check` rc=0。

### 12.5 边界与残余风险

- C++14 无 aligned operator new：over-aligned 堆分配不承诺（B1）；`alignas(32/64)` 仅栈/静态/成员由编译器保证。
- `reference` 取址/类型为实现定义（§7 #6）；本轮只锁 GCC 6.4 成员布局与对齐，不保证与 libc++ 迭代器型代理一致。
- `-m32` 仅新 TU 与探针实跑，未跑完整 `-m32` 套件；未在 MSVC/GCC 6.4 实机/ARM 上运行。
- `[[carries_dependency]]` 用户侧在 g++ 严格档触发 `-Werror=attributes`，故未放入 `-Werror` TU（仅 grep/诊断探针证据）。

### 12.6 文件清单

- 库实现：无（`include/cxx14/bitset/**` 0 改动）。
- 新增测试：`tests/cxx14/bitset/bitset_cxx14_align_attr_tls_test.cpp`；负向 `tests/negative/bitset/neg_bitset_align_not_weaker_than_word.cpp`、`neg_bitset_not_overaligned.cpp`、`neg_bitset_reference_align_not_weaker_than_pointer.cpp`。
- 文档：本文件（§0/§1.2/§3/§7 #11/§8/§12）；`docs/验证/1.1.8/bitset.md`。

## 13. 1.1.9 声明与链接复核（task-228，worker w118b-5）

### 13.1 审计结论（只读复核 + 探针；P0=0、P1=0）

- **声明与可见性**：`include/cxx14/bitset/bitset.hpp`（1494 行）公开面仅类模板 `bitset<_Nb>`、嵌套 `reference`、自由 `operator&/|/^`、流 `operator<<`/`>>`、`hash<bitset<N/0>>` 特化，声明面与 GCC 6.4 一致。默认实参仅出现在 #4（`bitset(string, pos=0)`，`:853-854`）、#6（`one='1'`，`:885-887`）、#7（`n=npos, zero='0', one='1'`，`:905-908`）、#22（`set(pos, val=true)`，`:1034`）与 #30–#37（`to_string` 8 个重载，`:1134/:1145/:1156/:1163/:1170/:1179/:1186/:1193`）；#21/#23–#26 无默认实参；`_Find_first()`（`:1292`）与 `_Find_next(size_t)`（`:1303`）均无默认实参（GCC 6.4 `bitset:1363`/`:1374` 同形、无 C++11 守卫）。
- **无 `npos` 成员**：`grep -n npos bitset.hpp` 仅 3 处，全为 `basic_string<...>::npos`（`:859`、`:907`、`:914`）；GCC 6.4 `bitset` 无 `npos`；`cxx14::bitset<8>::npos` 在 g++ 15.2.0 / clang++ 22.1.2 均编译失败（负向 #9 锁定）。`_Find_next()` 缺 `prev` 实参在两编译器均 "no matching"（负向 #10 锁定）。
- **链接属性**：公开成员函数全部类内定义（类外定义仅 `_Base_bitset<_Nw>::_M_*` 与 `_M_copy_from_*`/`_M_copy_to_string` 等私有模板助手）；自由运算符/流/哈希为函数模板或 `inline`；无 `extern`/`extern "C"`/`extern template`/显式实例化/静态数据成员/匿名命名空间/`using namespace` 注入（`using` 仅 `:69-70` `using ::std::size_t/ptrdiff_t` 声明与 `:78-83` `detail::bitset` 内 throw 助手转发）；无静态数据成员；`friend` 仅 `hash`（`:764`）、`bitset`（`:773`，reference 内）、`reference`（`:833`）。2-TU 链接（`bitset_cxx14_linkage_test.cpp` + `_tu2.cpp` + 共享头）：`AddressTable` **53** 个成员/自由函数/哈希地址跨 TU 逐项 `==`（含 8 个 `to_string` 重载、`_Find_*`/`_Unchecked_*` 扩展、流/自由运算符与 `hash<bitset<65>>`/`hash<bitset<0>>`），tu2 23 个函数往返值/溢出/默认实参行为与 TU1 期望一致。`nm -C` 辅助 TU 目标文件：公开 `cxx14::*` 符号全为弱 `W`（**50** 个），**无 `cxx14::*` 强 `T`**；强 `T` 仅 23 个 `bitset_linkage_test::tu2_*` 自身（`t`=6 局部、`V`=4 为 `error_category` 弱对象/typeinfo）。
- **`to_ullong`/64 位载体（沿用 B #3/#29，不新增契约行）**：`to_ullong()`（`:1121`）返回 `cxx14::uint64_t`（`detail::uint64_t`），GCC 6.4 `bitset:1173-1176` 返回 `unsigned long long`；`bitset(detail::uint64_t)`（`:845`）取代 `bitset(unsigned long long)`。C++98 无 `long long` 词法，统一用定宽载体，语义（低 64 位往返、超宽位抛 `overflow_error`）与 std 一致；1.1.9 不改声明，沿用 B 登记。GCC 6.4 的 `to_ullong` 仅 C++11+（`#if __cplusplus >= 201103L`，`:1173`），本库 C++98/C++14 均提供（历史既有，契约 #29 B）。
- **属性 / 对齐 / TLS**：属性（`[[`/`__attribute__`/`__declspec`/noreturn/deprecated/carries_dependency/`CXX14_*` 属性宏）0 命中；对齐/堆（alignas/alignof/max_align_t/aligned_storage/operator new/new/malloc/free）0 命中；TLS（thread_local/`__thread`/TLS/pthread_key/TlsAlloc/FlsAlloc）0 命中；1.1.9 未新增公开 TLS/对齐/属性消费点，1.1.8 结论与 §1.2 B1–B3 不变。
- **多标准 / 多平台**：仅 include `bitset.hpp` 在 g++/clang++ × c++98/11/14/17/20 严格档 10/10 通过。2-TU/溢出/地址探针在 i386（`-m32`）与 x86-64 的 g++/clang++ 上 4/4 exit 0：`-m32` `ptr=4 sizeof(bitset<65>)=12 alignof=4`、x86-64 `ptr=8 sizeof=16 alignof=8`，`bad=0 ulong_ovf=1 ullong_ovf=1 roundtrip=1`。

### 13.2 本模块改动（bitset 写域）

- 新增 `tests/cxx14/bitset/bitset_cxx14_linkage_test.cpp`（384 行；8 TEST、84 行 `EXPECT_*`、41 个 `// CONTRACT` 标记，覆盖 32 个 A/B 行）、`bitset_cxx14_linkage_test_tu2.cpp`（297 行，辅助 TU，无 TEST；23 个 tu2 函数 + 静态地址表）、`bitset_cxx14_linkage_shared.hpp`（129 行；共享声明/53 字段 `AddressTable`/tu2 函数声明，仅聚合头 + 标准头，无 `detail/` 与内部宏）。
- 新增 `tests/negative/bitset/neg_bitset_npos_not_member.cpp`（19 行；#9）、`neg_bitset_find_next_requires_position.cpp`（19 行；#10）；均 `NEG-STD: c++14`，带措辞无关 `NEG-EXPECT` 与 `NEG-LINE`。
- 更新本契约：§0、§3（10 条）、§7 #12、§8、本 §13。`include/cxx14/bitset/**` 零改动；未改 `tests/CMakeLists.txt`、共享平台头或其它模块写域。
- 新建 `docs/验证/1.1.9/bitset.md`（9 节）。

### 13.3 新测试到契约行的覆盖映射

| TEST（`tests/cxx14/bitset/bitset_cxx14_linkage_test.cpp`） | 覆盖的 A/B 行 |
|---|---|
| `PublicAddressesMatchAcrossTus` | #45 #46 #47 #50 #51 #52 #53 #54（53 个地址逐项比对） |
| `ConstructorDefaultArgumentsAcrossTus` | #4 #5 #6 #7 |
| `SetResetFlipDefaultArgumentsAcrossTus` | #21 #22 #23 #24 #25 #26 |
| `ToStringDefaultArgumentsAcrossTus` | #30–#37 |
| `ConversionsAndOverflowAcrossTus` | #28 #29 |
| `StreamRoundTripAcrossTus` | #50 #51 |
| `FreeOperatorsHashAndFindAcrossTus` | #43 #44 #45 #46 #47 #52 #53 #54 |
| `ZeroWidthBoundaryAcrossTus` | #1 #8 #52 |

> 其余 A/B 行（#2–#3、#9–#20、#27、#38–#42、#48–#49、#55–#56）由既有 unit/cxx14 用例覆盖；本次 41 个新标记全部指向真实 A/B 行，`check_contract_refs.py` 校验 A/B 行 56 全覆盖。

### 13.4 真实验证（2026-12-23，worker `w118b-5`，独立路径 `/home/wpx/桌面/tmp/cxx14-119-build-w118b-5`，仓库 `ver119/integration@966ce70c`）

| 项 | 命令（要点） | 结果 |
|---|---|---|
| 新 2-TU 用例 g++/clang++ | `{g++,clang++} -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests -isystem third_party/googletest/include bitset_cxx14_linkage_test.cpp bitset_cxx14_linkage_test_tu2.cpp libgtest_main_{g,clang}_c++14.a libgtest_{g,clang}_c++14.a -pthread` | 两编译器编译 0 警告、**8/8 PASS** |
| 既有 cxx14 回归 | 全部 8 个 `*_test.cpp`（严格档，同上；linkage 链入 `_tu2.cpp`） | g++ **8 TU / 36 TEST PASS**；clang++ **8 TU / 36 TEST PASS** |
| C++98 单元全量 | 11 个 `tests/unit/bitset/*_test.cpp`，`-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests -Itests/unit/bitset -isystem third_party/googletest/include` + 自编 gtest C++98 库 | g++ **11 TU / 95 TEST PASS**；clang++ **11 TU / 95 TEST PASS** |
| 负向测试 | `python3 tools/run_negative_tests.py --repo . --module bitset --cxx g++`；`--cxx clang++` | **10/10 PASS**（g++ 15.2.0）、**10/10 PASS**（clang++ 22.1.2） |
| 纯度门禁 | `python3 tools/test_purity.py --repo . --module bitset --gate` | 16 项 FAIL 0 |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module bitset` | 5/5 PASS（A/B 行 56、B 边界 3、标记 **219 个/16 文件**；1.1.8 为 178/15） |
| 独立 CMake/Ninja 构建 + ctest | `cmake -S . -B …/cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`；`ninja -C …/cmake -j2` 仅 19 个 bitset 测试目标；`ctest --test-dir …/cmake -R bitset --output-on-failure -j2` | 配置 rc=0；构建 rc=0；**19/19 PASS**（`cxx14_module_bitset` 19、`cxx14_public` 19、`cxx14_std14` 8） |
| 多标准头检查 | 仅 include `bitset.hpp`，g++/clang++ × c++98/11/14/17/20，`-O2 -Wall -Wextra -Werror -pedantic-errors -c` | **10/10 PASS** |
| 2-TU 符号检查 | `nm -C` `bitset_cxx14_linkage_test_tu2.cpp.o` | 公开 `cxx14::*` 全 `W`（50）；`cxx14::*` 强 `T` 0；23 `T` 全为辅助 TU 自身；6 `t`、4 `V` |
| i386/64 2-TU ABI 探针 | `probe32/a.cpp` + `b.cpp` + `shared.hpp`，g++/clang++ × `-m32`/64 位严格档 | **4/4 exit 0**；`bad=0 ulong_ovf=1 ullong_ovf=1 roundtrip=1`；i386 `ptr=4 sizeof=12 alignof=4`、x86-64 `8/16/8` |

> 注：未跑三机矩阵、全量 `ctest`、`coverage_report.py`（本轮无库代码改动）、mutation、ASan；本轮以独立路径真实执行结果为准。`tests/negative/bitset/` 10 条与既有 8 条/新 2 条一致。

### 13.5 残留风险与边界

- 2-TU 地址相等是「同一实例化/同一内联函数跨 TU 合并」的实测证据；不同实例化（不同位宽/字符类型/流类型）不承诺地址相同（与 GCC/Itanium ABI 一致）。
- 辅助 TU `bitset_cxx14_linkage_test_tu2.cpp` 按 CMake 规则自动链接（`<stem>_test.cpp` + `<stem>_test_*.cpp`），不含 `TEST()`，不参与契约标记覆盖计数；其 297 行计入 cxx14 目录 TU 数但不计入 36 个 TEST。
- `to_ullong()` 返回 `detail::uint64_t` 与 `unsigned long long` 签名差异（B #29）、C++98 档仍提供 `to_ullong` 属历史既有边界；若未来为严格对齐 C++14 标准面而调整签名，需同步改契约行与 2-TU 探针。
- `-m32` 仅 2-TU ABI 探针实跑，未跑完整 `-m32` gtest 套件；未在 MSVC/GCC 6.4 实机/ARM 上运行。负向正则已实测 g++ 15.2 / Clang 22.1，其它编译器措辞由三机矩阵覆盖。

### 13.6 文件清单

- 库实现：无（`include/cxx14/bitset/**` 0 改动）。
- 新增测试：`tests/cxx14/bitset/bitset_cxx14_linkage_test.cpp`、`bitset_cxx14_linkage_test_tu2.cpp`、`bitset_cxx14_linkage_shared.hpp`；负向 `tests/negative/bitset/neg_bitset_npos_not_member.cpp`、`neg_bitset_find_next_requires_position.cpp`。
- 文档：本文件（§0/§3/§7 #12/§8/§13）；`docs/验证/1.1.9/bitset.md`。

## 15. 1.1.10 类型 / 成员 / 模板属性审查（task-248，worker w118b-5；契约 56 行不变）

### 15.1 审计口径与结论

1.1.10 复核范围：类型属性（聚合 / 标准布局 / 平凡 / 可析构 / 多态 / 抽象 / final / 字面 / 默认可构造 / 构造 / 赋值 / 转换）、数据成员与变量模板、类级 `final`（复用 1.1.7 配置）、模板属性（默认模板实参、显式实例化 / `extern template`、成员模板 / 偏特化 / 重载族与 SFINAE 边界）。基准：`third_party/gcc-6.4/`（`include/c++/6/bitset`）为唯一实现基准；宿主 std 仅作标准强制可观察语义补充（C++14 档 oracle；`x86_64` 与 `-m32` 两编译器）。

- **P0 = 0**：未发现需改库实现的标准属性 / 成员 / 模板缺陷；公开类型属性、布局、成员签名与模板族与 GCC 6.4 / 宿主 std 一致；1.1.8 / 1.1.9 既有边界（B1–B3、B#3/#29/#53/#54/#56）不变。
- **P1 = 0**：无新增 P1 缺陷。内部实现设施与 GCC 6.4 的三处差异（`_Base_bitset<0>::_M_getword` 非 const 可抛维持 1.1.5 漂移；`bitset::_M_do_sanitize()` 无 `noexcept`；`_Sanitize_val` 多 `CXX14_DETAIL_NOEXCEPT` 且 C++98 可用）与构造载体 `detail::uint64_t`（B#3）不影响公开面；不改库（避免为内部名破坏 1.1.5 / 1.1.6 口径），登记 §1.2 B4，测试锁定分类。
- **P2 = 3**：①新增正 / 负向测试（cxx14 1 个 6 TEST + 辅助 TU 1 个；C++98 unit 1 个 4 TEST；负向 4 条）；②契约同步（§0 / §1.2 B4 / §3 11–14 / §7 #13 / §8 / §15）；③本报告。
- 库实现 `include/cxx14/bitset/**` **0 改动**；未改共享平台头 / 其它模块；未新增公开 API / 宏 / 属性。

### 15.2 类型属性（A 类）

- **公开类型 13 组**（`bitset<0/1/8/32/33/63/64/65/100/128>`、`bitset<8>::reference`、`hash<bitset<8>>`、`hash<bitset<0>>`）对拍 24 项标准 trait + 聚合性（`__is_aggregate` 内建，**仅 scratch 探针**；C++14 无 `std::is_aggregate`；仓库测试不依赖该内建，非聚合由负向 #7 行为锁）：`g++ 15.2.0` / `clang++ 22.1.2` × `x86_64` / `-m32` 全 SAME（`probe_bitset` 13 行 `SAME`；报告 §4）。
  - 覆盖 trait：`is_standard_layout`、`is_trivial`、`is_trivially_copyable`、`is_trivially_destructible`、`is_empty`、`is_polymorphic`、`is_abstract`、`is_final`、`is_literal_type`、`is_default_constructible`、`is_copy_constructible`、`is_move_constructible`、`is_copy_assignable`、`is_move_assignable`、`is_destructible`、`is_nothrow_destructible`、`is_nothrow_move_constructible`、`is_constructible<C, unsigned long long>`、`is_convertible<unsigned long long, C>`、`is_convertible<C, bool>` 等（对拍基准为宿主 `std::bitset` / `std::hash`，逐项 SAME）。
  - `bitset`：非聚合（负向 #7 锁 `= {1UL, 2UL}` 不可编译）、非 final、非多态、非字面类型、非空（N≥1；`bitset<0>` 与 std 同为空类）、可默认构造 / 值构造 / 拷贝构造 / 拷贝赋值、不可移动构造 / 不可移动赋值（宿主 std 同）、可平凡析构；11 项 C++14 值构造/可转换矩阵与 std 全同（`probe_members`，`ref`：`def=0 copy=1 assignbool=1 assignref=1 convbool=1`）。
  - `reference`：非默认可构造（负向 #2 / 1.1.3 既有）、`reference(bitset&, size_t)` 私有（正测 `!is_constructible`；旧负向 #14 已删，见 §16）、非多态 / 非 final、可平凡析构、可转换 bool（与 std 同）。
  - `hash`：空类 1/1、默认可构造 / 拷贝 / 赋值、非多态 / 非 final；`hash<bitset<0>>` 为全特化（GCC 6.4 `bitset:1573` 同）。
- **布局（GCC 6.4 源基准，1.1.8 B1 延续）**：私有继承 `_Base_bitset<WORDS(N)>`；`x86_64`：`bitset<65>` size 16 / align 8，`reference` 16/8，`hash` 1/1；`-m32`：`bitset<65>` 12/4，`reference` 8/4，`hash` 1/1（与宿主 `std::bitset<65>` 的 16/8、12/4 一致；`m32probe` 4 档实跑）。
- **内部类型属性（与 GCC 6.4 源同构，供 B4 边界）**：`_Base_bitset<0>` triv=0 / 空 / 1/1；`_Base_bitset<1>` 8/8；`_Base_bitset<2>` 16/8（`x86_64`）；`_Sanitize<0>`/`<1>`、`_Sanitize_val<8>`/`<8,true>`/`<64>`/`<64,true>`/`<65>`、`__check_position<8>`/`<0>`、`__shift_position<8>`/`<0>` 均 triv=1 / 空 / 聚合 / 字面 / 1/1；`base_of<_Base_bitset<1>, bitset<8>>` 与 `base_of<_Base_bitset<2>, bitset<100>>` 均 true、`base_of` 非基类为 false。

### 15.3 数据成员 / 变量模板与成员访问（B 类）

- 公开头 **无 static / constexpr 数据成员、无变量模板、无命名空间级对象**；`grep -c static` = 42，全为静态成员函数 / 类内静态常量（与 1.1.8 记录一致）；存储由 `_Base_bitset<_Nw>::_M_w[_Nw]`（:137）与 `_Base_bitset<1>::_M_w`（:437）承担，`_Base_bitset<0>` 无数据成员（GCC 6.4 `:76`、`:375`、`:519-520` 同）。
- `bitset` 私有继承 `_Base_bitset<WORDS(N)>`（旧负向 #13 锁外部转换为 `_Base_bitset<1>*` 编译失败，1.1.11 删除；形状由正测与 §16 锁）；`reference` 数据成员 `_M_wp`/`_M_bpos` 私有、`reference(bitset&, size_t)` 私有（旧负向 #14 已删；正测 `!is_constructible` 锁）；`bitset` 含 `friend struct hash`（C++11+ 与 C++98 均友元；GCC 6.4 C++14 同；C++98 的 `hash` 为本项目扩展，见 #52）。
- 成员类型与签名对拍：`bitset<8>::reference`、`size()/all()/to_ulong()/test()` 成员指针类型与 std 同；`to_ullong()` 返回 `detail::uint64_t` 与 std `unsigned long long` 不同型（成员指针 `to_ullong` ours=0 / std=1；B #29 既有边界，1.1.10 不调整，`to_string` 返回类型 `std::string`/`std::wstring` 两编译器一致）。

### 15.4 模板属性（C++14 显式实例化 / `extern template` / 偏特化 / 默认实参）

- `bitset<_Nb>` 的 `_Nb` **无默认实参**（负向 #8 锁 `bitset<>`）；`_Sanitize_val<_Nb, bool = (_Nb < 64)>` 默认实参（:707）与偏特化、`_Sanitize<0>`/`__check_position<0>`/`__shift_position<0>` 全特化（内部）保留，正向用例覆盖。
- `to_string` 8 重载族与 GCC 6.4 `bitset:1189-1248` 同形：6 个模板（`<CharT,Traits,Alloc>`、`<CharT,Traits>`、`<CharT>` × 无参 / `(zero, one='1')`）+ 2 个非模板 `char` 重载；`const char*`/`const wchar_t*` 调用无歧义；`to_string()` 无参调用直选非模板 `std::string` 版本；wchar_t 走模板推导（`probe_inst2` 两编译器 PASS）。
- `extern template` / 显式实例化（C++14）：主 TU 对 `bitset<65>`、`hash<bitset<65>>`、`_Base_bitset<2>`、`_Sanitize_val<8>`、`_Sanitize_val<64>`、`to_string<wchar_t, char_traits<wchar_t>, allocator<wchar_t>>()`、`to_string<wchar_t, char_traits<wchar_t>>()`、`to_string<wchar_t>()` 声明 `extern template`，TU2 给出显式实例化定义；链接后地址跨 TU 相等（`nm` 弱 `W cxx14::` 87/84 个，强 `T cxx14::` 0 个）；`hash<bitset<0>>` 为全特化，不可显式实例化（设计边界，未纳测试）；C++98 无 `extern template`（B）。
- 重载族 / SFINAE：`bitset` 的 string/char*/char array 构造族与 `to_string` 族在 C++98/C++14 两档同形；`_CharT` 推导对 `cxx14::detail::uint64_t` 值构造与 `unsigned long long` 无歧义（b2 既有）。

### 15.5 内部助手与既有漂移（B4）

- `_Base_bitset<0>::_M_getword(size_t)` 非 const（:605-609）无 `noexcept`、抛 `__throw_out_of_range`；GCC 6.4:557 标 `_GLIBCXX_NOEXCEPT` 却在体内抛；`_M_getword(size_t) const` 两者均返回 0 / 无抛。`noexcept(_Base_bitset<0>()._M_getword(0))` ours=false / GCC=true 为唯一差异；1.1.5 §4.2 P2-1 已定保持可抛，1.1.10 不重开；`_Unchecked_set/reset/flip/test` 在 `bitset<0>` 上 ours 与 GCC 6.4 均标 `noexcept` → 公开越界行为一致（terminate）。
- `bitset::_M_do_sanitize()`（private，:758）无 `noexcept`；GCC 6.4:775 有；仅由 `set/reset/flip/<<=/>>=` 等已标 `noexcept` 的公开函数调用，外部不可命名 → 无公开可观察差异。
- `_Sanitize_val`（:707-723）在 C++98 档也定义（GCC 6.4:667-683 仅 C++11+），因 64 位值构造与 `bitset<65>` 高半字需要全档实现；`_Sanitize_val::_S_do_sanitize_val` 标 `CXX14_DETAIL_NOEXCEPT`（C++98 展开空），GCC 6.4 无 `noexcept`；属 1.1.5 “内部同源助手同标”口径延续。
- `_Base_bitset` 值构造载体 `detail::uint64_t`（GCC 6.4 C++98 `unsigned long` / C++11+ `unsigned long long`）为 B#3 既有；公开 `bitset(detail::uint64_t)` 在 `noexcept` 与值构造语义上与 std 值构造矩阵对拍一致（`probe_members`）。

### 15.6 测试 / 负向 / 契约对照

- 新增 `tests/cxx14/bitset/bitset_cxx14_type_member_template_test.cpp`（834 行，6 TEST）+ `bitset_cxx14_type_member_template_test_tu2.cpp`（78 行，辅助 TU；CMake 按 `<stem>_test.cpp` + `<stem>_test_*.cpp` 自动链接）：`PublicTypeTraitsFollowGcc64Baseline`（13 组 × 24 项标准 trait；测试不依赖 `__is_aggregate`，非聚合由负向 #11 锁）、`MemberTypesCvQualificationAndSignatures`（成员类型 / 成员指针 / cv 限定）、`PartialSpecializationsAndDefaultsResolve`（`_Sanitize_val` 默认实参与全/偏特化、`_Base_bitset` 存储）、`InternalHelperNoexceptClassificationLocked`（B4）、`ExplicitInstantiationLinksAcrossTus`（`extern template` + TU2 地址一致）、`TemplateOverloadFamilyAndSfinaeBoundaries`（`to_string` 8 重载族、构造族 SFINAE/偏序）；契约标记 `bitset:1`、`:2`、`:3`、`:52`。
- 新增 `tests/unit/bitset/type_member_test.cpp`（334 行，c++98 档 4 TEST）：`PublicTypeTraitsFollowGcc64BaselineInCxx98Mode`（cxx14 自有 trait 对拍；C++98 无 `is_final`/`is_literal_type`，亦无聚合 trait）、`TemplateDefaultsAndPartialSpecializationsInCxx98Mode`（`_Sanitize_val`/`to_string`）、`InternalTypeMembersAndRuntimeShape`（`_Base_bitset` 存储/运行期 `bitset<65>` 高半字、`to_ullong`）、`HashAndMemberSignaturesInCxx98Mode`（`hash`/成员签名；C++98 无 `long long` 载体说明）。
- 新增负向 4 条（`tests/negative/bitset/`）：#11 `neg_bitset_not_aggregate_cxx14.cpp`（`NEG-STD: c++14`，`bitset<8> b = {1UL, 2UL};`）、#12 `neg_bitset_template_argument_required.cpp`、#13 `neg_bitset_base_is_private.cpp`、#14 `neg_bitset_reference_private_ctor.cpp`（§3 表；1.1.11 修订后 #7/#8 保留、旧 #13/#14 删除，见 §16）。
- 契约同步：§0 计数 / 完成状态、§1.2 B4、§3 负向 10→14、§7 #13、§8 1.1.10 清单、§15（本节）；§1 接口 56 行不变。
- 既有覆盖复用：1.1.8 `bitset_cxx14_align_attr_tls_test.cpp`（布局/对齐/属性 0 消费/TLS）、1.1.7 `virtual_final`（非多态/非 final/`hash`）、1.1.6 `constexpr`、1.1.9 `linkage`（2-TU / 32 个 A/B 行 / 默认实参）、1.1.5 `noexcept`。

### 15.7 验证（真实执行；本机 Linux `x86_64`，g++ 15.2.0 / clang++ 22.1.2 / cmake 4.2.3，2026-12-24）

| 项 | 命令 | 结果 |
|---|---|---|
| 新 C++14 测试 | `g++`/`clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include`（+ `src/libs.cpp`、gtest 静态库、`_tu2.cpp` 辅助 TU） | 6 TEST × 2 编译器 全 PASS（0 告警） |
| 全量 bitset C++14 | 9 个测试 TU（42 TEST）上述严格档两编译器 | 9/9 二进制 rc=0；42/42 两编译器 PASS（含新增 6） |
| C++98 单元 | `g++`/`clang++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`，`tests/unit/bitset` 12 TU（99 TEST） | 12/12 二进制 rc=0；99/99 两编译器 PASS（含新增 4） |
| 负向 | `python3 tools/run_negative_tests.py --repo . --module bitset --cxx g++`；`--cxx clang++` | 均 `14 项，FAIL 0 项`（新增 4 条计入） |
| 契约 | `python3 tools/check_contract_refs.py --repo . --module bitset` | 5/5 PASS；A/B 56 行、B 边界 4 行、标记 223 个 / 17 文件 |
| 纯度 | `python3 tools/test_purity.py --repo . --module bitset --gate` | 16/16 PASS（R1–R16 违规 0） |
| 测试 include | `python3 tools/check_test_includes.py --repo .` | PASS（1613 条 cxx14 include，允许 21 个头，0 detail；集成后复跑） |
| 独立 CMake/Ninja | `cmake -S . -B /home/wpx/桌面/tmp/cxx14-1110-build-w118b-5/cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`；`ninja -C … -j2 <bitset 21 targets>`；`ctest --test-dir … -R bitset -j2` | configure rc=0；build rc=0（46 步）；`ctest` **21/21 PASS**（0.09 s；module_bitset=21、public=21、std14=9） |
| 头矩阵 | 仅 include `bitset.hpp`，g++/clang++ × c++98/11/14/17/20 `-O2 -Werror -pedantic-errors -c` | 10/10 rc=0 |
| 属性对拍探针 | `/home/wpx/桌面/tmp/cxx14-1110-probe-w118b-5/probe_bitset_*`、`probe_members_*` | 13 组公开类型 13 行 `SAME`；成员/noexcept 28 行 `SAME`（两编译器输出逐行一致） |
| x64/`-m32` 探针 | `bitset_tmt/m32probe.cpp`，g++/clang++ × x64/`-m32` `-std=c++14` 严格档 | 4/4 build+run rc=0；尺寸见 §15.2 |
| 显式实例化符号 | `nm -C bitset_cxx14_type_member_template_test_tu2.o` | 弱 `W cxx14::` 87（g++）/ 84（clang++）；强 `T cxx14::` 0 |
| 许可头 | `python3 tools/check_license_headers.py --repo .` | `total=1290 derived=68 self=1222 bad=0`（集成后复跑） |

未执行声明：未在 MSVC / Windows（LLP64）实机或交叉编译运行；未在 GCC 6.4 / 4.4–5.4 / macOS / ARM 实机运行；`-m32` 仅跑属性/ABI 探针，未跑完整 `-m32` gtest 套件；C++17/20 仅头矩阵编译，未跑完整套件；未跑覆盖率 gate（1.1.10 未要求新增库实现行）；未做三机矩阵（按计划留待打 tag 前）。

### 15.8 残余风险

- 内部 `_Base_bitset<0>::_M_getword` 的 `noexcept` 漂移（1.1.5 P2-1）与 `_M_do_sanitize`/`_Sanitize_val` 的内部属性差异仅对直接命名内部类型的代码可见；若未来要求内部设施与 GCC 6.4 逐字节一致，需同步 1.1.5/1.1.6 口径与契约 B4。
- `to_ullong` 返回型（B#29）与 `bitset(detail::uint64_t)` 载体（B#3）为既有边界，1.1.10 未改；若未来对齐 C++14 签名需同步 2-TU 探针与契约行。
- 显式实例化测试依赖 Itanium 弱符号跨 TU 合并（两编译器 x86_64 实测）；MSVC 强符号/COMDAT 行为未验证（属于平台矩阵缺口）。
- 宿主 std 的 `std::is_literal_type` 在 C++17 起被弃用（1.1.10 探针在 C++14 严格档两编译器无告警）；后续标准升级需改探针。

### 15.9 文件清单

- 库实现：无（`include/cxx14/bitset/**` 0 改动）。
- 新增测试：`tests/cxx14/bitset/bitset_cxx14_type_member_template_test.cpp`、`bitset_cxx14_type_member_template_test_tu2.cpp`；`tests/unit/bitset/type_member_test.cpp`；负向 `tests/negative/bitset/neg_bitset_not_aggregate_cxx14.cpp`、`neg_bitset_template_argument_required.cpp`、`neg_bitset_base_is_private.cpp`、`neg_bitset_reference_private_ctor.cpp`。
- 文档：本文件（§0 / §1.2 B4 / §3 / §7 #13 / §8 / §15）；`docs/验证/1.1.10/bitset.md`。
- 1.1.11 负向修订：保留/改写 8 条、删除旧 #6/#7/#8/#10/#13/#14，详见 §16；库实现与正测 0 改动。

## 16. 1.1.11 负向测试修订（task-270，worker w118b-5；库实现与正测 0 改动）

### 16.1 口径与结论

- 依据 `docs/1.1.11计划书.md` §3 与 `docs/验证/1.1.11/README.md` 口径：**N1**=C++14 标准明确禁止/ill-formed/deleted/无匹配（保留并补 C++14 依据）；**N2**=C++98 语言边界/C++11+ 设施不提供（保留并登记 B/C + 替代写法）；**N3**=实现假设/内部细节/实现形状（删除或改写，本轮 N3 清零）。
- 1.1.10 基线 14 条负向分类结果：**N1 = 8、N2 = 0、N3 = 6**。保留 8 条并补 C++14 依据/锚点/诊断（旧 #1–#5、#9、#11、#12，现编号 #1–#8）；删除 6 条 N3（旧 #6/#7/#8/#10/#13/#14）。**N3 清零**。
- 未发现“负向误锁 C++14 必须支持的接口”：8 条保留项均属 `[bitset]`/`[bitset.cons]`/`[bitset.members]`/`[bitset.reference]`/`[expr.dynamic.cast]/6`/`[member.functions]/1`/`[dcl.init.aggr]/1` 的强制约束，GCC 6.4 与宿主 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14` 均同样拒绝；6 条删除项锁的是本库实现形状（布局/对齐/内部类/私有 ctor/SGI 扩展缺省参数），由既有正测与 §1.2 B1、§7 #6/#12/#13 承接。
- 库实现 `include/cxx14/bitset/**` 与既有正测 **0 改动**（未删正测断言、未放宽 NEG-EXPECT 匹配）；仅 `tests/negative/bitset/`、本契约、`docs/验证/1.1.11/bitset.md` 变更。P0=0、P1=0、P2=2（契约/报告）。

### 16.2 逐条处置（旧编号 → 现行编号）

| 旧 # | 文件 | 分类 | 处置 | C++14 依据 / 证据 |
|---|---|---|---|---|
| 1 | `neg_bitset_implicit_charptr.cpp` | N1 | 保留 → 现行 #1；补 `NEG-STD: c++14` 与依据 | `[bitset.cons]` `explicit bitset(const charT*, ...)`；GCC 6.4 `bitset:937-938`；宿主 g++ `conversion from 'const char [9]' to non-scalar type`、clang++ `no viable conversion`；`[over.match.copy]`/`[dcl.init]/17` |
| 2 | `neg_bitset_reference_default_ctor.cpp` | N1 | 保留 → 现行 #2；补 `NEG-STD: c++14` 与依据 | `[bitset.reference]` 公开成员无默认构造；`[member.functions]/1`；GCC 6.4 `bitset:806-807`（`reference();` 位于 `private:`）；宿主 `no matching function for call to ... reference::reference()` / `no matching constructor for initialization` |
| 3 | `neg_bitset_assign_charptr.cpp` | N1 | 保留 → 现行 #3；补 `NEG-STD: c++14` 与依据 | `[bitset.members]` 无 `operator=(const CharT*)`（GCC 6.4 bitset 仅隐式拷贝赋值，`operator=` 仅命中 reference `:820/:831` 与 `operator==:1298`）；宿主 `no match for 'operator='` / `no viable overloaded '='` |
| 4 | `neg_bitset_not_polymorphic.cpp` | N1 | 保留 → 现行 #4；补依据 | `[bitset]` 无虚成员；`[member.functions]/1`；`[expr.dynamic.cast]/6`；GCC 6.4 `bitset:746-748` 仅私有继承 `_Base_bitset`；宿主 g++/clang++ `source type is not polymorphic` / `is not polymorphic` |
| 5 | `neg_bitset_reference_not_polymorphic.cpp` | N1 | 保留 → 现行 #5；补依据 | `[bitset.reference]` 位代理非多态；同 #4；GCC 6.4 `bitset:798-806`（仅 `_M_wp`/`_M_bpos` + 非虚成员）；宿主同拒 |
| 6 | `neg_bitset_align_not_weaker_than_word.cpp` | N3 | **删除** | 布局/对齐形状非标准可观察语义，属 §1.2 B1；由正测 `bitset_cxx14_align_attr_tls_test.cpp:TEST(BitsetCxx14AlignAttrTls, LayoutAndAlignmentMatchGcc64Baseline)` 锁 GCC 6.4 形状 |
| 7 | `neg_bitset_not_overaligned.cpp` | N3 | **删除** | over-aligned 属实现边界（§1.2 B1 / §7 #11），非 C++14 拒绝项；由正测 `ReferenceAndHashLayoutFollowGcc64Baseline`、`AlignasAlignedStorageAndOperatorNewKeepAlignment` 锁 |
| 8 | `neg_bitset_reference_align_not_weaker_than_pointer.cpp` | N3 | **删除** | 代理布局形状同 #6；由正测 `ReferenceAndHashLayoutFollowGcc64Baseline` 锁 |
| 9 | `neg_bitset_npos_not_member.cpp` | N1 | 保留 → 现行 #6；补依据 | `[bitset]` 无 `npos` 静态成员；`[member.functions]/1`（不允许新增静态数据成员）；GCC 6.4 bitset 全文无 `npos`；宿主 `'npos' is not a member of 'std::bitset<8>'` / `no member named 'npos'` |
| 10 | `neg_bitset_find_next_requires_position.cpp` | N3 | **删除** | `_Find_next(size_t)` 为 SGI 扩展（非 C++14 标准接口）；缺省参数形状属扩展签名而非标准拒绝项，由 §1.2 + §7 #5 说明与正测 `unit/bitset/bitset_members_test.cpp:TEST(BitsetMembers, FindNext)` 锁 |
| 11 | `neg_bitset_not_aggregate_cxx14.cpp` | N1 | 保留 → 现行 #7；补依据 | `[bitset.cons]` 用户提供构造 + `[dcl.init.aggr]/1`；GCC 6.4 `bitset:746-752` 私有继承/`private:` 成员 + `:861/:866` 用户声明构造；宿主 `could not convert '{1, 2}' ... to 'std::bitset<8>'` / `no matching constructor` |
| 12 | `neg_bitset_template_argument_required.cpp` | N1 | 保留 → 现行 #8；补依据 | `[bitset]` `template<size_t N> class bitset` 形参无默认实参；GCC 6.4 `bitset:746-748`；宿主 `wrong number of template arguments (0, should be 1)` / `too few template arguments` |
| 13 | `neg_bitset_base_is_private.cpp` | N3 | **删除** | 私有基类 `_Base_bitset` 为实现继承形状（§1.2 B1 / §7 #13），非标准接口；由正测类型属性/成员访问锁 |
| 14 | `neg_bitset_reference_private_ctor.cpp` | N3 | **删除** | `reference(bitset&, size_t)` 私有属 1.1.3 P0 实现形状（GCC 6.4 `bitset:809-814` 历史 public、宿主 private）；由正测 `!is_constructible<reference,...>` 与 §15.3 锁 |

### 16.3 删除清单与正测/边界承接（N3 清零）

- 删除 6 个文件（`tests/negative/bitset/`）：`neg_bitset_align_not_weaker_than_word.cpp`、`neg_bitset_not_overaligned.cpp`、`neg_bitset_reference_align_not_weaker_than_pointer.cpp`、`neg_bitset_find_next_requires_position.cpp`、`neg_bitset_base_is_private.cpp`、`neg_bitset_reference_private_ctor.cpp`；目录 14 → 8。
- 承接（库/正测零改动，均为既有测试）：
  - 对齐/布局（旧 #6/#7/#8/#13）：`tests/cxx14/bitset/bitset_cxx14_align_attr_tls_test.cpp`（`LayoutAndAlignmentMatchGcc64Baseline`、`ReferenceAndHashLayoutFollowGcc64Baseline`、`AlignasAlignedStorageAndOperatorNewKeepAlignment`）与 §1.2 B1；`bitset_cxx14_type_member_template_test.cpp` 的 `PublicTypeTraitsFollowGcc64Baseline`/`MemberTypesCvQualificationAndSignatures`。
  - `_Find_next`（旧 #10）：§1.2 B1、§7 #5 与 `tests/unit/bitset/bitset_members_test.cpp:TEST(BitsetMembers, FindNext)`、`tests/cxx14/bitset/bitset_cxx14_linkage_test.cpp` 的 `_Find_*` 地址/默认实参核对。
  - `reference` 私有构造（旧 #14）：`tests/cxx14/bitset/bitset_cxx14_special_members_test.cpp`（`!is_constructible<reference,...>`，1.1.3 P0）与 §15.3。

### 16.4 真实验证（2026-12-24，本机 Linux x86_64，g++ 15.2.0 / clang++ 22.1.2，仓库 `ver1111/integration@40de7fe5`）

| 项 | 命令 | 结果 |
|---|---|---|
| 负向（8 条） | `python3 tools/run_negative_tests.py --repo . --module bitset --cxx g++`；`--cxx clang++` | 均 **8 项，FAIL 0 项**（PASS 8/8）；8 条均带 `NEG-STD: c++14` |
| 负向 N1 依据探针 | `/home/wpx/桌面/tmp/cxx14-1111-probe-w118b-5/bitset_neg_evidence/host_diag.cpp`，g++/clang++ `-std=c++14 -fsyntax-only` | 8 种用法在宿主 `std::bitset` 均报错（日志 `host_diag.log`），与保留 8 条一致 |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module bitset` | **5/5 PASS**；A/B 接口 56 行、B 边界 4 行、标记 **223 个 / 17 文件**（负向文件不参与标记计数，数目不变） |
| 纯度 | `python3 tools/test_purity.py --repo . --module bitset --gate` | **16/16 PASS**（R1–R16 违规 0） |
| 测试 include / 许可 | `python3 tools/check_test_includes.py --repo .`；`python3 tools/check_license_headers.py --repo .` | include PASS（1603 条 cxx14 include，0 detail）；license `total=1280 derived=68 self=1212 bad=0` |
| 全量 ctest（当前树增量重建） | `/home/wpx/桌面/tmp/cxx14-1111-build-w118b-5`：`ninja -C cmake -j2`；`ctest --test-dir cmake -j2` | 构建 **RC=0**（增量 2/2，仅他模块 functional 测试重编）；`ctest` **509/509 PASS**（5.09 s）；bitset 模块 **21/21 PASS** |
| 单跑 bitset ctest | `ctest --test-dir cmake -R bitset -j2` | **21/21 PASS**（0.07 s；`cxx14_module_bitset=21`、`cxx14_public=21`、`cxx14_std14=9`） |
| 差异卫生 | `git diff --check -- tests/negative/bitset docs/test-contract/bitset.md` | rc=0；`git diff -- include/cxx14/bitset` 为空；既有正测无改动 |

未执行声明：未跑三机矩阵（打 tag 前统一执行）；未在 MSVC/Windows、GCC 6.4/4.4–5.4、macOS、ARM 实机运行；`-m32` 仅继承 1.1.8/1.1.9/1.1.10 探针，未跑完整 `-m32` gtest；未跑 mutation/ASan/覆盖率 gate（库源码未改）；未改共享 `docs/test-contract/cxx14.md`（本模块无增量）、未改 `docs/验证/1.1.11/README.md`（由 lead/README 维护者回填）。

### 16.5 文件清单

- 库实现：无（`include/cxx14/bitset/**` 0 改动）。
- 负向：`tests/negative/bitset/` 8 条保留并改写注释（`neg_bitset_implicit_charptr.cpp`、`neg_bitset_reference_default_ctor.cpp`、`neg_bitset_assign_charptr.cpp`、`neg_bitset_not_polymorphic.cpp`、`neg_bitset_reference_not_polymorphic.cpp`、`neg_bitset_npos_not_member.cpp`、`neg_bitset_not_aggregate_cxx14.cpp`、`neg_bitset_template_argument_required.cpp`）；删除 6 条（见 §16.3）。
- 文档：本文件（§0/§1.2 B1/§3/§7 #12/#13/§8/§15/§16）；`docs/验证/1.1.11/bitset.md`。
