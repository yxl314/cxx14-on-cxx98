# iterator 模块测试契约（[iterator] 24.2/24.4/24.5/24.6/24.7）

> 测试体系同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；§2/§4/§5 历史 oracle/mutation/覆盖率叙述已改为存档。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `iterator`（聚合头 `#include <cxx14/iterator/iterator.hpp>`；**单头模块**） |
| 公开头文件 | `include/cxx14/iterator/iterator.hpp`（2232 行；1.1.9 以 `wc -l` 核正，较 1.1.8 的 2208 行 +24 行为两处 `= default` 拷贝赋值声明及注释；1.1.6/1.1.7 历史报告记 2207）；共 **1** 个公开头（排除 `detail/`；合计 2232 行） |
| 标准依据 | [iterator] 24：24.2 迭代器要求/标签、24.4 工具（traits/distance/advance/next/prev）、24.5 预定义迭代器（reverse/insert/move/stream/streambuf）、24.6 流迭代器、24.7 range access |
| 测试目录 | `tests/unit/iterator/`（15 个 TU / 80 个 TEST）；`tests/cxx14/iterator/`（8 个 TU / 28 个 TEST，含 1.1.9 的 2-TU 链接/ODR 用例与拷贝赋值用例）；`tests/regression/iterator/`（2 个回归 TU：HUNT-R2-B-01、HUNT-EX-B9/B6）；`tests/negative/iterator/`（15 条负向用例）；跨模块断言见 `tests/integration/` |
| 契约维护 | 本轮测试重写同步 + 1.1.6 属性族复核（task-113）+ 1.1.7 virtual/override/final 属性族复核（task-168）+ 1.1.8 对齐/TLS/标准属性复核（task-196）+ 1.1.9 声明与链接复核（task-222）：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；1.1.6 复核报告见 `docs/验证/1.1.6/iterator.md`，1.1.7 复核报告见 `docs/验证/1.1.7/iterator.md`，1.1.8 复核报告见 `docs/验证/1.1.8/iterator.md`，1.1.9 复核报告见 `docs/验证/1.1.9/iterator.md` |
| 完成状态 | **B9+B6 改进交付（HUNT-EX-B9/B6）+ 1.1.6 属性族复核（task-113）+ 1.1.7 virtual/override/final 属性族复核（task-168）+ 1.1.8 对齐/TLS/标准属性复核（task-196，P0 0 项）+ 1.1.9 声明与链接复核（task-222，P0 1 项：reverse_iterator/ostream_iterator C++14 档显式默认化拷贝赋值，消宿主 -Wdeprecated-copy；新增 2-TU 链接/ODR 用例、拷贝赋值用例与 2 条负向，新增契约行 #41–#44）**：契约 44 行（A 38 / B 3 / C 2 / D 1）；`tests/unit/iterator/` 15 个 TU / 80 TEST；`tests/cxx14/iterator/` 8 个 TU / 28 TEST；回归 2 TU；负向 15 条；契约对账 `python3 tools/check_contract_refs.py --repo . --module iterator`（以命令输出为准）；覆盖率以 `tools/coverage_report.py --module iterator --gate` 输出为准 |

**A/B/C/D 计数**：A 类 38 行、B 类 3 行、C 类 2 行、D 类 1 行（共 44 行；1.1.9 新增 #41–#44 均 A 类，其中 #44 附 B 类边界注记）。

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
| 28 | `begin/end(容器/数组)（含 const 重载）` | A | [iterator.range] 24.7 | 返回 cont.begin()/end() 或数组首尾指针；const 容器返回 const_iterator | **容器泛型（B9 / HUNT-EX-B9 已修复）**：返回类型按 std [iterator.range] 语义选择——range 有对应嵌套 typedef（`iterator`/`const_iterator`）时用 typedef（既有行为逐字不变）；无 typedef 但成员 `begin()/end()` 可调用时取成员调用类型（成员-only range，C++98 用平台层 `CXX14_TYPEOF` 推导）；两者皆无则替换失败（SFINAE）。数组重载返回 `_Tp*`。宿主 std 容器/字符串/一维/多维/const 数组；end-begin 距离 | 容器 begin/end 异常透传 | O(1) | `unit/iterator/range_access_test.cpp:TEST(RangeAccess, ContainerBeginEnd)`；`unit/iterator/range_access_test.cpp:TEST(RangeAccess, Arrays)`；`unit/iterator/range_access_test.cpp:TEST(RangeAccess, MemberOnlyRangeBeginEnd)` | `[x]` |
| 29 | `cbegin/cend` | A | [iterator.range] | 返回 const_iterator（容器 begin 的 const 形态） | **容器泛型（B9 已修复）**：与 #28 同一返回类型选择——有 `const_iterator` typedef 用 typedef；无 typedef 但有 const 成员 `begin()/end()` 时取 const 成员调用类型（成员-only range）；缺 const 成员则替换失败。数组 cbegin 返回 `const _Tp*`；与 begin 的 const 重载区分 | 不抛 | O(1) | `unit/iterator/range_access_test.cpp:TEST(RangeAccess, ContainerBeginEnd)`；`unit/iterator/range_access_test.cpp:TEST(RangeAccess, Arrays)`；`unit/iterator/range_access_test.cpp:TEST(RangeAccess, MemberOnlyRangeBeginEnd)` | `[x]` |
| 30 | `rbegin/rend（含 const 重载）` | A | [iterator.range] | 返回 reverse_iterator（容器 rbegin/rend） | **容器泛型（B9 已修复）**：有 `reverse_iterator`/`const_reverse_iterator` typedef 用 typedef；无 typedef 但有成员 `rbegin()/rend()` 时取成员调用类型（成员-only range）；数组 rbegin 返回 `cxx14::reverse_iterator<_Tp*>`；反向遍历值 | 不抛 | O(1) | `unit/iterator/range_access_test.cpp:TEST(RangeAccess, ReverseAccess)`；`unit/iterator/range_access_test.cpp:TEST(RangeAccess, MemberOnlyRangeReverseAccess)` | `[x]` |
| 31 | `crbegin/crend` | A | [iterator.range] | 返回 const_reverse_iterator | **容器泛型（B9 已修复）**：有 `const_reverse_iterator` typedef 用 typedef；无 typedef 但有 const 成员 `rbegin()/rend()` 时取 const 成员调用类型；数组 crbegin 返回 `cxx14::reverse_iterator<const _Tp*>` | 不抛 | O(1) | `unit/iterator/range_access_test.cpp:TEST(RangeAccess, ConstReverseAccess)`；`unit/iterator/range_access_test.cpp:TEST(RangeAccess, MemberOnlyRangeReverseAccess)` | `[x]` |
| 32 | `begin/end/cbegin/cend(std::valarray)` | B | [iterator.range]（宿主 valarray 互操作，BUG-ITERATOR-005 回归） | 参考实现（GCC 6.4 + <valarray>）对 valarray 提供 begin/end/cbegin/cend，语义=首元素指针/size；取址用 addressof（DR2188 同源） | C++98 无法表达 trailing-return decltype，显式补 6 个重载；const/非 const、写穿透、单元素、元素重载 operator& | 不抛 | O(1) | `unit/iterator/range_access_test.cpp:TEST(RangeAccess, ValarrayInterop)` | `[x]` |
| 33 | `非成员 size/empty/data` | C | [iterator.range]（C++17 新增） | 超出 C++14 目标范围 → 显式不提供 | 负向证明 cxx14::size 不存在 | — | — | negative/iterator/neg_range_access_size_not_provided.cpp | `[x]` |
| 34 | `initializer_list 的 range access 重载` | C | [iterator.range]（C++11） | initializer_list 需花括号实参语法，C++98 无法书写/模拟 → 不提供 | 语法不可表达（同算法模块 min/max initializer_list 结论） | — | — | negative/iterator/neg_initializer_list_range_not_provided.cpp | `[x]` |
| 35 | `宿主 std 迭代器 → cxx14 distance/advance/next/prev（tag 归一）` | A | [iterator.operations] 互操作（BUG-ITERATOR-001 P1 修复面） | 宿主 std tag 经 6 个归一重载转发：::std::input/forward(派生)/bidirectional/random_access；**`iterator_category` 派生自 `std::*_iterator_tag` 的宿主迭代器按类别归一化**（`HUNT-R2-B-01` 已修复 `c05a58a`，见 §6-11：算法入口与 distance/advance 口径统一） | std::vector/list/deque/istream_iterator/istreambuf_iterator/自定义 std tag 迭代器（含**派生 tag**）；计次仍最优 | 迭代器操作异常透传 | O(1)/O(n) 同上 | `unit/iterator/distance_advance_test.cpp:TEST(DistanceAdvance, HostStdInputIteratorInterop)` | `[x]` |
| 36 | `cxx14::iterator_traits<宿主迭代器> 转发` | A | [iterator.traits]/1 | 转发宿主五件套（category 为宿主 std tag） | std::vector/list/istream_iterator 五件套逐项；**推论：`reverse_iterator<宿主 std 迭代器>` 等适配器的 `iterator_category` 仍为宿主 std tag（见 §6-10）** | 不抛 | O(1) | `unit/iterator/traits_test.cpp:TEST(IteratorTraits, HostStdIteratorForwarding)` | `[x]` |
| 37 | `cxx14 适配器迭代器的 traits/五件套` | A | [iterator.traits] | reverse_iterator/move_iterator/插入迭代器/流迭代器五件套 | value_type=void（输出迭代器）、流迭代器 pointer/reference 形态 | 不抛 | O(1) | `unit/iterator/traits_test.cpp:TEST(IteratorTraits, AdapterIteratorTraits)` | `[x]` |
| 38 | `反向互操作：宿主 std 设施（std::distance 等）作用于 cxx14 迭代器` | B | [iterator.requirements]（文档化边界） | cxx14 迭代器 category 是 cxx14 tag；host std 设施按 std tag 分派会拒绝 | C++98 无法让同一 typedef 同时是两套 tag；改 cxx14 tag 会破坏 cxx14 自身算法分派 → 不可在 cxx14 侧修复；std::iterator_traits 读五件套可用（libstdc++ C++98 主模板有成员回退；**libc++/macOS C++98 无回退，未覆盖实测失败**）→ 跨平台契约断言用 cxx14::iterator_traits；host-std 互操作按平台实测登记 | — | — | `unit/iterator/traits_test.cpp:TEST(IteratorTraits, StdFacilitiesOverCxx14Adapters)` | `[x]` |
| 39 | `normalize_iterator_tag<Tag>（公开 tag 归一）` | A | [iterator.traits] 24.4.1（B6 / HUNT-EX-B6 互操作承诺） | 宿主 `::std::*_iterator_tag` → 对应 `cxx14::*_iterator_tag`；派生自 std tag 的用户 tag 按最派生类别归一；本库 tag（含派生自本库 tag 的用户 tag）与非类 tag 原样保留 | 与 distance/advance、algorithm 入口**同一实现**（同一个 `__host_iterator_tag`），语义完全一致；反向互操作仍为 #38 B 类边界；消费方用它替代手工 `normalize_iterator_tag` 绕行 | 不抛 | O(1) | `unit/iterator/traits_test.cpp:TEST(IteratorTraits, PublicNormalizeIteratorTag)` | `[x]` |
| 40 | `iterator_category_t<Iter>` / `normalize_iterator_category(it)（公开迭代器类别归一）` | A | [iterator.traits] 24.4.1（B6 / HUNT-EX-B6 互操作承诺） | 迭代器类型/值的归一类别：trait `iterator_category_t<Iter>::type`（C++98 无 alias template，以带 `::type` 的 trait 等价消费方 C++14 `iterator_category_t` 别名）；值入口 `normalize_iterator_category(it)` 返回同一 tag | 宿主 std 迭代器（vector/list/deque/istream_iterator/派生 std tag 迭代器）归一为 cxx14 tag；指针 → cxx14 random_access；本库容器/适配器迭代器保持 cxx14 tag（含派生 cxx14 tag 原样）；与 distance/advance 入口一致 | 不抛 | O(1) | `unit/iterator/traits_test.cpp:TEST(IteratorTraits, PublicIteratorCategoryEntryPoints)` | `[x]` |

| 41 | `inline/链接与 ODR：公开自由函数模板与运算符模板跨 TU 同一实体` | A | [basic.def.odr]（inline 函数/模板与 ODR-use）、[iterator.operations]、[iterator.range] | 公开命名空间作用域自由函数模板、范围重载与比较运算符模板均为 `inline`（GCC 6.4 同形）；跨 TU 取同一特化地址得到同一实体（弱符号合并，不重复生成强符号、不各自持有内部链接副本）；`static` 仅出现在局部类模板探测成员函数（无命名空间级 `static` 函数/变量、无匿名命名空间、无 `extern "C"`、无 `extern template`/显式实例化/静态数据成员类外定义） | C++98 无 `= default`/inline 变量语法；函数模板与 inline 语义由 C++98 与 C++14 共同支持（C++98 目标同源）；链接期负向不可由 `run_negative_tests.py` 表达（仅 `-c`）→ 以 2-TU 正向地址一致锁定 | 不抛 | O(1) | `cxx14/iterator/iterator_cxx14_linkage_test.cpp:TEST(IteratorLinkage, InlineFunctionTemplatesShareOneAddressAcrossTUs)`；`cxx14/iterator/iterator_cxx14_linkage_test.cpp:TEST(IteratorLinkage, ComparisonOperatorTemplatesAreInlineAcrossTUs)` | `[x]` |
| 42 | `默认实参/模板默认实参（next/prev __n=1；advance 无默认；流迭代器模板默认）` | A | [iterator.operations] 24.4/10-11、[istream.iterator]/[ostream.iterator]/[streambuf.iterator] 24.6 | `next`/`prev` 的 `difference_type __n = 1` 与 GCC 6.4 `bits/stl_iterator_base_funcs.h:205-206/217-218` 同形；`advance(it,n)` 无默认实参（GCC 6.4 `:194`）；`istream_iterator<T, char, char_traits<char>, ptrdiff_t>`、`ostream_iterator<T, char, char_traits<char>>`、`istreambuf_iterator<C, char_traits<C>>`、`ostreambuf_iterator<C, char_traits<C>>` 模板默认实参与标准/GCC 6.4 类型等价 | 单参 `advance(it)` 必须编译失败（负向 #14）；C++98 不支持默认模板实参 → 由 C++98 显式写全 + C++14 默认实参两边各自锁定（B 类语言边界）；C++98 无 `= default` 等新语法 | 不抛 | O(1) | `cxx14/iterator/iterator_cxx14_linkage_test.cpp:TEST(IteratorLinkage, DefaultArgumentsAndTemplateDefaultsAcrossTUs)` | `[x]` |
| 43 | `using 声明与无隐藏友元依赖（cxx14::size_t/ptrdiff_t 同实体；比较运算符为公开自由模板）` | A | [basic.lookup.qual]、[over.match.oper]、[iterator.requirements] | 仅以 `using ::std::size_t; using ::std::ptrdiff_t;` 两个指定 using 声明引入 cxx14 别名（与 std 同实体，无 `using namespace std`、无其它 std 名泄漏）；`cxx14::operator==` 等比较运算为命名空间作用域 inline 模板（无 hidden friend 依赖、无 friend 声明）；通用算法只经公开成员/自由运算符工作 | C++98 无 `[[...]]`/`= default` 等新语法；host std 互操作边界仍按 #38/#39/#40（B/A）；`using` 泄漏由负向 #15 锁定 | 不抛 | O(1) | `cxx14/iterator/iterator_cxx14_linkage_test.cpp:TEST(IteratorLinkage, ComparisonOperatorTemplatesAreInlineAcrossTUs)`；`cxx14/iterator/iterator_cxx14_linkage_test.cpp:TEST(IteratorLinkage, GenericAlgorithmsUseOnlyPublicIteratorInterface)` | `[x]` |
| 44 | `迭代器适配器拷贝赋值（reverse_iterator/ostream_iterator；C++11+ 显式默认化）` | A（B：C++98 隐式赋值载体 / 宿主诊断差异） | [reverse.iterator]、[ostream.iterator]、[class.copy.assign] | 同型拷贝赋值保持平凡、noexcept、逐成员语义（复制底层迭代器 / 流指针 + 分隔符串）；C++14 档显式 `operator=(const T&) = default` 消除宿主 GCC>=9/Clang `-Wdeprecated-copy`/`-Wdeprecated-copy-with-user-provided-copy`（`-Werror` 下消费方 `a = b` 编译失败）；1.1.5「拷贝构造非 noexcept」与 1.1.6 非 constexpr 面不变 | C++98 不声明该赋值：隐式逐成员赋值等价（平凡/noexcept/无该诊断）；GCC 6.4 亦为隐式赋值（无告警）；现代 libstdc++ 显式 `= default`；仅 C++11+ 声明（`CXX14_TT_CXX11`） | 不抛 | O(1) | `cxx14/iterator/iterator_cxx14_copy_assign_test.cpp:TEST(IteratorCxx14CopyAssign, ReverseIteratorAssignmentIsTrivialAndUsable)`；`...:TEST(IteratorCxx14CopyAssign, OstreamIteratorAssignmentCopiesStreamAndDelimiter)`；`...:TEST(IteratorCxx14CopyAssign, AllAdaptersAreCopyAssignableAndNothrow)` | `[x]` |

> 1.1.9 复核（task-222）：公开接口签名/语义无破坏性变更；新增 #41–#44 共 4 行（A 类；#44 附 B 类边界注记）与 2 条负向（#14/#15）；2-TU 链接/ODR 用例见 `tests/cxx14/iterator/iterator_cxx14_linkage_test.cpp` + `iterator_cxx14_linkage_test_tu2.cpp`（`<stem>_test_*.cpp` 自动链接，不改 CMake）；P0 1 项（#44）已修，详见 §14 与 `docs/验证/1.1.9/iterator.md`。
> 1.1.8 复核（task-196）：接口签名/语义/边界未变，本节 40 行定义保持；新增 C++14 对齐/TLS 用例（31 条 `// CONTRACT:` 标记）与 2 条负向，覆盖 #7–#21（#22 除外）、#23/#24、#28–#31、#35–#37、#39/#40，映射见 §13.4；负向清单见 §3 #12/#13。

## 2. oracle 双标准差分清单

> **历史记录**：旧 `tests/unit/iterator/oracle/` 双标准差分资产已随测试重写移除；
> 本轮契约证据见 §1「测试用例」列的 `// CONTRACT:` 标记对账（`python3 tools/check_contract_refs.py --repo . --module iterator`）。

## 3. 负向测试清单（15 条，全部 PASS）

| # | 契约点 | 用例文件 | NEG-EXPECT（措辞无关） | 期望 |
|---|---|---|---|---|
| 1 | D 类：`cxx14::iterator` 基类不提供（C++17 废弃） | `neg_iterator_base_not_provided.cpp` | `expected template-name\|no template named\|is not a member of\|no member named` | 编译失败 |
| 2 | C 类：非成员 `size/empty/data`（C++17）不提供 | `neg_range_access_size_not_provided.cpp` | `is not a member of\|no member named\|has not been declared` | 编译失败 |
| 3 | P4 边界：`iterator_traits` 缺成员时的硬错误（C++14 DR2408 为 SFINAE 静默） | `neg_iterator_traits_missing_typedef.cpp` | `no type named\|is not a member of\|has no member` | 编译失败 |
| 4 | B 边界：`reverse_iterator::operator->` 对“代理引用 + 自定义 operator->”迭代器为 C++14 `&(operator*())` 硬错误（现代 `_S_to_pointer` 才支持） | `neg_reverse_iterator_proxy_arrow.cpp` | `cannot bind non-const lvalue reference\|no matching function\|no matching constructor\|no viable\|cannot convert` | 编译失败 |
| 5 | C 类：`initializer_list` 的 range access 重载（花括号语法，C++98 不可表达） | `neg_initializer_list_range_not_provided.cpp` | `expected\|declaration\|not declared\|no matching` | 编译失败 |
| 6 | B 边界：成员-only range **成员集合不完整**（只有 `begin()`、缺 `end()`）时 `cxx14::end` 无匹配重载（B9 修复只做「成员优先 + 无成员退数组/容器链」，不做 C++20 ranges 适配） | `neg_range_access_member_only_range.cpp` | `no matching function\|no type named\|no member named\|is not a member\|has no member` | 编译失败 |
| 7 | 1.0.3 公开面收缩：内部实现名 `cxx14::iterator_detail::*` 不再导出到公开面 | `neg_iterator_detail_not_exported.cpp` | `no template named\|no member named\|is not a member\|has not been declared` | 编译失败 |
| 8 | 1.1.7 override 语义：派生类对非虚 `reverse_iterator::base()` 使用 `override` → 硬错误（非虚函数不可覆盖） | `neg_iterator_override_nonvirtual_base.cpp` | `marked .override.\|does not override\|did not override\|but does not override` | 编译失败 |
| 9 | 1.1.7 访问控制（C++98）：`reverse_iterator::current` 保持 protected，外部代码访问被拒绝 | `neg_iterator_reverse_current_external_access.cpp` | `is protected\|protected member\|within this context` | 编译失败 |
| 10 | 1.1.7 访问控制（C++14 标准模式）：`reverse_iterator::current` 仍为 protected | `neg_iterator_reverse_current_external_access_cxx14.cpp` | `is protected\|protected member\|within this context` | 编译失败 |
| 11 | 1.1.7 访问控制：`istream_iterator::_M_stream` 等状态保持 private，外部代码访问被拒绝 | `neg_iterator_stream_private_member_access.cpp` | `is private\|private member\|within this context` | 编译失败 |
| 12 | 1.1.8 对齐/TLS 不豁免流元素可拷贝约束（C++14）：`alignas(64)` 字面类型删除拷贝构造/赋值但提供 `operator>>`，`istream_iterator<T>` 拷贝构造仍须失败（1.1.6 删手写拷贝后走隐式删除，不对 over-aligned 伪造入口） | `neg_iterator_overaligned_stream_deleted_copy.cpp` | `deleted\|call to deleted constructor` | 编译失败（`NEG-LINE` 定位；`// NEG-STD: c++14`） |
| 13 | 1.1.8 对齐/TLS 不豁免流提取要求（C++14）：`alignas(64)` 字面类型无 `operator>>`，`istream_iterator<T>` 流构造必须失败（对齐只影响地址/布局，不改变 [istream.iterator] 可观察约束） | `neg_iterator_overaligned_stream_missing_extract.cpp` | `no match for\|no viable\|invalid operands\|no operator\|cannot convert` | 编译失败（`NEG-LINE` 定位；`// NEG-STD: c++14`） |
| 14 | 1.1.9/C 类默认实参边界：`advance(it, n)` 的 n 无默认实参（GCC 6.4 `bits/stl_iterator_base_funcs.h:194` 与 [iterator.operations] 仅 next/prev 默认 `__n=1`）；单参 `cxx14::advance(it)` 必须失败（不擅自添加默认实参） | `neg_iterator_advance_requires_count.cpp` | `no matching function\|too few arguments\|candidate expects\|requires [0-9]+ argument\|not enough arguments` | 编译失败（`NEG-LINE` 定位；`// NEG-STD: c++14`） |
| 15 | 1.1.9/A 类可见性：`<cxx14/iterator/iterator.hpp>` 仅以两个指定 using 声明引入 `cxx14::size_t`/`ptrdiff_t`，不得 `using namespace std` 或把其它 std 名漏入全局命名空间（非限定 `iterator_traits` 必须失败） | `neg_iterator_global_std_leak.cpp` | `no template named\|was not declared\|unknown type name\|does not name a type\|no member named\|not a member of\|undeclared identifier` | 编译失败（`NEG-LINE` 定位；`// NEG-STD: c++14`） |

运行：`python3 tools/run_negative_tests.py --repo . --module iterator` → **15/15 PASS**（g++ 15.2.0 与 clang++ 22.1.2 均 PASS；#12/#13 为 1.1.8 新增，#14/#15 为 1.1.9 新增）。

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
    接受），故不判缺陷；需要 cxx14 tag 语义时有两种办法：用 cxx14 自己的迭代器作底层（数组指针 /
    `cxx14::vector` 等），或经 **B6 公开归一入口** `cxx14::iterator_category_t<It>::type` /
    `cxx14::normalize_iterator_category(it)` 把该适配器归一回 cxx14 tag（见 #39/#40、§6-12）。
    证据：R2 簇 F `iterator_diff.cpp` 的 `TRAIT revhost` 行（g++/clang/`-m32` 一致）。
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

12. **B6：公开迭代器类别归一入口（`HUNT-EX-B6`，A 类承诺，本轮新增）**：
    `iterator_traits` 对宿主迭代器按 std 原样转发五件套、`iterator_category` 是
    `::std::*_iterator_tag`；库内 algorithm/distance/advance 入口已由内部
    `__host_iterator_tag` 归一，但消费方自身按 tag 分派时此前没有公开入口，只能各自手写
    `normalize_iterator_tag` + `iterator_category_t` 绕行（cpp-sort
    `detail/iterator_traits.h` 即此形态）。**公开 API**：
    * `template<typename Tag> struct cxx14::normalize_iterator_tag`——tag 层归一
      （`::type`）：exact/派生自 `std::*_iterator_tag` 的宿主 tag → 对应
      `cxx14::*_iterator_tag`；本库 tag（含派生自本库 tag 的用户 tag）与非类 tag 原样保留；
    * `template<typename Iter> struct cxx14::iterator_category_t`——迭代器层归一
      （`::type`；C++98 无 alias template，以带 `::type` 的 trait 等价消费方 C++14
      `iterator_category_t` 别名）；
    * `template<typename Iter> ... cxx14::normalize_iterator_category(const Iter&)`——
      值入口，返回归一 tag。
    **语义一致性**：三者与 distance/advance、algorithm 入口使用同一个
    `__host_iterator_tag` 实现，R2 派生 tag 归一（§6-11）同样覆盖；反向互操作（宿主
    std 设施吃本库迭代器）仍是 §6-1/#38 的 B 类边界。**消费方用法**（替代手工绕行）：
    ```cpp
    typedef typename cxx14::iterator_category_t<It>::type category;  // 类型入口
    category tag = cxx14::normalize_iterator_category(it);           // 值入口
    typedef typename cxx14::normalize_iterator_tag<Tag>::type ntag;  // 单 tag 归一
    ```
    **回归/证据**：`tests/regression/iterator/hunt_ex_b9_b6_test.cpp`
    （`IteratorRegression.HuntExB6ConsumerNormalizedTagDispatch`：
    vector/list/istream_iterator/派生宿主 tag/派生本库 tag/cxx14 容器迭代器 +
    消费方 tag 分派 + 与 `std::distance` 数值对照）；单测
    `traits_test:PublicNormalizeIteratorTag`、`traits_test:PublicIteratorCategoryEntryPoints`。

13. **B9：range access 成员兜底（`HUNT-EX-B9`，A 类承诺，本轮新增）**：
    cpp-sort 的 `span` / `sized_range` / `string_wrapper` 是「只有成员
    `begin()/end()`、没有嵌套 `iterator`/`const_iterator` typedef」的 range；
    修复前 `cxx14::begin/end/cbegin/cend/rbegin/rend/crbegin/crend` 的容器泛型返回类型
    直接写 `typename _Container::iterator` 等 typedef，C++98 无法推导成员调用返回类型 →
    这类 range 不满足重载，消费方只能保留宿主 `std::begin/end`（宿主 C++14 标准模式下可用）。
    **修复后（std [iterator.range] 语义）**：对应嵌套 typedef 存在 → 用 typedef（既有行为
    逐字不变）；无 typedef 但成员可调用 → 返回类型取成员调用表达式类型
    （平台层 `CXX14_TYPEOF`：GNU/Clang `__typeof__`、MSVC `decltype`；C++98 无标准
    decltype 词汇）；两者皆无 → 替换失败（SFINAE，`cxx14::begin(non_range)` 仍是
    「无匹配函数」）。成员/typedef 探测用 C++98 SFINAE 探针；MSVC 档按平台能力宏
    `CXX14_COMPILER_HAS_DEPENDENT_SFINAE_IN_PARAMETER` 使用尾置返回 `decltype`
    （与 move.hpp / container 既有写法同口径；iterator 模块仍纯 C++98、零语言标准分支）。
    **B 类边界（诚实登记）**：成员 `begin()/end()` 返回**迭代器引用类型**时，GNU/Clang 的
    `__typeof__` 按 C 语义剥掉引用（MSVC `decltype` 保留），成员档按值返回该迭代器值类型；
    极罕见，且值返回不改变可观察遍历语义。缺成员（如只有 `begin()` 无 `end()`）仍无匹配
    重载（负向 #6 锁定）。**回归/证据**：`tests/regression/iterator/hunt_ex_b9_b6_test.cpp`
    （`HuntExB9MemberOnlyRangeAccess`、`HuntExB9NonRangeStaysSfinaeFriendly`）；单测
    `range_access_test:MemberOnlyRangeBeginEnd`、`range_access_test:MemberOnlyRangeReverseAccess`。

14. **迭代器适配器显式默认拷贝赋值（`-Wdeprecated-copy` 修复，1.1.9，A + B 边界）**：`reverse_iterator`/`ostream_iterator` 保留用户提供的同型拷贝构造（1.1.5：拷贝构造非 noexcept、非平凡），C++14 档曾沿用隐式拷贝赋值；宿主 GCC>=9/Clang 的 `-Wdeprecated-copy`（Clang 为 `-Wdeprecated-copy-with-user-provided-copy`）在消费方 `a = b` 且 `-Werror` 时导致编译失败。1.1.9 在 C++11+ 档显式 `operator=(const T&) = default`（`CXX14_TT_CXX11` 守卫）：赋值侧保持平凡/noexcept/逐成员语义（与 GCC 6.4 隐式赋值一致），告警消失；C++98 不声明（隐式赋值等价、无该诊断）。证据：`cxx14/iterator/iterator_cxx14_copy_assign_test.cpp`（3 TEST，两编译器严格档）+ `unit/iterator/special_members_test.cpp`（C++98 ostream 赋值运行用例）+ 负向 #14/#15；详见 §14 与 `docs/验证/1.1.9/iterator.md`。

## 7. 验收核对清单

- [x] 所有公开接口在本文件有行（44 行：A 38 / B 3 / C 2 / D 1）
- [x] 每行有标准条款、语义/边界、测试证据（gtest / 负向 / 回归）
- [x] `tests/unit/iterator/` 15 个 TU / 80 个 gtest 用例全绿；`tests/cxx14/iterator/` 8 个 TU / 28 个 TEST（1.1.9 复核，两编译器 PASS；历史 2026-12-11 `ctest -L cxx14_module_iterator` 9/9 PASS）
- [x] 回归 `tests/regression/iterator/` 2 个 TU（HUNT-R2-B-01、HUNT-EX-B9/B6）全绿
- [x] 负向 15/15 PASS（措辞无关正则；#6 已按 B9 修复后的边界更新；#8–#11 为 1.1.7 新增；#12/#13 为 1.1.8 新增；#14/#15 为 1.1.9 新增）
- [x] 1.1.8 对齐/TLS/标准属性复核（task-196）：`iterator.hpp` 零修改（2208 行；无原始存储分配、无 TLS 载体、无标准属性消费点）；新增 C++14 over-aligned/TLS 用例与 2 条负向；多标准头 10/10、i386/64 ABI 探针 4/4、独立 CMake/Ninja 构建 ctest 21/21 PASS；对照见 §13
- [x] 1.1.9 声明与链接复核（task-222）：`iterator.hpp` +24 行（2232 行；两处 `operator=(const T&) = default`）；2-TU 链接/ODR 用例 1 个目标（4 TEST，含跨 TU 地址一致/默认实参/仅公开接口）；新增 C++14 拷贝赋值用例（3 TEST）与 C++98 unit ostream 赋值用例；负向 15/15（+2）；多标准头 10/10、nm 强符号探针、独立 CMake/Ninja 构建 ctest 见 §14 与 `docs/验证/1.1.9/iterator.md`
- [x] 覆盖率 gate PASS（`coverage_report.py --module iterator --gate` 输出为准）
- [x] `test_purity.py --module iterator --gate` PASS
- [x] B9/B6 公开 API 与消费方用法写入 §6-12/§6-13；契约对账
      `check_contract_refs.py --module iterator` PASS
- [x] 既有 exact-tag / 派生 cxx14 tag / 宿主 std 迭代器行为不变（R2 回归
      `hunt_r2_b_01_test` 全绿）

---

生成时间：2026-12-11（B9+B6 改进交付）；构建：g++ 15.2.0 `-std=c++98`（`CXX14_TYPEOF` /
平台能力宏由 `detail/platform` 提供，iterator 模块保持纯 C++98、零语言标准分支）。

---

## 8. 1.0.3 公开面收缩（task-4）

- 内部命名空间 `iterator_detail` 移入 `detail::iterator`（范围探测、宿主 tag 归一、`__addressof` 薄转发等实现设施）；公开入口 `normalize_iterator_tag` / `iterator_category_t` / `normalize_iterator_category` 不变。
- 负向锁定：`tests/negative/iterator/neg_iterator_detail_not_exported.cpp`。
- 对账：`docs/API分析/api-surface/prune-report.md`。

## 9. 1.0.5 B 类边界复核（task-26）

> 输入：`docs/API分析/api-surface/classification/core.csv` iterator 模块 B 行 **3** 条（`iterator-tag-carrier`）；逐行处置见 `docs/API分析/api-surface/b-actions/core.csv`，摘要见 `b-actions/core.md` §3。

| 组 | B 行 | 处置 | 可复现边界（C++98/平台限制） | 证据（契约行/测试/负向） |
|---|---:|---|---|---|
| `iterator-tag-carrier` | 3 | keep-B | `back/front/insert_insert_iterator::operator=(value_type&&)` 以 `operator=(const tag<value_type>&)` 载体提供（C++98 无右值引用）：语义等价、语法不同；宿主 std 容器不接受 `tag<T>` 载体（互操作边界，负向不绑定内部名） | #18/#19/#20（tag 载体 B 备注）；`unit/iterator/insert_iterators_test.cpp:TEST(InsertIterators, BackInserterWrites)/(FrontInserterWrites)/(InsertInserterWrites)` |

> 不破坏声明：未改 `include/` 源码与既有 A/C/D 行；3 条 B 行已由既有插入迭代器用例覆盖，1.0.5 无新增测试（边界可复现）。

## 10. 1.0.8 B 类收口复核（task-35）

> 输入：1.0.3 冻结 `classification/core.csv`（core B=852）－1.0.5 `upgrade-A` 5 = **847 条 core B**；本组 **3** 条。逐行处置（keep/upgrade/fix + evidence）见 `docs/API分析/api-surface/b-review/core.csv`，汇总见 `b-review/core.md`。
> 复核证据：`b-review/probes/probe_b_boundaries.cpp`（C++98 严格档正向边界探针）+ `b-review/probes/negative/*.cpp`（边界编译失败锁定）+ `b-review/probes/consumer_cxx14_strict.cpp`（C++14 消费方严格档回归）。

| 组 | B 行 | 1.0.8 处置 | 复核结论 |
|---|---:|---|---|
| `iterator-tag-carrier` | 3 | keep-B 3 | 边界可复现（正向探针 + 负向片段 + 契约/测试锚点齐全）；不升级 A（C++98 语言限制/载体形态，不冒充等价） |

- **升级 A：0 行**。插入迭代器 tag 载体与宿主 std 容器互操作边界 均为 C++98 语言/载体/元数限制，1.0.5 已把纯抽取 artifact（同族 `min`/`max` 两值、`default_delete`）升级，本组剩余项无诚实升级依据。
- **修复（fix）：0 行**；B 类 bug 复核：本组未发现实现缺陷，边界描述/证据与1.0.5 登记一致（`插入迭代器 tag 载体与宿主 std 容器互操作边界`）。
- **边界可复现**：插入迭代器 tag 载体与宿主 std 容器互操作边界；对应正向探针 key：`iterator:tag_carrier`。

> 不破坏声明：未改本组 A/C/D 行与 A 实现；A 复审记录（`a-review/core.csv`）零改动；C++98 forwarded/既有实现形态未动。

## 11. 1.1.6 属性族复核（task-113）

> 输入：1.1.6 属性族（constexpr / auto 返回 / 返回类型）审计；本模块写域为 `include/cxx14/iterator/iterator.hpp`、`tests/cxx14/iterator/**`、本契约与 `docs/验证/1.1.6/iterator.md`。完整报告见 `docs/验证/1.1.6/iterator.md`。

### 11.1 审计结论与改动

- **P0（9 项）**：
  - 8 处缺少 constexpr（GCC 6.4 有 `_GLIBCXX14_CONSTEXPR`）：数组 `begin/end/cbegin/cend`、泛型 `cbegin/cend`、`istream_iterator()` 默认构造、`istreambuf_iterator()` 默认构造；
  - 1 处实现偏差：`istream_iterator` 手写拷贝构造（[istream.iterator] 24.6.1.1/5 要求平凡/默认），删除手写实现改用编译器生成。
- **P1**：0 项。
- **B 类（4 项登记，行为不变）**：宿主 std tag 反向互操作、`iterator_traits` 缺成员硬错误（DR2408）、`reverse_iterator::operator->` 代理引用、`move_iterator`/插入迭代器 tag 载体（既有 B 行/§6 登记复核）。
- **P2（1 项）**：`docs/API分析/api-surface` API 快照过期（既有）。
- **auto / 返回类型**：公开头 0 处 `auto`/尾置返回；逐接口 `iterator_traits`/适配器返回形态对照无 P0。修复对象 `iterator.hpp` +26/−12 行，现 2207 行（基线 2193 行）。
- 1.1.6 未在 §1 新增 constexpr 契约行、未改既有 CONTRACT 标记与历史段落（报告建议的契约行增补留待 1.2.0/lead 统一处理）。

### 11.2 测试与验证（摘要）

- 新增 `tests/cxx14/iterator/iterator_cxx14_constexpr_test.cpp`（482 行；54 `static_assert` / 5 TEST / 72 `EXPECT`+`ASSERT` / 10 个契约标记）。
- 两编译器（g++ 15.2.0 / clang++ 22.1.2）C++14 严格档 0 告警；`tests/cxx14/iterator/` 4 TU / 10 TEST、`tests/unit/iterator/` 15 TU / 80 TEST（C++98 严格档）、负向 7/7 全 PASS；purity/contract/includes/license/layout/platform 门禁 PASS。
- 未跑全量 `build-1.1.6`/ctest（遵守不与其他 worker 并发全量构建约束）；GCC 6.4 仅有源码对照、未实机运行。

## 12. 1.1.7 virtual/override/final 属性族复核（task-168）

> 输入：1.1.7 属性族（virtual / override / final、访问控制、内部类）审计；本模块写域为 `include/cxx14/iterator/iterator.hpp`、`tests/cxx14/iterator/**`、`tests/negative/iterator/**`、本契约与 `docs/验证/1.1.7/iterator.md`。完整报告见 `docs/验证/1.1.7/iterator.md`。

### 12.1 审计结论与改动

- **P0**：0 项。`include/cxx14/iterator/iterator.hpp`（2207 行）与 `include/cxx14/detail/iterator/` 内**无虚函数、无 `virtual`/`override`/`final` 关键字、无虚析构**；全部公开标签/迭代器/适配器/流迭代器均为非多态值类型（`is_polymorphic=false`、`has_virtual_destructor=false`、`is_abstract=false`），与 GCC 6.4 `bits/stl_iterator*.h`、`bits/stream_iterator.h`、`bits/streambuf_iterator.h`（同样零 `virtual`/零 `override`/零 `final`，仅多继承空基类）逐项一致；`-Wsuggest-override` 对 `#include <cxx14/iterator/iterator.hpp>` 的 TU 0 告警。
- **P1-B（B 类边界登记，行为不变）**：仍为 §6/§9/§10/§11 已登记 3 条 `iterator-tag-carrier` B 行 + 1.1.6 B-1..B-4（宿主 std tag 反向互操作、`iterator_traits` 缺成员硬错误、`reverse_iterator::operator->` 代理引用、`move_iterator<const 类*>` 与插入器 tag 载体）；1.1.7 无新增 B 行。
- **P2（测试覆盖补强，非接口契约行）**：新增 C++14 正向测试 `tests/cxx14/iterator/iterator_cxx14_virtual_final_test.cpp`（974 行；100 `static_assert` / 4 TEST / 39 `// CONTRACT:` 标记，覆盖 #1–#4、#6–#13、#17–#27、#28–#31、#35、#37、#39、#40），以 final 用户类型（宿主/本库派生 tag、迭代器、元素、容器、成员-only range、派生访问类、派生流迭代器）正向验证 final 不阻断标签归一、`distance/advance/next/prev` 分派、reverse/move 适配、插入器、范围访问与 protected 成员复用。
- **访问控制（与 GCC 6.4 逐项一致，未改动实现）**：`reverse_iterator::current`、`move_iterator::_M_current`、`back/front/insert_iterator` 的 `container`/`iter` 为 protected（`g++`/`clang++` 派生探针可读可写）；`istream_iterator` 的 `_M_stream/_M_value/_M_ok` 与 `istreambuf_iterator` 的 `_M_sbuf/_M_c` 为 private；`ostream_iterator` 无 protected/private 数据成员。调用方依赖容器的访问级别属 B 类边界，1.1.7 不开放。
- **内部类/标签**：5 个类别标签保持非 final（允许用户派生 tag 并保留原样，见 #39/#40）；`detail/iterator` 内部设施不导出（负向 #7 锁定）；`normalize_iterator_tag`/`iterator_category_t` 对 final 宿主 tag 的归一与派生 tag 一致。
- **1.1.6 修复不回退**：数组与泛型 `begin/end/cbegin/cend` 仍为 `constexpr` 且 `noexcept`；`istream_iterator` 仍为字面类型/默认构造 `constexpr`/平凡拷贝；`istreambuf_iterator` 默认构造 `constexpr`+`noexcept`；`iterator_cxx14_a5_noexcept_test.cpp` 既有断言（含 `!noexcept(cxx14::istream_iterator<int>())`）仍通过。
- **未改动**：`include/cxx14/iterator/iterator.hpp`、`include/cxx14/detail/iterator/**` 零修改（`git status` 无本模块源码/测试修改）；未改 `tests/CMakeLists.txt`。

### 12.2 测试与验证（摘要）

- 新增 `tests/cxx14/iterator/iterator_cxx14_virtual_final_test.cpp`（974 行 / 100 `static_assert` / 4 TEST / 39 契约标记）；g++ 15.2.0 / clang++ 22.1.2 C++14 严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors` 编译 0 告警、各 4/4 PASS。
- 负向新增 4 条（#8 override 非虚；#9/#10 protected `current` C++98/C++14；#11 private `_M_stream`），`run_negative_tests.py --module iterator` 在 g++ 与 clang++ 下均 11/11 PASS。
- 回归：既有 `tests/cxx14/iterator/` 4 TU / 10 TEST（g++/clang++ 各 4/4、5/5、1/1、1/1 PASS）；`tests/unit/iterator/` 15 TU / 80 TEST（g++ C++98 严格档全 PASS）；`test_purity.py` 16 项 PASS；`check_test_includes.py` PASS；`check_contract_refs.py` 23 项 PASS（iterator A/B 行覆盖）；`-Wsuggest-override` 探针 0 告警；`git diff` 本模块源码零改动。
- 未跑全量 `build-1.1.7`/ctest（遵守独立构建/不并发全量构建约束）；GCC 6.4 仅有源码对照、未实机运行；三机验证由 lead 统一执行。

## 13. 1.1.8 对齐 / TLS / 标准属性复核（task-196）

> 输入：`接口属性审查范围.md` §5（1.1.8 专章）、`docs/1.1.8计划书.md`、`docs/铁面测试规范.md`、`docs/验证/1.1.7/iterator.md`；基准 GCC 6.4 `third_party/gcc-6.4` C++14 分支；宿主 `std` 仅作标准强制可观察语义补充。本模块写域：`include/cxx14/iterator/**`、`tests/{cxx14,unit,negative}/iterator/**`、本契约、`docs/验证/1.1.8/iterator.md`；`include/cxx14/detail/platform/**` 只读引用、未修改。完整报告见 `docs/验证/1.1.8/iterator.md`。

### 13.1 审计结论（只读复核；P0 0 项）

- **标准属性（0 消费点，B/C 登记）**：`include/cxx14/iterator/iterator.hpp` 与 `include/cxx14/detail/iterator/` 对 `noreturn|deprecated|carries_dependency|CXX14_DETAIL_(NORETURN|DEPRECATED|CARRIES)|__attribute__|\[\[|alignas|alignof|ALIGNOF|ALIGNAS|aligned_storage|max_align_t|thread_local|__thread|pthread_key|TlsAlloc|FlsAlloc|operator new|malloc|::new` 的 grep 命中 **0**；GCC 6.4 `bits/stl_iterator.h`、`bits/stl_iterator_base_types.h`、`bits/stl_iterator_base_funcs.h`、`bits/stream_iterator.h`、`bits/streambuf_iterator.h`、`bits/range_access.h` 同口径命中 **0**。公开面全为迭代器/适配器/流迭代器值类型与自由函数：无终止型（`[[noreturn]]`）函数、无 C++14 弃用入口（`std::iterator` 的 C++17 弃用属 D 类不提供，负向 #1 既有）、无原子 consume 接口（`[[carries_dependency]]` 无消费点）；不新增宏/标注、不伪造消费点。C++98 无标准属性语法 → 既有 B 边界；三属性无公开消费点 → 登记 B/C。
- **对齐（无需修改；无 P0）**：`iterator.hpp` 与 `detail/iterator/` 对 `\bnew\b|\bdelete\b|malloc|free\(|reinterpret_cast|memcpy|memmove|memset|alignas|alignof|aligned_storage|max_align_t` 的 grep 命中 **0**——本模块不分配原始存储、不做字节拷贝捷径、不限制元素对齐，迭代器仅持底层迭代器/容器指针/流指针，解引用与 `operator->` 均返回/指向原元素，over-aligned 地址由语言对象布局与指针算术自然保持。GCC 6.4 对照：`istream_iterator` 直接成员 `_Tp _M_value`（`bits/stream_iterator.h:58` 起，`_M_stream`；我方 `iterator.hpp:1451-1452`）；`istreambuf_iterator` 成员 `_M_sbuf`/`_M_c`（GCC 6.4 `bits/streambuf_iterator.h:97-98`；我方 `:1641-1642`）；`reverse_iterator`/`move_iterator` 均只持底层迭代器（GCC 6.4 `bits/stl_iterator.h:105`/`:760`；我方 `current`/`_M_current`）——成员对齐由编译器按 `alignof(_Tp)` 保证，无需 `aligned_storage`；宿主 `std::istream_iterator` 同为直接成员（1.1.6 B-2 已登记）。`operator->` 地址真实：`reverse_iterator::operator->`（`iterator.hpp:686-690`）与 `istream_iterator::operator->`（`:1482`）走 `detail::iterator::__addressof`（`:169-174`，GCC 6.4 `bits/move.h` 等价物）；插入器构造用 `__addressof(__x)`（`:947`/`:1049`/`:1145`）绕过容器私有 `operator&`。**B 类环境边界**：本库迭代器自身不堆分配；用户以宿主 `new`/`std::vector` 等 C++14 分配器承载 over-aligned 迭代器或容器时，`::operator new`/标准分配器仅保证 `max_align_t`（本机 x86-64 16、i386 4），对齐由用户/宿主保证（C++14 标准边界，非本模块缺陷；cxx14 扩展对齐分配属 `container` 写域）；本模块测试只用栈/数组/TLS 承载 over-aligned 对象，不依赖宿主堆分配。
- **TLS（无公开 API 缺口，B/C 登记）**：`iterator.hpp`/`detail/iterator/` 无 `thread_local`/`__thread`/`pthread_key`/`TlsAlloc`/`FlsAlloc` 载体（grep 0）；无命名空间级可变全局/静态状态（`static` 命中仅为局部类模板探测函数声明）；迭代器/适配器均为值语义对象，仅持底层迭代器/容器/流指针，不跨线程共享；C++14 [iterator] 标准面亦无 `thread_local` 公开接口。不新增公开 TLS API、不伪造跨平台 TLS 能力；`thread_local` 公开 API 缺口按 1.1.8 统一口径登记 B/C（本模块 0 公开消费点）；TLS over-aligned 数组作为迭代器输入的地址对齐/按线程隔离由新测试锁定；C++98 无 `thread_local` → B 边界。
- **i386/ABI 探针**：`/tmp/cxx14-118b-w5/probe/iter_i386_probe.cpp`（原创：`alignas(64) Pinned`、`alignas(1024) Wide`、`static_assert` 成员对齐、reverse/move/istream/TLS 地址对齐与取值、空指针结束）在 g++/clang++ × `-m32`/64 位下 **4/4 exit 0**。输出：64 位 `ptr=8 align(long double)=16 align(Pinned)=64 align(Wide)=1024 align(istream_iterator<Pinned>)=64 tls_align_ok=1 fails=0`；i386 `ptr=4 align(long double)=4`，其余同——`istream_iterator<T>` 对齐随 `alignof(T)` 提升到 64，i386 更小基础对齐下 over-aligned 仍成立。
- **GCC 6.4 语义对照 / 1.1.6–1.1.7 不回退**：本模块无实现改动，1.1.6 constexpr/平凡拷贝、1.1.7 访问控制/virtual-final 行为保持；`iterator_cxx14_constexpr_test` 5/5、`a5_noexcept` 3/3、`virtual_final` 4/4、`exact_traits` 1/1、`range_sfinae` 1/1 两编译器 PASS；C++98 单元 15 TU / 80 TEST 两编译器 PASS。`move_iterator` 类元素 `reference=tag<T>` 载体与 `iterator_traits` 缺成员硬错误等既有 B 行未变（§6/§11/§12）。
- **行数核正**：`wc -l include/cxx14/iterator/iterator.hpp` = **2208**；§0 已据此修正，§11/§12 历史段落保留原文（1.1.6 修复后记 2207 为历史笔误），本轮不改历史文字。

### 13.2 本模块改动（iterator 写域）

- **P0**：**0 项**；`include/cxx14/iterator/**` 与 `include/cxx14/detail/iterator/**` 零修改（`git status` 本模块源码干净）；`tests/unit/iterator/**`、`tests/regression/iterator/**` 未改；`tests/CMakeLists.txt` 未改（GLOB 自动注册新 TU）。
- **新增** `tests/cxx14/iterator/iterator_cxx14_align_tls_test.cpp`（783 行；7 TEST；37 `static_assert`；158 条 `EXPECT_*`/`ASSERT_*` 断言行；31 条 `// CONTRACT:` 标记，覆盖 #7–#21（#22 除外）、#23/#24、#28–#31、#35–#37、#39/#40）：
  - `OverAlignedPointerRangeAccessKeepsAlignment`（#7–#11、#28–#31）：`alignas(64)`/`alignas(1024)` 数组经 `begin/end/cbegin/cend/rbegin/rend/crbegin/crend`、`distance/advance/next/prev` 后地址按 `alignof` 对齐、反向解引用/`operator->` 值正确；
  - `OverAlignedReverseAndMoveIteratorsKeepAlignment`（#12–#17、#21、#23）：reverse 不缓存、`operator->` 真实地址、算术/比较/差；move 解引用 `tag<T>` 载体地址对齐、`operator->`/`[]`、`make_move_iterator`、`move_iterator<const T*>` 保持 `const T&`、`alignas(1024)` 档；
  - `OverAlignedStreamIteratorKeepsMemberAlignment`（#24、#37）：`istream_iterator<PinnedRead>` 的 `_M_value` 成员/`operator->` 地址 64 对齐、读取/结束/后置自增旧值语义；
  - `OverAlignedInsertersWriteAlignedElements`（#18–#20）：`back/front/insert` 写入 over-aligned 容器存储且地址对齐、插入顺序与中插后移正确；
  - `AddressofArrowBypassesPrivateOperatorAmp`（#14、#24）：`reverse_iterator`/`istream_iterator` 的 `operator->` 绕过私有 `operator&` 返回真实元素地址（DR 2188 同源）；`PinnedNoAmp` 提供私有 `operator&` 与 `self()`；
  - `ThreadLocalOverAlignedIteratorsAreIsolated`（#12、#13）：`thread_local alignas(64)` 数组主线程/子线程各自反向遍历，TLS 实例地址不同、互相隔离、主线程值不被污染；
  - `PublicSurfaceSentinelCompilesUnderStrictWarnings`（#35–#37、#39/#40）：宿主 `std::vector<int>` 迭代器与 `normalize_iterator_category`/`reverse_iterator`/`make_reverse_iterator` 在 `-Wall -Wextra -Werror -pedantic-errors` 下可用，兼作标准属性无消费点哨兵。
- **新增负向 2 条**（均 `// NEG-STD: c++14`，只用公开 `cxx14::istream_iterator`，不引用内部名）：`neg_iterator_overaligned_stream_deleted_copy.cpp`（#12；`alignas(64)` 字面类型删除拷贝/赋值但提供 `operator>>`，`istream_iterator<T>` 拷贝构造仍须失败）；`neg_iterator_overaligned_stream_missing_extract.cpp`（#13；`alignas(64)` 字面类型无 `operator>>`，流构造必须失败）。锁定“对齐/TLS 不豁免可拷贝/流提取约束、不伪造字节拷贝或入口”。
- **P1/B**：0 新增契约行；B/C 登记见 13.1（标准属性 0 消费点、TLS 无公开 API/无载体、C++98 无 `alignas`/`alignof`/`thread_local`/标准属性语法、over-aligned 宿主堆分配环境边界）；既有 3 条 B 行与 1.1.6 B-1..B-4 不变。
- **P2**：本契约（§0 计数/行数、§1 注记、§3 #12/#13、§7、本节）与 `docs/验证/1.1.8/iterator.md`（9 节报告）同步；`docs/API分析/api-surface` 旧快照债沿用既有登记（非门禁，本轮不改）。

### 13.3 真实验证（2026-12-22，worker `w118b-5`，独立路径 `/tmp/cxx14-118b-w5`）

| 项 | 命令（要点） | 结果 |
|---|---|---|
| 新 cxx14 测试 g++/clang++ | `{g++,clang++} -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include tests/cxx14/iterator/iterator_cxx14_align_tls_test.cpp /tmp/cxx14-118b-w5/gtest_build/libgtest14.a` | 两编译器均编译 0 警告、**7/7 PASS** |
| 既有 cxx14 回归 | `tests/cxx14/iterator/*_test.cpp`（6 TU / 21 TEST：a5 3、align_tls 7、constexpr 5、exact_traits 1、range_sfinae 1、virtual_final 4），g++/clang++ 严格档 | **6 TU / 21 TEST PASS**（两编译器） |
| C++98 单元全量 | `tests/unit/iterator/*_test.cpp` 15 TU，`-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests` + gtest | g++ **15/15 TU（80 TEST）PASS**；clang++ **15/15 TU（80 TEST）PASS** |
| 负向测试 | `python3 tools/run_negative_tests.py --repo . --module iterator --cxx g++`；`--cxx clang++`；新用例另跑 `--filter overaligned` | **13/13 PASS**（g++ 15.2.0）、**13/13 PASS**（clang++ 22.1.2）；新 2 条 2/2 PASS |
| 纯度门禁 | `python3 tools/test_purity.py --repo . --module iterator --gate` | 16 项 FAIL 0（R1–R16 违规均 0，EXIT 0；扫描含新 TU 与 2 新负向） |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module iterator` | 5/5 PASS（A/B 行 37、B 边界 0、标记 **185 个/13 文件**） |
| 独立 CMake/Ninja 构建 + ctest | `cmake -S . -B /tmp/cxx14-118b-w5/cmake_build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON`；`ninja` 21 个 iterator 目标；`ctest -R 'cxx14_test_(cxx14|unit)_iterator'` | 配置/构建 exit 0；**21/21 PASS**（6 cxx14 + 15 unit，`cxx14_module_iterator` 标签 21 项） |
| 多标准头检查 | include `cxx14/iterator/iterator.hpp`，g++/clang++ × c++98/11/14/17/20，严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors` | **10/10 OK**（构建+运行 exit 0） |
| i386/64 ABI 探针 | `g++/clang++ -std=c++14 -m32/-m64 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude probe/iter_i386_probe.cpp` | **4/4 exit 0**（关键值见 13.1） |

> 注：未跑三机矩阵（centos6/win11/macos）与全量 `ctest`（由 lead 最终轮统一执行）；GCC 6.4 仅有源码对照、未实机运行；上表为本模块独立路径真实验证。gtest 静态库为本 worker 独立路径构建（`/tmp/cxx14-118b-w5/gtest_build/libgtest14.a`、`libgtest98.a`），以 `-isystem` 引入 gtest 头避免严格档污染。

### 13.4 新测试到契约行的覆盖映射

| 契约行 | 新测试用例（`tests/cxx14/iterator/iterator_cxx14_align_tls_test.cpp`） |
|---|---|
| #7–#11、#28–#31 | `OverAlignedPointerRangeAccessKeepsAlignment` |
| #12–#17、#21、#23 | `OverAlignedReverseAndMoveIteratorsKeepAlignment` |
| #24、#37 | `OverAlignedStreamIteratorKeepsMemberAlignment` |
| #18–#20 | `OverAlignedInsertersWriteAlignedElements` |
| #14、#24 | `AddressofArrowBypassesPrivateOperatorAmp` |
| #12、#13 | `ThreadLocalOverAlignedIteratorsAreIsolated` |
| #35–#37、#39/#40 | `PublicSurfaceSentinelCompilesUnderStrictWarnings` |
| 负向 #12/#13 | `tests/negative/iterator/neg_iterator_overaligned_stream_deleted_copy.cpp`、`..._missing_extract.cpp` |

### 13.5 残留风险与边界

- **over-aligned 宿主堆分配（B 类环境边界）**：C++14 `::operator new`/宿主分配器仅保证 `max_align_t`；用户以 `new`/`std::vector<over-aligned>` 承载迭代器或元素时需自行保证对齐；本库迭代器不分配内存。`cxx14` 扩展对齐分配（`detail/container/allocator.hpp`）属 container 写域，1.1.8 未改。
- **TLS 公开 API 缺口（B/C）**：C++14 [iterator] 无 `thread_local` 公开接口，本模块无内部 TLS 载体；1.1.8 不新增公开 TLS API；C++98 无 `thread_local` 语法。
- **标准属性（B/C）**：`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 在 iterator 公开面无适用消费点；不新增无消费点宏；`[[deprecated]]` 相关 `std::iterator` 属 D 类（负向 #1）。
- **`__addressof` 位置**：`reverse_iterator`/`istream_iterator`/插入器所用 `__addressof` 定义在 `iterator.hpp:169-174`（厚度转发/实现自足，GCC 6.4 `bits/move.h` 等价物）；`detail/iterator` 仅薄转发（共享平台头只读）。本轮未改。
- 负向诊断措辞随编译器变化，已用措辞无关正则并在 g++ 15.2/clang++ 22.1 双编译器实测；其他编译器/平台由 lead 三机矩阵覆盖。
- 未跑全量 ctest/集成/回归（本模块 6 cxx14 TU + 15 unit TU + 13 负向已实测；integration/regression 由 lead 最终轮统一执行）；GCC 6.4 未实机运行。

---

## 14. 1.1.9 声明 / 链接 / ODR 复核（task-222）

> 输入：`接口属性审查范围.md` §6（1.1.9：static/inline/friend/using/默认实参、extern/显式实例化、匿名命名空间、静态成员类外定义、跨 TU 链接/ODR）、`docs/1.1.9计划书.md`、`docs/铁面测试规范.md`、`tests/cxx14/README.md`；基准 GCC 6.4 `third_party/gcc-6.4`（`bits/stl_iterator.h`、`bits/stream_iterator.h`、`bits/streambuf_iterator.h`、`bits/stl_iterator_base_funcs.h`、`iosfwd`），宿主 std 仅作标准强制可观察语义补充。
> 写域：`include/cxx14/iterator/**`、`tests/{unit,cxx14,negative}/iterator/**`、本契约、`docs/验证/1.1.9/iterator.md`；未改 `detail/platform/**` 与其它模块、未改 CMake。完整证据见 `docs/验证/1.1.9/iterator.md`。

### 14.1 审计结论（P0 1 项已修）

- **A. 声明修饰/可见性**：扫描 `iterator.hpp`（2232 行）：`extern` 0、`extern "C"` 0、`friend` 0、`static` 4（均为局部类内 `__range_probe` 成员函数声明，非命名空间级静态实体）、`using` 仅 2 条 `using ::std::size_t; using ::std::ptrdiff_t;`（:84-85，无 `using namespace std`）、匿名命名空间 0、`CXX14_NORETURN` 0、`throw` 0、`= default` 2（1.1.9 新增）；83 行 `inline` 声明覆盖公开自由函数模板/运算符模板（`grep -cE '^[[:space:]]*inline '`=83，无注释误计）；命名空间仅 `cxx14`（:81）与其下 `detail`/`detail::iterator`（:96/:98，:254/:1890 续开），无匿名命名空间；无显式实例化/`extern template`/静态数据成员类外定义。
- **B. 链接/ODR**：新增 2-TU 链接测试（`iterator_cxx14_linkage_test.cpp` + `iterator_cxx14_linkage_test_tu2.cpp` + `iterator_cxx14_linkage_shared.hpp`，4 TEST；`<stem>_test_*.cpp` 自动链接，不改 CMake）：跨 TU 取 33 个函数模板/运算符模板/工厂特化地址逐项 `EXPECT_EQ`（inline 函数模板同一实体）；`next`/`prev` 默认实参、`distance`/`advance`、流迭代器模板默认实参跨 TU 一致；仅经公开成员/自由运算符的泛型用法成立（无 hidden friend 依赖）。`nm -C` 符号探针（`-O0`，两编译器）：`cxx14::` 强符号 `T/t/D/B` **0**，弱符号 `W` g++ 22 / clang++ 19（内联/模板合并），无重复强符号。
- **C. 边界**：GCC 6.4 `reverse_iterator`/`ostream_iterator` 为隐式同型赋值（`stl_iterator.h:132/140`、`stream_iterator.h:187/193` 无 `operator=(const T&)`）；宿主 libstdc++ 15 显式 `= default`（`stl_iterator.h:205`、`stream_iterator.h:239`）。`istreambuf_iterator`/`ostreambuf_iterator` 模板默认实参 GCC 6.4 经 `iosfwd:125-128` 前向声明提供（定义处 `streambuf_iterator.h:50/216` 省略），与我方 `iterator.hpp:1636-1637/1772-1773` 一致。`next`/`prev` 默认 `__n=1`（`stl_iterator_base_funcs.h:205-206/217-218`）、`advance` 无默认（`:194`）与我方 `next`/`prev` 默认实参（:569/:580）及 `advance` 无默认（:555）一致。
- **D. 风险**：无新增公开接口/宏/跨模块依赖；C++98 不声明 `= default`（`CXX14_TT_CXX11` 守卫，与 `allocator.hpp`/`vector.hpp` 同型；C++98 隐式赋值等价且无该诊断）。

### 14.2 本模块改动（写域内）

- `include/cxx14/iterator/iterator.hpp`（2208 → 2232 行，+24）：`reverse_iterator` 拷贝赋值（:659）与 `ostream_iterator` 拷贝赋值（:1607）在 `#if CXX14_TT_CXX11` 下显式 `= default`；修正 P0-1（宿主 GCC>=9/Clang `-Wdeprecated-copy`/`-Wdeprecated-copy-with-user-provided-copy` 在 `-Werror` 下使消费方 `a = b` 编译失败）。保留 1.1.5（拷贝构造非 noexcept/非平凡）与 1.1.6（istream_iterator 平凡拷贝构造/非 constexpr 面）结论。
- 新增 `tests/cxx14/iterator/iterator_cxx14_copy_assign_test.cpp`（152 行 / 3 TEST）：两适配器赋值平凡/noexcept、跨 const 转换赋值、链式赋值、ostream 分隔符复制；`static_assert` 锁定 1.1.5/1.1.6 既有结论与宿主 std 语义对拍。
- 新增 2-TU：`iterator_cxx14_linkage_shared.hpp`（96 行）、`iterator_cxx14_linkage_test.cpp`（259 行 / 4 TEST / 5 标记）、`iterator_cxx14_linkage_test_tu2.cpp`（104 行）。
- 扩展 `tests/unit/iterator/special_members_test.cpp`（+14 行）：C++98 ostream 同型赋值运行用例（`"56,"`）与 front_insert/ostream/ostreambuf 的 `is_copy_assignable` 断言。
- 新增负向 `tests/negative/iterator/neg_iterator_advance_requires_count.cpp`、`neg_iterator_global_std_leak.cpp`（均 `// NEG-STD: c++14` + `NEG-EXPECT`/`NEG-LINE`）；负向 13 → 15 条。
- 契约：§0 计数、§1 新增 #41–#44（A 类；#44 附 B 类边界注记，40 → 44 行：A 38/B 3/C 2/D 1）、§3 15 条、§6 第 14 条、§7 清单、本节；契约标记 185（13 文件）→ 193（15 文件）。

### 14.3 新测试 → 契约行覆盖映射

| 契约行 | 用例 |
|---|---|
| #41 | `iterator_cxx14_linkage_test.cpp:TEST(IteratorLinkage, InlineFunctionTemplatesShareOneAddressAcrossTUs)`、`...ComparisonOperatorTemplatesAreInlineAcrossTUs` |
| #42 | `iterator_cxx14_linkage_test.cpp:TEST(IteratorLinkage, DefaultArgumentsAndTemplateDefaultsAcrossTUs)`；负向 #14 |
| #43 | `iterator_cxx14_linkage_test.cpp:TEST(IteratorLinkage, ComparisonOperatorTemplatesAreInlineAcrossTUs)`、`...GenericAlgorithmsUseOnlyPublicIteratorInterface`；负向 #15 |
| #44 | `iterator_cxx14_copy_assign_test.cpp:TEST(IteratorCxx14CopyAssign, ReverseIteratorAssignmentIsTrivialAndUsable / OstreamIteratorAssignmentCopiesStreamAndDelimiter / AllAdaptersAreCopyAssignableAndNothrow)`；`unit/iterator/special_members_test.cpp:StreamIteratorCopySemantics`、`CopyableNoDeletedMembers` |

### 14.4 真实验证（2026-12-23 重建工作区复测，worker `w118b-6`，独立路径 `/tmp/w118b6-recover/iter`；首轮 2026-12-22 结果一致）

- 严格档直编（`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include`，g++ 15.2.0 / clang++ 22.1.2）：cxx14 `tests/cxx14/iterator/` 8 TU / 28 TEST 全 PASS（含新增 copy_assign 3/3、linkage 4/4；两编译器）；C++98 unit（`-std=c++98` 同严格档）15 TU / 80 TEST PASS（两编译器）。
- 负向：`run_negative_tests.py --repo . --module iterator --cxx g++` = 15/15 PASS；`--cxx clang++` = 15/15 PASS。
- 契约：`check_contract_refs.py --repo . --module iterator` = 5/5 PASS（A/B 接口契约行 41、标记 193 个/15 文件）；纯度：`test_purity.py --module iterator --gate` = 16/16 PASS（R1–R16 全 0）；`check_license_headers.py --repo .` bad=0；`git diff --check` 本模块 rc=0。
- 独立 CMake/Ninja：`cmake -S . -B <build> -G Ninja` rc=0；构建 iterator 25 目标 rc=0；`ctest -L iterator --output-on-failure` = **25/25 PASS**（8 cxx14 + 15 unit + 2 regression）。
- 多标准头：`iterator.hpp` 在 C++98/11/14/17/20 × g++/clang++ 严格档 10/10 编译 PASS。
- 符号/ODR 探针：`-O0` `nm -C` 两编译器 `cxx14::` 强符号 0，弱符号 g++ 22 / clang++ 19。
- 未执行：三机（Win11/MSVC、macOS、CentOS 6）实机；GCC 6.4 实机；链接期负向（`-c` 工具无法表达，改以 2-TU + nm 正向锁定）；覆盖率门禁（无库接口新增，未跑）。

### 14.5 残留风险与边界

- **C++98**：`= default` 不声明；隐式逐成员赋值等价（平凡/noexcept/无 `-Wdeprecated-copy`）；`CXX14_TT_CXX11` 为平台头宏，测试不直接使用（纯度 R14=0）。
- **宿主诊断差异**：GCC>=9/Clang 警告宿主实现细节；显式默认化后两编译器严格档均 0 告警；不保证其它编译器（未在三机跑）。
- **并发编辑**：首轮（2026-12-22）期间 `container`/`functional` 等 worker 并发改动曾短暂使 C++98 严格档 unit 编译失败（`detail/container/functional_hash.hpp` 缺 `CXX14_TT_CXX11` 守卫）；对方 18:07:40 修复后本模块 15/15 unit 重跑通过，本模块未碰该文件。2026-12-23 工作区重建后全量重跑，15/15 unit 一次通过、无并发失败。
