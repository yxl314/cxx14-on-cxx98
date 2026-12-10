# iterator 模块测试契约（[iterator] 24.2/24.4/24.5/24.6/24.7）

> 测试体系同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；§2/§4/§5 历史 oracle/mutation/覆盖率叙述已改为存档。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `iterator`（聚合头 `#include <cxx14/iterator/iterator.hpp>`；**单头模块**） |
| 公开头文件 | `include/cxx14/iterator/iterator.hpp`（1830 行）；共 **1** 个公开头（排除 `detail/`；合计 1830 行） |
| 标准依据 | [iterator] 24：24.2 迭代器要求/标签、24.4 工具（traits/distance/advance/next/prev）、24.5 预定义迭代器（reverse/insert/move/stream/streambuf）、24.6 流迭代器、24.7 range access |
| 测试目录 | `tests/unit/iterator/`（7 个 TU / 32 个 TEST）；`tests/negative/iterator/`（6 条负向用例）；跨模块断言见 `tests/integration/` |
| 契约维护 | 本轮测试重写同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`） |
| 完成状态 | **本轮测试重写交付**：契约 38 行（A 32 / B 3 / C 2 / D 1）；`tests/unit/iterator/` 7 个 TU / 32 TEST；负向 6 条；契约对账 `python3 tools/check_contract_refs.py --repo . --module iterator`（以命令输出为准）；覆盖率以 `tools/coverage_report.py --module iterator --gate` 输出为准 |

**A/B/C/D 计数**：A 类 32 行、B 类 3 行、C 类 2 行、D 类 1 行（共 38 行）。

## 1. 接口契约表

> A = 语义等价；B = 有边界近似（边界已写并测）；C = C++98 不可诚实模拟/超出 C++14 目标（显式不提供，负向证明）；D = 已废弃/移除（不提供，负向证明）。
> 同族重载（`[,pred]` 不存在于本模块；`const`/非 const、不同构造形态）在同行覆盖两形态。

| # | 接口签名 | A/B/C/D | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | `input_iterator_tag / output_iterator_tag` | A | [iterator.tags] 24.2.1 | 5 个类别标签类型；output 独立、input 为层次根 | 空标记类型；派生关系见下 | 不抛 | O(1) | `unit/iterator/traits_test.cpp:TEST(IteratorTraits, TagHierarchyAndOutputIndependence)` | `[x]` |
| 2 | `forward_iterator_tag : input_iterator_tag` | A | [iterator.tags] | 前向标签派生自 input；可隐式向上转换 | 派生→基类转换可观察（tag_kind 重载） | 不抛 | O(1) | `unit/iterator/traits_test.cpp:TEST(IteratorTraits, TagHierarchyAndOutputIndependence)` | `[x]` |
| 3 | `bidirectional_iterator_tag : forward_iterator_tag` | A | [iterator.tags] | 双向派生自 forward | 同上 | 不抛 | O(1) | `unit/iterator/traits_test.cpp:TEST(IteratorTraits, TagHierarchyAndOutputIndependence)` | `[x]` |
| 4 | `random_access_iterator_tag : bidirectional_iterator_tag` | A | [iterator.tags] | 随机访问派生自双向 | 同上 | 不抛 | O(1) | `unit/iterator/traits_test.cpp:TEST(IteratorTraits, TagHierarchyAndOutputIndependence)` | `[x]` |
| 5 | `cxx14::iterator 基类（Common iterator class）` | D | [iterator.tags]（C++17 废弃/C++20 移除） | C++17 废弃 API 不实现不转发（P6 红线） | 负向证明入口不存在 | — | — | negative/iterator/neg_iterator_base_not_provided.cpp | `[x]` |
| 6 | `iterator_traits<_Iterator> 通用转发` | A | [iterator.traits]/1 | 原样转发五件套 typedef（category/value_type/difference_type/pointer/reference） | **B 边界（P4）**：C++14 DR2408 SFINAE-friendly 版本无法用 C++98 alias-template 表达，按 GCC C++98 回退结构直接转发；缺成员迭代器实例化时硬错误而非 SFINAE 静默（负向锁定） | 不抛 | O(1) | `unit/iterator/traits_test.cpp:TEST(IteratorTraits, CustomIteratorForwarding)` | `[x]` |
| 7 | `iterator_traits<T*> 指针偏特化` | A | [iterator.traits]/2 | category=random_access；value_type=T；difference_type=ptrdiff_t；pointer=T*；reference=T& | const 指针单独偏特化；cv 组合见 const 行 | 不抛 | O(1) | `unit/iterator/traits_test.cpp:TEST(IteratorTraits, PointerSpecialization)` | `[x]` |
| 8 | `iterator_traits<const T*> const 指针偏特化` | A | [iterator.traits]/2 | value_type=T（去 const）；reference=const T&；pointer=const T* | — | 不抛 | O(1) | `unit/iterator/traits_test.cpp:TEST(IteratorTraits, ConstPointerSpecialization)` | `[x]` |
| 9 | `distance(first,last)` | A | [iterator.operations]/4-6 | 返回 n 使 first+n==last；random_access O(1) 用 -，其它逐次 ++/-- | 4 类 tag 最优路径计次：input=5 次 ++、bidi=5 次、random=1 次 -；指针偏特化直接相减；宿主 std 迭代器经 tag 归一可用（BUG-ITERATOR-001 修复） | 迭代器操作异常透传 | O(1)（random）/O(n)（其它） | `unit/iterator/distance_advance_test.cpp:TEST(DistanceAdvance, DistanceUsesOptimalPathPerCategory)` | `[x]` |
| 10 | `advance(i,n)` | A | [iterator.operations]/7-9 | 按类别最优前进：random += n、bidi 正负 ++/--、input ++；n 可负（bidi/random） | 计次：random=1 次 +=、input=4 次 ++、bidi 负向 3 次 --；宿主 std::istream_iterator/istreambuf_iterator/vector/list 可用（P1 修复） | 迭代器操作异常透传 | O(1)（random）/O(\|n\|)（其它） | `unit/iterator/distance_advance_test.cpp:TEST(DistanceAdvance, AdvanceUsesOptimalPathPerCategory)` | `[x]` |
| 11 | `next(x,n=1) / prev(x,n=1)` | A | [iterator.operations]/10-11 | 返回前进/后退 n 的副本，不修改实参 | 默认 n=1；负 n（prev 内部 advance(-n)）；宿主 std 迭代器可用 | 迭代器操作异常透传 | O(1)/O(\|n\|) | `unit/iterator/distance_advance_test.cpp:TEST(DistanceAdvance, NextPrevDefaultsAndExpressions)` | `[x]` |
| 12 | `reverse_iterator<Iterator> 类型/构造/base()` | A | [reverse.iterator]/1-2 | 适配器反向遍历；base() 返回底层迭代器；默认/显式/拷贝/跨类型转换构造 | 默认构造值为 0 指针；跨 const 转换可用；五件套 = 底层 traits 映射；**底层为宿主 std 迭代器时 `iterator_category` 仍是宿主 std tag（#36 推论，见 §6-10）** | 不抛 | O(1) | `unit/iterator/reverse_iterator_test.cpp:TEST(ReverseIterator, TypedefsAndConstruction)` | `[x]` |
| 13 | `reverse_iterator::operator*` | A | [reverse.iterator]/3 | *r == *(base()-1)；要求 base 可递减 | 不缓存（GCC 语义 PR51823）；[n] 等价 *(r+n) | 解引用异常透传 | O(1) | `unit/iterator/reverse_iterator_test.cpp:TEST(ReverseIterator, DereferenceAndArithmetic)` | `[x]` |
| 14 | `reverse_iterator::operator->` | A | [reverse.iterator]（DR 2188/LWG 1052） | 返回元素真实地址，必须绕过用户重载 operator& | BUG-ITERATOR-002 回归三形态：proxy 地址/返回 0/仅 const operator& 均取真实地址；**代理引用边界（B/P3）**：`operator*` 返回代理值类型且自定义 `operator->` 的迭代器，C++14 `&(operator*())` 语义无法取临时地址（实例化硬错误；现代 libstdc++ `_S_to_pointer` 才支持）→ 负向 #4 锁定 | 不抛 | O(1) | `unit/iterator/reverse_iterator_test.cpp:TEST(ReverseIterator, OperatorArrowUsesAddressof)` | `[x]` |
| 15 | `reverse_iterator ++/--/+/+=/-/-=/[]` | A | [reverse.iterator]/3 | 方向相反的算术；r+n 底层 -n；r[n]=*(r+n) | n 任意正负；r-2 底层 +2 | 不抛 | O(1) | `unit/iterator/reverse_iterator_test.cpp:TEST(ReverseIterator, DereferenceAndArithmetic)` | `[x]` |
| 16 | `reverse_iterator 比较/差（含跨 const）` | A | [reverse.iterator]/3 | 迭代器方向反转：base 越大迭代器越小；==/!=/</>/<=/>= 与 x-y 语义按 [reverse.iterator] 表 | 跨 const 比较/差；混合类型 operator+ 左侧消费 | 不抛 | O(1) | `unit/iterator/reverse_iterator_test.cpp:TEST(ReverseIterator, DereferenceAndArithmetic)` | `[x]` |
| 17 | `make_reverse_iterator(i)（C++14）` | A | [reverse.iterator]/DR2285 | 返回 reverse_iterator<Iterator>(i) | — | 不抛 | O(1) | `unit/iterator/reverse_iterator_test.cpp:TEST(ReverseIterator, DereferenceAndArithmetic)` | `[x]` |
| 18 | `back_insert_iterator / back_inserter` | A | [back.insert.iterator] 24.5.2 | output iterator，operator= 调 push_back；* 和 ++ 返回自身 | 五件套：value_type/difference_type/pointer/reference=void、category=output；容器地址绕过重载 operator&；tag 载体移动赋值（B：C++14 T&& 的 C++98 载体） | 容器操作异常透传 | O(1)/次 | `unit/iterator/insert_iterators_test.cpp:TEST(InsertIterators, BackInserterWrites)` | `[x]` |
| 19 | `front_insert_iterator / front_inserter` | A | [front.insert.iterator] 24.5.3 | output iterator，operator= 调 push_front | 同上；顺序反转验证 | 同上 | O(1)/次 | `unit/iterator/insert_iterators_test.cpp:TEST(InsertIterators, FrontInserterWrites)` | `[x]` |
| 20 | `insert_iterator / inserter(cont,it)` | A | [insert.iterator] 24.5.4 | output iterator，operator= 在固定位置 insert 并推进内部迭代器 | 连续插入保持顺序；容器地址 addressof；tag 载体移动赋值（B） | 同上 | O(1)/次（容器决定） | `unit/iterator/insert_iterators_test.cpp:TEST(InsertIterators, InsertInserterWrites)` | `[x]` |
| 21 | `move_iterator<Iterator> 类型/base/构造/算术/比较` | A（B：reference 载体） | [move.iterator] 24.5.5 | 解引用返回移动形态：普通迭代器 类→tag<T>、非类→T；proxy 迭代器原样保留底层 reference；pointer=底层迭代器 | **B 边界（BUG-ITERATOR-004 回归）**：reference 以底层 reference 为判据（C++14 conditional 语义）；tag<T> 是 C++98 载体替代 T&& | tag 移动构造异常透传 | O(1) | `unit/iterator/move_iterator_test.cpp:TEST(MoveIterator, TypedefsAndConstruction)`；`unit/iterator/move_iterator_test.cpp:TEST(MoveIterator, TagMoveSemantics)`；`unit/iterator/move_iterator_test.cpp:TEST(MoveIterator, ProxyReferencePreserved)`；`unit/iterator/move_iterator_test.cpp:TEST(MoveIterator, ComparisonsSameAndCrossType)` | `[x]` |
| 22 | `move_iterator<const 类*>::reference 边界` | B | [move.iterator]（文档化边界） | const 类指针的 reference 仍映射 tag<Counted>（判据 value_type 去 cv）；解引用消费不承诺 | fix_iterator 报告§未解决2 如实保留；类型层面锁定，未伪造成负向用例 | — | O(1) | `unit/iterator/move_iterator_test.cpp:TEST(MoveIterator, MakeMoveIteratorAndKnownBoundary)` | `[x]` |
| 23 | `make_move_iterator(i)` | A | [move.iterator] | 返回 move_iterator<Iterator>(i) | — | 不抛 | O(1) | `unit/iterator/move_iterator_test.cpp:TEST(MoveIterator, MakeMoveIteratorAndKnownBoundary)` | `[x]` |
| 24 | `istream_iterator<T,CharT,Traits,Distance>` | A（B：依赖宿主 C++98 iostream） | [istream.iterator] 24.5.3 | 读取 formatted 输入；默认构造=end；operator* 返回 const T&；operator-> 真实地址（DR2188，BUG-ITERATOR-003 回归）；++ 读取下一值；==/!= 按 stream 指针/ok 状态 | 空流/失败流/非法输入/两个不同 stream 比较/后缀自增旧值；宽字符实例化 | 流/元素操作异常透传 | O(1)/次 | `unit/iterator/stream_iterators_test.cpp:TEST(StreamIterators, IstreamIteratorReads)`；`unit/iterator/stream_iterators_test.cpp:TEST(StreamIterators, IstreamIteratorOperatorArrowAddressof)` | `[x]` |
| 25 | `ostream_iterator<T,CharT,Traits>` | A | [ostream.iterator] 24.5.3 | operator= 写 formatted 输出（可带分隔串）；* 和 ++ no-op 返回自身 | 带/不带分隔符；链式 `*out++ = v` | 流写入异常透传 | O(1)/次 | `unit/iterator/stream_iterators_test.cpp:TEST(StreamIterators, OstreamIteratorWrites)` | `[x]` |
| 26 | `istreambuf_iterator<CharT,Traits>` | A | [istreambuf.iterator] 24.5.3 | 原始字符读取（含空白）；默认/istream&/streambuf* 构造；缓存字符语义；EOF 相等 | 空流=end；默认迭代器 ++/++(int) no-op；重复解引用缓存；自定义 streambuf；宽字符 | streambuf 操作异常透传 | O(1)/字符 | `unit/iterator/stream_iterators_test.cpp:TEST(StreamIterators, StreambufIterators)` | `[x]` |
| 27 | `ostreambuf_iterator<CharT,Traits>` | A | [ostreambuf.iterator] 24.5.3 | 原始字符写出；operator= 调 sputc；失败后置 failed 状态 | 空 streambuf 指针构造；sputc 返回 eof 的失败路径；宽字符 | streambuf 操作异常透传 | O(1)/字符 | `unit/iterator/stream_iterators_test.cpp:TEST(StreamIterators, OstreambufIteratorWrites)` | `[x]` |
| 28 | `begin/end(容器/数组)（含 const 重载）` | A（数组）；B（容器泛型） | [iterator.range] 24.7 | 返回 cont.begin()/end() 或数组首尾指针；const 容器返回 const_iterator | **B 类边界（C++98 单一口径）**：容器泛型重载的返回类型是嵌套 `typename _Container::iterator/const_iterator`——要求 range 提供对应 typedef；仅提供成员 `begin()/end()` 的 range 不满足重载（负向 `neg_range_access_member_only_range.cpp` 锁定）。数组重载返回 `_Tp*`（A）。宿主 std 容器/字符串/一维/多维/const 数组；end-begin 距离 | 容器 begin/end 异常透传 | O(1) | `unit/iterator/range_access_test.cpp:TEST(RangeAccess, ContainerBeginEnd)`；`unit/iterator/range_access_test.cpp:TEST(RangeAccess, Arrays)` | `[x]` |
| 29 | `cbegin/cend` | A（数组）；B（容器泛型） | [iterator.range] | 返回 const_iterator（容器 begin 的 const 形态） | **B 类边界（C++98 单一口径）**：容器重载返回 `typename _Container::const_iterator`（要求嵌套 typedef）；数组 cbegin 返回 `const _Tp*`；与 begin 的 const 重载区分 | 不抛 | O(1) | `unit/iterator/range_access_test.cpp:TEST(RangeAccess, ContainerBeginEnd)`；`unit/iterator/range_access_test.cpp:TEST(RangeAccess, Arrays)` | `[x]` |
| 30 | `rbegin/rend（含 const 重载）` | A（数组）；B（容器泛型） | [iterator.range] | 返回 reverse_iterator（容器 rbegin/rend） | **B 类边界（C++98 单一口径）**：容器重载返回 `typename _Container::reverse_iterator/const_reverse_iterator`（要求嵌套 typedef）；数组 rbegin 返回 `cxx14::reverse_iterator<_Tp*>`；crbegin/crend 容器重载同理要求 typedef，数组特化返回 `reverse_iterator<const _Tp*>`；反向遍历值 | 不抛 | O(1) | `unit/iterator/range_access_test.cpp:TEST(RangeAccess, ReverseAccess)` | `[x]` |
| 31 | `crbegin/crend` | A（数组）；B（容器泛型） | [iterator.range] | 返回 const_reverse_iterator | **B 类边界（C++98 单一口径）**：容器重载返回 `typename _Container::const_reverse_iterator`（要求嵌套 typedef）；数组 crbegin 返回 `cxx14::reverse_iterator<const _Tp*>` | 不抛 | O(1) | `unit/iterator/range_access_test.cpp:TEST(RangeAccess, ConstReverseAccess)` | `[x]` |
| 32 | `begin/end/cbegin/cend(std::valarray)` | B | [iterator.range]（宿主 valarray 互操作，BUG-ITERATOR-005 回归） | 参考实现（GCC 6.4 + <valarray>）对 valarray 提供 begin/end/cbegin/cend，语义=首元素指针/size；取址用 addressof（DR2188 同源） | C++98 无法表达 trailing-return decltype，显式补 6 个重载；const/非 const、写穿透、单元素、元素重载 operator& | 不抛 | O(1) | `unit/iterator/range_access_test.cpp:TEST(RangeAccess, ValarrayInterop)` | `[x]` |
| 33 | `非成员 size/empty/data` | C | [iterator.range]（C++17 新增） | 超出 C++14 目标范围 → 显式不提供 | 负向证明 cxx14::size 不存在 | — | — | negative/iterator/neg_range_access_size_not_provided.cpp | `[x]` |
| 34 | `initializer_list 的 range access 重载` | C | [iterator.range]（C++11） | initializer_list 需花括号实参语法，C++98 无法书写/模拟 → 不提供 | 语法不可表达（同算法模块 min/max initializer_list 结论） | — | — | negative/iterator/neg_initializer_list_range_not_provided.cpp | `[x]` |
| 35 | `宿主 std 迭代器 → cxx14 distance/advance/next/prev（tag 归一）` | A | [iterator.operations] 互操作（BUG-ITERATOR-001 P1 修复面） | 宿主 std tag 经 6 个归一重载转发：::std::input/forward(派生)/bidirectional/random_access；**`iterator_category` 派生自 `std::*_iterator_tag` 的宿主迭代器按类别归一化**（`HUNT-R2-B-01` 已修复 `c05a58a`，见 §6-11：算法入口与 distance/advance 口径统一） | std::vector/list/deque/istream_iterator/istreambuf_iterator/自定义 std tag 迭代器（含**派生 tag**）；计次仍最优 | 迭代器操作异常透传 | O(1)/O(n) 同上 | `unit/iterator/distance_advance_test.cpp:TEST(DistanceAdvance, HostStdInputIteratorInterop)` | `[x]` |
| 36 | `cxx14::iterator_traits<宿主迭代器> 转发` | A | [iterator.traits]/1 | 转发宿主五件套（category 为宿主 std tag） | std::vector/list/istream_iterator 五件套逐项；**推论：`reverse_iterator<宿主 std 迭代器>` 等适配器的 `iterator_category` 仍为宿主 std tag（见 §6-10）** | 不抛 | O(1) | `unit/iterator/traits_test.cpp:TEST(IteratorTraits, HostStdIteratorForwarding)` | `[x]` |
| 37 | `cxx14 适配器迭代器的 traits/五件套` | A | [iterator.traits] | reverse_iterator/move_iterator/插入迭代器/流迭代器五件套 | value_type=void（输出迭代器）、流迭代器 pointer/reference 形态 | 不抛 | O(1) | `unit/iterator/traits_test.cpp:TEST(IteratorTraits, AdapterIteratorTraits)` | `[x]` |
| 38 | `反向互操作：宿主 std 设施（std::distance 等）作用于 cxx14 迭代器` | B | [iterator.requirements]（文档化边界） | cxx14 迭代器 category 是 cxx14 tag；host std 设施按 std tag 分派会拒绝 | C++98 无法让同一 typedef 同时是两套 tag；改 cxx14 tag 会破坏 cxx14 自身算法分派 → 不可在 cxx14 侧修复；std::iterator_traits 读五件套可用（libstdc++ C++98 主模板有成员回退；**libc++/macOS C++98 无回退，未覆盖实测失败**）→ 跨平台契约断言用 cxx14::iterator_traits；host-std 互操作按平台实测登记 | — | — | `unit/iterator/traits_test.cpp:TEST(IteratorTraits, StdFacilitiesOverCxx14Adapters)` | `[x]` |

## 2. oracle 双标准差分清单

> **历史记录**：旧 `tests/unit/iterator/oracle/` 双标准差分资产已随测试重写移除；
> 本轮契约证据见 §1「测试用例」列的 `// CONTRACT:` 标记对账（`python3 tools/check_contract_refs.py --repo . --module iterator`）。

## 3. 负向测试清单（6 条，全部 PASS）

| # | 契约点 | 用例文件 | NEG-EXPECT（措辞无关） | 期望 |
|---|---|---|---|---|
| 1 | D 类：`cxx14::iterator` 基类不提供（C++17 废弃） | `neg_iterator_base_not_provided.cpp` | `expected template-name\|no template named\|is not a member of\|no member named` | 编译失败 |
| 2 | C 类：非成员 `size/empty/data`（C++17）不提供 | `neg_range_access_size_not_provided.cpp` | `is not a member of\|no member named\|has not been declared` | 编译失败 |
| 3 | P4 边界：`iterator_traits` 缺成员时的硬错误（C++14 DR2408 为 SFINAE 静默） | `neg_iterator_traits_missing_typedef.cpp` | `no type named\|is not a member of\|has no member` | 编译失败 |
| 4 | B 边界：`reverse_iterator::operator->` 对“代理引用 + 自定义 operator->”迭代器为 C++14 `&(operator*())` 硬错误（现代 `_S_to_pointer` 才支持） | `neg_reverse_iterator_proxy_arrow.cpp` | `cannot bind non-const lvalue reference\|no matching function\|no matching constructor\|no viable\|cannot convert` | 编译失败 |
| 5 | C 类：`initializer_list` 的 range access 重载（花括号语法，C++98 不可表达） | `neg_initializer_list_range_not_provided.cpp` | `expected\|declaration\|not declared\|no matching` | 编译失败 |
| 6 | B 边界：成员-only range 的泛型 `begin/end`（返回类型要求嵌套 `iterator/const_iterator` typedef） | `neg_range_access_member_only_range.cpp` | `no type named\|no member named\|has no member\|is not a member` | 编译失败 |

运行：`python3 tools/run_negative_tests.py --repo . --module iterator` → 6/6 PASS。

## 4. 覆盖率记录（lcov 门禁口径，纯 C++98 单一标准）

> **历史记录**：以下为测试重写前的覆盖率数字（旧测试体系），已失效、不再维护。
> 本轮重写后的实测以 `python3 tools/coverage_report.py --module iterator --gate` 输出为准；本文件不固化新数字。

## 5. 先红后绿（mutation）证据

> **历史记录**：旧先红后绿（mutation）证据由已移除的变异工具采集，仅存档、不再执行；
> 本轮测试有效性由契约标记对账（§1）与覆盖率门禁（§4）承担。

## 6. 已知差异 / 边界 / 新发现

1. **反向互操作边界（B 类，非缺陷）**：cxx14 迭代器的 `iterator_category` 是 cxx14 tag，宿主 std 设施（`std::distance/std::advance/std::copy` 内部 tag 分派）会拒绝（编译失败）。C++98 无法让同一 typedef 同时成为两套 tag；把 cxx14 tag 改成 std tag 会破坏 cxx14 自身算法分派，**不可在 cxx14 侧修复**。属文档化 B 类边界：契约只承诺 `std::iterator_traits` 可读五件套（类型层互操作）。证据：`traits_test:StdFacilitiesOverCxx14Adapters` + 探针 `probe/iterator/t54_reverse_host_interop.cpp`（预期编译失败，`no matching __distance`）。
2. **正向互操作（A 类，已修复）**：host std 迭代器（vector/list/deque/istream_iterator/istreambuf_iterator/自定义 std tag）可进 cxx14 distance/advance/next/prev —— BUG-ITERATOR-001（P1）修复面，回归见 `distance_advance_test:HostStdInputIteratorInterop`、`interop_test` 全部、oracle `itd_host_input_advance`；探针 `probe/iterator/t54_forward_host_interop.cpp` 输出 `adv=3 next=6 sb=b dist=5`。
3. **`move_iterator<const 类*>` 解引用边界（B 类）**：reference 仍映射 `tag<T>`（判据 value_type 去 cv），fix_iterator 报告§未解决2 如实保留；契约在类型层锁定，未伪造成负向用例。
4. **`iterator_traits` SFINAE 差异（B/P4）**：C++14 DR2408 SFINAE-friendly 版无法用 C++98 alias-template 表达，按 GCC C++98 回退结构转发；缺成员迭代器硬错误（负向 #3 锁定）。
5. **stream 迭代器依赖宿主 C++98 iostream（B）**：本库不重写 iostream；读/写/宽字符/自定义 streambuf 行为按宿主 C++98 语义验证。
6. **BUG-ITERATOR-002/003/004/005 回归覆盖**：`reverse_iterator_test:OperatorArrowUsesAddressof`、`stream_iterators_test:IstreamIteratorOperatorArrowAddressof`、`move_iterator_test:ProxyReferencePreserved`、`range_access_test:ValarrayInterop`（均为 5 条历史缺陷修后转绿的正向回归）。
7. **`reverse_iterator::operator->` 代理引用边界（B/P3，2026-12-07 hunt/iterator 发现）**：C++14 语义为 `&(operator*())`（项目按 DR 2188 用 `addressof` 绕过用户重载 `operator&`）。当迭代器的 `operator*` 返回代理**值类型**且自定义 `operator->` 时，取临时对象地址无法绑定 → 实例化硬错误；现代 libstdc++（GCC 7.5+/C++20 `_S_to_pointer`）可编译并返回真实指针。C++14 目标下本库行为符合标准（代理引用本来 ill-formed），属文档化 B 边界；负向 #4 `neg_reverse_iterator_proxy_arrow.cpp` 锁定，探针 `（已归档）`（预期失败）/`probe_proxy_arrow_std.cpp`（打印 `std arrow=33`）。
8. **旧 libstdc++ `istream_iterator::operator->` 版本差（B，非缺陷）**：libstdc++ < GCC 7 用裸 `&_M_value`，会被用户重载 `operator&` 劫持成空指针；cxx14 按 DR 2188 用 `addressof`（BUG-ITERATOR-003 修复面）。旧宿主（ubuntu16 gcc5.4/centos6 gcc4.4.7）上宿主 `std::istream_iterator` 侧表现为 0、cxx14 非 0 —— 属宿主版本差，harness 记 `host_dev` 而非失败。
9. **`tag<T>` 移动载体与宿主 std 容器互操作边界（B）**：`move_iterator`/`back_insert_iterator`/`front_insert_iterator` 的类类型移动载体是 `cxx14::tag<T>`（C++98 无法表达 `T&&`），只能被理解 cxx14 移动协议的容器（`push_back(tag<T>)`/`push_front(tag<T>)`）消费；宿主 `std::vector/std::list` 的 `push_back(T&&)` 不接受 `tag<T>`（编译失败）。已在 `insert_iterators_test:TagMoveAssignment`、`move_iterator_test` 类型层锁定，hunt/iterator harness 以自定义 tag-aware 容器正测 + 宿主容器负向探针确认。
10. **`reverse_iterator<宿主 std 迭代器>` 的 `iterator_category` 仍为宿主 std tag（`HUNT-R2-F-S3`，B 类，`#36` 推论）**：
    `cxx14::iterator_traits<cxx14::reverse_iterator<std::vector<int>::iterator> >::iterator_category`
    是 `std::random_access_iterator_tag`（宿主 tag），**不是** `cxx14::random_access_iterator_tag`——
    由 `#36`（宿主迭代器五件套原样转发、category 为宿主 tag）与 `#12`（适配器五件套 = 底层 traits
    映射）直接推出。对**跨模块算法分派**的影响：把这类适配器再喂给 cxx14 算法时，其 category 是
    宿主 tag，而 cxx14 迭代器算法分派按 cxx14 tag（同 `#38` 反向互操作边界的衍生面）。实测
    cxx14 `distance/advance/next/prev` 对它的归一化路径正常（宿主 tag 重载经 derived-to-base
    接受），故不判缺陷；需要 cxx14 tag 语义时请用 cxx14 自己的迭代器作底层（数组指针 /
    `cxx14::vector` 等）。证据：R2 簇 F `iterator_diff.cpp` 的 `TRAIT revhost` 行（g++/clang/`-m32`
    一致）。
11. **宿主「派生自 std 迭代器类别」的 tag 归一（`HUNT-R2-B-01`，已修复 `c05a58a`，A 类承诺）**：
    自定义宿主迭代器把 `iterator_category` 声明为 `struct MyTag : std::random_access_iterator_tag`
    （派生 tag，宿主合法写法；range-v3 的 `contiguous_iterator_tag : std::random_access_iterator_tag`
    即此形态）时，`std::` 参考实现按 derived-to-base 接受。**契约承诺（修复后语义）**：宿主
    `iterator_category` **含派生自 `std::*_iterator_tag` 的用户 tag**，归一后 `algorithm` 的
    tag 分派与本库 `distance/advance/next/prev` **一致可用**（与 `std::` 行为一致；反向
    「宿主算法吃本库迭代器」仍是 §6-1/#38 的 B 类边界）。实现：`__host_iterator_tag` 对
    **类 tag** 按 `cxx14::is_base_of` 从最派生类别逐级归一（random_access > bidirectional >
    forward > input > output），exact std tag 保留显式快速路径，非 std/cxx14 tag 原样保留
    （纯 C++98、无平台分支）。
    **修复前现状（历史）**：`__host_iterator_tag` 只用 5 个宿主 tag 的精确特化，派生 tag 原样
    保留 → `stable_sort`/`reverse`/`rotate`/`any_of`/`none_of`/`find_end`/`remove_if`/
    `stable_partition`/`is_partitioned`/`next_permutation`/`prev_permutation`/`inplace_merge`
    共 12 个入口编译失败（`std::` 侧 54/54 通过）。
    **回归用例（已随修复提交）**：`tests/regression/iterator/hunt_r2_b_01_test.cpp`：
    `IteratorRegression.HuntR2B01DerivedHostTagAlgorithmsWork`（12 入口编译+结果）、
    `IteratorRegression.HuntR2B01ExactHostTagStillNormalized`、
    `IteratorRegression.HuntR2B01DerivedCxxTagStillSupported`、
    `IteratorRegression.HuntR2B01DistanceAdvanceDerivedHostTag`。
    **验证（修复分支）**：默认 ctest **198/198**（195 基线 + 3 条新回归 TU）；gcc15/clang22
    严格档 ×64/m32 各 198/198（`-Werror` ⇒ 0 告警）；g++4.4.7/9.5 上三条新回归编译并运行通过。
    狩猎证据：R2 簇 B `exp/tagprobe/matrix.py` 的 270 个编译点（`logs/tag_matrix.txt`）。

## 7. 验收核对清单

- [x] 所有公开接口在本文件有行（38 行：A 32 / B 3 / C 2 / D 1）
- [x] 每行有标准条款、语义/边界、测试证据（gtest / oracle / 负向 / mutation）
- [x] 10 个 unit TU / 49 个 gtest 用例全绿（`ctest -L cxx14_module_iterator` 10/10 PASS）
- [x] oracle 双标准 20/20 两侧逐名同值
- [x] 负向 4/4 PASS（措辞无关正则）
- [x] 覆盖率 gate PASS：line 100%（341/341）/ branch 100%（39/39），0 例外（lcov 口径；gcov 原始臂的重复实例化臂/EH 边已在 §4 说明）
- [x] `test_purity.py --module iterator --gate` PASS
- [x] mutation 2 条 KILLED
- [x] P3-1：`reverse_iterator_test` 越界指针算术（[expr.add] UB）修复；gcc11/gcc15 `-std=c++98 -O2/-O3 -Werror=array-bounds` **0 告警**（未关告警）
- [x] P3-3：`oracle/iterator_util.hpp` `BitRef` 补显式拷贝构造，clang `-Wextra -Werror` 0 告警
- [x] 未修改库实现；只改 `tests/{unit,negative}/iterator/**` + 本契约 + 报告

---

生成时间：2026-12-03；构建：本 worktree `build-cov`（g++ 15.2.0；被测侧 `-std=c++98`、参考侧 `-std=c++14`）。
