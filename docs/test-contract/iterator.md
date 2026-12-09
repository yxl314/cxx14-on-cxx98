# iterator 模块测试契约（[iterator] 24.2/24.4/24.5/24.6/24.7）

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `iterator`（聚合头 `#include <cxx14/iterator/iterator.hpp>`；**单头模块**） |
| 公开头文件 | `include/cxx14/iterator/iterator.hpp`（1,875 行，1 个公开头；无 `detail/` 子目录） |
| 标准依据 | [iterator] 24：24.2 迭代器要求/标签、24.4 工具（traits/distance/advance/next/prev）、24.5 预定义迭代器（reverse/insert/move/stream/streambuf）、24.6 流迭代器、24.7 range access |
| 测试目录 | `tests/unit/iterator/`（**14 个 gtest TU / 101 用例 + 1 组 oracle 20 用例**）、`tests/negative/iterator/`（6 个负向用例） |
| 负责任务 | task-54 / 分支 `feat/test-iterator`（基于 `feat/test-rewrite` `692147d`，含 v1.3 覆盖率口径） |
| 完成状态 | **已完成**：C++98 单一语义（无标准分支）；覆盖率 gate PASS（line 100%（341/341）/ branch 100%（39/39），0 例外，见 §4）；purity/scope PASS；负向 6/6 PASS；mutation 2 条 KILLED；oracle 20/20 与 std 一致 |

**A/B/C/D 总数**：A 类 29 行、B 类 6 行、C 类 2 行、D 类 1 行（共 38 行）。

## 1. 接口契约表

> A = 语义等价；B = 有边界近似（边界已写并测）；C = C++98 不可诚实模拟/超出 C++14 目标（显式不提供，负向证明）；D = 已废弃/移除（不提供，负向证明）。
> 同族重载（`[,pred]` 不存在于本模块；`const`/非 const、不同构造形态）在同行覆盖两形态。

| # | 接口签名 | A/B/C/D | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | `input_iterator_tag / output_iterator_tag` | A | [iterator.tags] 24.2.1 | 5 个类别标签类型；output 独立、input 为层次根 | 空标记类型；派生关系见下 | 不抛 | O(1) | traits_test:TagDerivation、smoke_test | `[x]` |
| 2 | `forward_iterator_tag : input_iterator_tag` | A | [iterator.tags] | 前向标签派生自 input；可隐式向上转换 | 派生→基类转换可观察（tag_kind 重载） | 不抛 | O(1) | traits_test:TagDerivation | `[x]` |
| 3 | `bidirectional_iterator_tag : forward_iterator_tag` | A | [iterator.tags] | 双向派生自 forward | 同上 | 不抛 | O(1) | traits_test:TagDerivation | `[x]` |
| 4 | `random_access_iterator_tag : bidirectional_iterator_tag` | A | [iterator.tags] | 随机访问派生自双向 | 同上 | 不抛 | O(1) | traits_test:TagDerivation | `[x]` |
| 5 | `cxx14::iterator 基类（Common iterator class）` | D | [iterator.tags]（C++17 废弃/C++20 移除） | C++17 废弃 API 不实现不转发（P6 红线） | 负向证明入口不存在 | — | — | negative/iterator/neg_iterator_base_not_provided.cpp | `[x]` |
| 6 | `iterator_traits<_Iterator> 通用转发` | A | [iterator.traits]/1 | 原样转发五件套 typedef（category/value_type/difference_type/pointer/reference） | **B 边界（P4）**：C++14 DR2408 SFINAE-friendly 版本无法用 C++98 alias-template 表达，按 GCC C++98 回退结构直接转发；缺成员迭代器实例化时硬错误而非 SFINAE 静默（负向锁定） | 不抛 | O(1) | traits_test:CustomIteratorForwarding、negative/neg_iterator_traits_missing_typedef.cpp | `[x]` |
| 7 | `iterator_traits<T*> 指针偏特化` | A | [iterator.traits]/2 | category=random_access；value_type=T；difference_type=ptrdiff_t；pointer=T*；reference=T& | const 指针单独偏特化；cv 组合见 const 行 | 不抛 | O(1) | traits_test:PointerSpecialization | `[x]` |
| 8 | `iterator_traits<const T*> const 指针偏特化` | A | [iterator.traits]/2 | value_type=T（去 const）；reference=const T&；pointer=const T* | — | 不抛 | O(1) | traits_test:ConstPointerSpecialization | `[x]` |
| 9 | `distance(first,last)` | A | [iterator.operations]/4-6 | 返回 n 使 first+n==last；random_access O(1) 用 -，其它逐次 ++/-- | 4 类 tag 最优路径计次：input=5 次 ++、bidi=5 次、random=1 次 -；指针偏特化直接相减；宿主 std 迭代器经 tag 归一可用（BUG-ITERATOR-001 修复） | 迭代器操作异常透传 | O(1)（random）/O(n)（其它） | distance_advance_test:DistanceUsesOptimalPathPerCategory、HostStdInputIteratorInterop、iterator_diff_test:itd_distance_* | `[x]` |
| 10 | `advance(i,n)` | A | [iterator.operations]/7-9 | 按类别最优前进：random += n、bidi 正负 ++/--、input ++；n 可负（bidi/random） | 计次：random=1 次 +=、input=4 次 ++、bidi 负向 3 次 --；宿主 std::istream_iterator/istreambuf_iterator/vector/list 可用（P1 修复） | 迭代器操作异常透传 | O(1)（random）/O(|n|)（其它） | distance_advance_test:AdvanceUsesOptimalPathPerCategory、HostStdInputIteratorInterop；iterator_diff_test:itd_advance_* | `[x]` |
| 11 | `next(x,n=1) / prev(x,n=1)` | A | [iterator.operations]/10-11 | 返回前进/后退 n 的副本，不修改实参 | 默认 n=1；负 n（prev 内部 advance(-n)）；宿主 std 迭代器可用 | 迭代器操作异常透传 | O(1)/O(|n|) | distance_advance_test:NextPrevDefaultsAndExpressions、iterator_diff_test:itd_next_prev | `[x]` |
| 12 | `reverse_iterator<Iterator> 类型/构造/base()` | A | [reverse.iterator]/1-2 | 适配器反向遍历；base() 返回底层迭代器；默认/显式/拷贝/跨类型转换构造 | 默认构造值为 0 指针；跨 const 转换可用；五件套 = 底层 traits 映射 | 不抛 | O(1) | reverse_iterator_test:TypedefsAndConstruction | `[x]` |
| 13 | `reverse_iterator::operator*` | A | [reverse.iterator]/3 | *r == *(base()-1)；要求 base 可递减 | 不缓存（GCC 语义 PR51823）；[n] 等价 *(r+n) | 解引用异常透传 | O(1) | reverse_iterator_test:DereferenceAndArithmetic | `[x]` |
| 14 | `reverse_iterator::operator->` | A | [reverse.iterator]（DR 2188/LWG 1052） | 返回元素真实地址，必须绕过用户重载 operator& | BUG-ITERATOR-002 回归三形态：proxy 地址/返回 0/仅 const operator& 均取真实地址；**代理引用边界（B/P3）**：`operator*` 返回代理值类型且自定义 `operator->` 的迭代器，C++14 `&(operator*())` 语义无法取临时地址（实例化硬错误；现代 libstdc++ `_S_to_pointer` 才支持）→ 负向 #4 锁定 | 不抛 | O(1) | reverse_iterator_test:OperatorArrowUsesAddressof | `[x]` |
| 15 | `reverse_iterator ++/--/+/+=/-/-=/[]` | A | [reverse.iterator]/3 | 方向相反的算术；r+n 底层 -n；r[n]=*(r+n) | n 任意正负；r-2 底层 +2 | 不抛 | O(1) | reverse_iterator_test:DereferenceAndArithmetic | `[x]` |
| 16 | `reverse_iterator 比较/差（含跨 const）` | A | [reverse.iterator]/3 | 迭代器方向反转：base 越大迭代器越小；==/!=/</>/<=/>= 与 x-y 语义按 [reverse.iterator] 表 | 跨 const 比较/差；混合类型 operator+ 左侧消费 | 不抛 | O(1) | reverse_iterator_test:DereferenceAndArithmetic | `[x]` |
| 17 | `make_reverse_iterator(i)（C++14）` | A | [reverse.iterator]/DR2285 | 返回 reverse_iterator<Iterator>(i) | — | 不抛 | O(1) | reverse_iterator_test:DereferenceAndArithmetic、iterator_diff_test:itd_make_reverse_iterator | `[x]` |
| 18 | `back_insert_iterator / back_inserter` | A | [back.insert.iterator] 24.5.2 | output iterator，operator= 调 push_back；* 和 ++ 返回自身 | 五件套：value_type/difference_type/pointer/reference=void、category=output；容器地址绕过重载 operator&；tag 载体移动赋值（B：C++14 T&& 的 C++98 载体） | 容器操作异常透传 | O(1)/次 | insert_iterators_test:BackInserterWrites、TagMoveAssignment、iterator_diff_test:itd_back_inserter | `[x]` |
| 19 | `front_insert_iterator / front_inserter` | A | [front.insert.iterator] 24.5.3 | output iterator，operator= 调 push_front | 同上；顺序反转验证 | 同上 | O(1)/次 | insert_iterators_test:FrontInserterWrites、iterator_diff_test:itd_front_inserter | `[x]` |
| 20 | `insert_iterator / inserter(cont,it)` | A | [insert.iterator] 24.5.4 | output iterator，operator= 在固定位置 insert 并推进内部迭代器 | 连续插入保持顺序；容器地址 addressof；tag 载体移动赋值（B） | 同上 | O(1)/次（容器决定） | insert_iterators_test:InsertInserterWrites、TagMoveAssignment、iterator_diff_test:itd_inserter | `[x]` |
| 21 | `move_iterator<Iterator> 类型/base/构造/算术/比较` | A（B：reference 载体） | [move.iterator] 24.5.5 | 解引用返回移动形态：普通迭代器 类→tag<T>、非类→T；proxy 迭代器原样保留底层 reference；pointer=底层迭代器 | **B 边界（BUG-ITERATOR-004 回归）**：reference 以底层 reference 为判据（C++14 conditional 语义）；tag<T> 是 C++98 载体替代 T&& | tag 移动构造异常透传 | O(1) | move_iterator_test:Typedefs、TagMoveSemantics、ProxyReferencePreserved、iterator_diff 无（B 类不进差分） | `[x]` |
| 22 | `move_iterator<const 类*>::reference 边界` | B | [move.iterator]（文档化边界） | const 类指针的 reference 仍映射 tag<Counted>（判据 value_type 去 cv）；解引用消费不承诺 | fix_iterator 报告§未解决2 如实保留；类型层面锁定，未伪造成负向用例 | — | O(1) | move_iterator_test:MakeMoveIteratorAndKnownBoundary | `[x]` |
| 23 | `make_move_iterator(i)` | A | [move.iterator] | 返回 move_iterator<Iterator>(i) | — | 不抛 | O(1) | move_iterator_test:MakeMoveIteratorAndKnownBoundary | `[x]` |
| 24 | `istream_iterator<T,CharT,Traits,Distance>` | A（B：依赖宿主 C++98 iostream） | [istream.iterator] 24.5.3 | 读取 formatted 输入；默认构造=end；operator* 返回 const T&；operator-> 真实地址（DR2188，BUG-ITERATOR-003 回归）；++ 读取下一值；==/!= 按 stream 指针/ok 状态 | 空流/失败流/非法输入/两个不同 stream 比较/后缀自增旧值；宽字符实例化 | 流/元素操作异常透传 | O(1)/次 | stream_iterators_test 全部 6 用例；iterator_diff_test:itd_istream_iterator | `[x]` |
| 25 | `ostream_iterator<T,CharT,Traits>` | A | [ostream.iterator] 24.5.3 | operator= 写 formatted 输出（可带分隔串）；* 和 ++ no-op 返回自身 | 带/不带分隔符；链式 `*out++ = v` | 流写入异常透传 | O(1)/次 | stream_iterators_test:OstreamIteratorWrites、iterator_diff_test:itd_ostream_iterator | `[x]` |
| 26 | `istreambuf_iterator<CharT,Traits>` | A | [istreambuf.iterator] 24.5.3 | 原始字符读取（含空白）；默认/istream&/streambuf* 构造；缓存字符语义；EOF 相等 | 空流=end；默认迭代器 ++/++(int) no-op；重复解引用缓存；自定义 streambuf；宽字符 | streambuf 操作异常透传 | O(1)/字符 | stream_iterators_test:StreambufIterators、IstreambufEdgePaths、iterator_diff_test:itd_streambuf_iterator | `[x]` |
| 27 | `ostreambuf_iterator<CharT,Traits>` | A | [ostreambuf.iterator] 24.5.3 | 原始字符写出；operator= 调 sputc；失败后置 failed 状态 | 空 streambuf 指针构造；sputc 返回 eof 的失败路径；宽字符 | streambuf 操作异常透传 | O(1)/字符 | stream_iterators_test:StreambufIterators、OstreambufFailurePath | `[x]` |
| 28 | `begin/end(容器/数组)（含 const 重载）` | A（数组）；B（容器泛型） | [iterator.range] 24.7 | 返回 cont.begin()/end() 或数组首尾指针；const 容器返回 const_iterator | **B 类边界（C++98 单一口径）**：容器泛型重载的返回类型是嵌套 `typename _Container::iterator/const_iterator`——要求 range 提供对应 typedef；仅提供成员 `begin()/end()` 的 range 不满足重载（负向 `neg_range_access_member_only_range.cpp` 锁定）。数组重载返回 `_Tp*`（A）。宿主 std 容器/字符串/一维/多维/const 数组；end-begin 距离 | 容器 begin/end 异常透传 | O(1) | range_access_test:ContainerBeginEnd、Arrays；iterator_diff_test:itd_range_begin_end | `[x]` |
| 29 | `cbegin/cend` | A（数组）；B（容器泛型） | [iterator.range] | 返回 const_iterator（容器 begin 的 const 形态） | **B 类边界（C++98 单一口径）**：容器重载返回 `typename _Container::const_iterator`（要求嵌套 typedef）；数组 cbegin 返回 `const _Tp*`；与 begin 的 const 重载区分 | 不抛 | O(1) | range_access_test:ContainerBeginEnd、Arrays；iterator_diff_test:itd_range_const | `[x]` |
| 30 | `rbegin/rend（含 const 重载）` | A（数组）；B（容器泛型） | [iterator.range] | 返回 reverse_iterator（容器 rbegin/rend） | **B 类边界（C++98 单一口径）**：容器重载返回 `typename _Container::reverse_iterator/const_reverse_iterator`（要求嵌套 typedef）；数组 rbegin 返回 `cxx14::reverse_iterator<_Tp*>`；crbegin/crend 容器重载同理要求 typedef，数组特化返回 `reverse_iterator<const _Tp*>`；反向遍历值 | 不抛 | O(1) | range_access_test:ReverseAccess；iterator_diff_test:itd_range_reverse | `[x]` |
| 31 | `crbegin/crend` | A（数组）；B（容器泛型） | [iterator.range] | 返回 const_reverse_iterator | **B 类边界（C++98 单一口径）**：容器重载返回 `typename _Container::const_reverse_iterator`（要求嵌套 typedef）；数组 crbegin 返回 `cxx14::reverse_iterator<const _Tp*>` | 不抛 | O(1) | range_access_test:ReverseAccess | `[x]` |
| 32 | `begin/end/cbegin/cend(std::valarray)` | B | [iterator.range]（宿主 valarray 互操作，BUG-ITERATOR-005 回归） | 参考实现（GCC 6.4 + <valarray>）对 valarray 提供 begin/end/cbegin/cend，语义=首元素指针/size；取址用 addressof（DR2188 同源） | C++98 无法表达 trailing-return decltype，显式补 6 个重载；const/非 const、写穿透、单元素、元素重载 operator& | 不抛 | O(1) | range_access_test:ValarrayInterop | `[x]` |
| 33 | `非成员 size/empty/data` | C | [iterator.range]（C++17 新增） | 超出 C++14 目标范围 → 显式不提供 | 负向证明 cxx14::size 不存在 | — | — | negative/iterator/neg_range_access_size_not_provided.cpp | `[x]` |
| 34 | `initializer_list 的 range access 重载` | C | [iterator.range]（C++11） | initializer_list 需花括号实参语法，C++98 无法书写/模拟 → 不提供 | 语法不可表达（同算法模块 min/max initializer_list 结论） | — | — | negative/iterator/neg_initializer_list_range_not_provided.cpp | `[x]` |
| 35 | `宿主 std 迭代器 → cxx14 distance/advance/next/prev（tag 归一）` | A | [iterator.operations] 互操作（BUG-ITERATOR-001 P1 修复面） | 宿主 std tag 经 6 个归一重载转发：::std::input/forward(派生)/bidirectional/random_access | std::vector/list/deque/istream_iterator/istreambuf_iterator/自定义 std tag 迭代器；计次仍最优 | 迭代器操作异常透传 | O(1)/O(n) 同上 | distance_advance_test:HostStdInputIteratorInterop、interop_test 全部、iterator_diff_test:itd_host_input_advance | `[x]` |
| 36 | `cxx14::iterator_traits<宿主迭代器> 转发` | A | [iterator.traits]/1 | 转发宿主五件套（category 为宿主 std tag） | std::vector/list/istream_iterator 五件套逐项 | 不抛 | O(1) | traits_test:HostStdIteratorForwarding | `[x]` |
| 37 | `cxx14 适配器迭代器的 traits/五件套` | A | [iterator.traits] | reverse_iterator/move_iterator/插入迭代器/流迭代器五件套 | value_type=void（输出迭代器）、流迭代器 pointer/reference 形态 | 不抛 | O(1) | traits_test:AdapterIteratorTraits、StreamIteratorTraits | `[x]` |
| 38 | `反向互操作：宿主 std 设施（std::distance 等）作用于 cxx14 迭代器` | B | [iterator.requirements]（文档化边界） | cxx14 迭代器 category 是 cxx14 tag；host std 设施按 std tag 分派会拒绝 | C++98 无法让同一 typedef 同时是两套 tag；改 cxx14 tag 会破坏 cxx14 自身算法分派 → 不可在 cxx14 侧修复；std::iterator_traits 读五件套可用（libstdc++ C++98 主模板有成员回退；**libc++/macOS C++98 无回退，未覆盖实测失败**）→ 跨平台契约断言用 cxx14::iterator_traits；host-std 互操作按平台实测登记 | — | — | traits_test:StdFacilitiesOverCxx14Adapters；探针 probe/iterator/t54_reverse_host_interop.cpp（预期编译失败） | `[x]` |

## 2. oracle 双标准差分清单

| 组 | 被测契约 | 用例表 | 参考侧（C++14 std） | 被测侧 TU | 已知差异清单 |
|---|---|---|---|---|---|
| 1 | distance/advance/next/prev（指针/std 容器/宿主 input 流迭代器）、reverse_iterator 值与 base 差、range access（begin/end/cbegin/cend/rbegin/rend/crbegin）、插入迭代器（back/front/inserter）、流迭代器（istream/ostream/istreambuf/ostreambuf） | `oracle/iterator_diff_cases.inc` + `oracle/iterator_diff_cases.hpp` | `oracle/iterator_diff_stdref.cpp`（`-std=c++14`） | `iterator_diff_test.cpp`（`-std=c++98`） | 无：**20/20 用例**两侧名称/顺序/值逐项相同（check 全 1）。B 类边界（move_iterator reference 载体、valarray 重载之外的宿主互操作）**不混入差分表**，由单元测试独立锁定 |

**合计：1 组 / 20 条差分用例**；两侧用例清单写死在同一 `IT_DIFF_LIST(X)` 宏（同一源码两套编译），任一侧漏项/顺序漂移/值偏离即 FAIL。

## 3. 负向测试清单（6 条，全部 PASS）

| # | 契约点 | 用例文件 | NEG-EXPECT（措辞无关） | 期望 |
|---|---|---|---|---|
| 1 | D 类：`cxx14::iterator` 基类不提供（C++17 废弃） | `neg_iterator_base_not_provided.cpp` | `expected template-name|no template named|is not a member of|no member named` | 编译失败 |
| 2 | C 类：非成员 `size/empty/data`（C++17）不提供 | `neg_range_access_size_not_provided.cpp` | `is not a member of|no member named|has not been declared` | 编译失败 |
| 3 | P4 边界：`iterator_traits` 缺成员时的硬错误（C++14 DR2408 为 SFINAE 静默） | `neg_iterator_traits_missing_typedef.cpp` | `no type named|is not a member of|has no member` | 编译失败 |
| 4 | B 边界：`reverse_iterator::operator->` 对“代理引用 + 自定义 operator->”迭代器为 C++14 `&(operator*())` 硬错误（现代 `_S_to_pointer` 才支持） | `neg_reverse_iterator_proxy_arrow.cpp` | `cannot bind non-const lvalue reference|no matching function|no matching constructor|no viable|cannot convert` | 编译失败 |
| 5 | C 类：`initializer_list` 的 range access 重载（花括号语法，C++98 不可表达） | `neg_initializer_list_range_not_provided.cpp` | `expected|declaration|not declared|no matching` | 编译失败 |
| 6 | B 边界：成员-only range 的泛型 `begin/end`（返回类型要求嵌套 `iterator/const_iterator` typedef） | `neg_range_access_member_only_range.cpp` | `no type named|no member named|has no member|is not a member` | 编译失败 |

运行：`python3 tools/run_negative_tests.py --repo . --module iterator` → 6/6 PASS。

## 4. 覆盖率记录（lcov 门禁口径，纯 C++98 单一标准）

| 指标 | 本轮实测（gcc 15.2，Debug+COVERAGE，public 测试口径） |
|---|---|
| line | **100.00%（341/341）** |
| branch（lcov gate 口径：异常边过滤 + 同一行多实例化 arm 并集归并） | **100.00%（39/39）** |
| 例外登记 | **0 条**（本模块公开头无结构性不可达分支） |

说明：覆盖率门禁只采集 **public 测试**（`ctest -L cxx14_public`）运行时数据；
integration 测试的运行时数据不进公开接口覆盖率分母（避免跨层实例化把模板行/臂
计入公开 API 口径）。gcov 原始臂（未做异常边过滤/arm 并集）会因同一模板在多个
TU 重复实例化出现重复臂 + EH/throw 边而显示低值，该原始值**不作为门禁口径**
（详见 docs/test-spec.md §5.1）；lcov 口径下本模块为 0 例外 100%。

复跑命令：

```bash
cmake -S . -B build-cov -DCMAKE_BUILD_TYPE=Debug -DCXX14_ENABLE_COVERAGE=ON \
      -DCXX14_ENABLE_INFRA_TESTS=OFF
cmake --build build-cov -j4
ctest --test-dir build-cov -L cxx14_public -j4
python3 tools/coverage_report.py --build-dir build-cov --module iterator --gate
```

### 4.4 task-67 签名探针增量复核（2026-12-08，分支 `probe/rev-build`）

命令（worktree `_wt/rev-build-probe`）：`cmake -B _cov -DCXX14_ENABLE_COVERAGE=ON
-DCMAKE_BUILD_TYPE=Debug -DCXX14_ENABLE_INFRA_TESTS=OFF` → 构建 49 个模块目标（-j4）
→ `ctest --test-dir _cov -L cxx14_module_iterator` = **12/12 PASS**（含新增探针 TU
`tests/unit/iterator/api_conformance_test.cpp`，35 个 A/B 行 / 35 个 TEST）→
`python3 tools/coverage_report.py --build-dir _cov --module iterator --gate`。

实测（纯 C++98 改造后、集成树重跑，单头 `iterator/iterator.hpp`）：

```text
iterator       100.0%    341/341     100.0%     39/39         # backend=lcov，0 例外
```

line/branch 均 100%；探针 TU 未引入新的不可达行（35 行探针全部真实调用，
含 5 个适配器/range access 族）。

## 5. 先红后绿（mutation）证据

| # | 契约点 | 注入（iterator.hpp:line） | 注入内容 | 结果 | 杀死测试 |
|---|---|---|---|---|---|
| 1 | `reverse_iterator` 相等比较（[reverse.iterator]） | `:644` `{ return __x.base() == __y.base(); }` | `flip-comparison: == → !=` | **MUTATION KILLED**（2026-12-09 纯 C++98 集成树复跑） | `reverse_iterator_test:DereferenceAndArithmetic`、`ContainerTraversal`、`api_conformance_test:R16_ReverseIteratorComparisons`、`iterator_diff_test:Cxx14MatchesStdValues`（14 个目标中 3 红） |
| 2 | `istream_iterator` 相等语义（[istream.iterator]） | `:1326` `(_M_ok == __x._M_ok) && (...) ` | `flip-comparison: == → !=` | **MUTATION KILLED** | `stream_iterators_test` 的 4 个用例（2/10 测试目标红） |

行 1 于 2026-12-09 在纯 C++98 集成树用
`python3 tools/test_mutation_smoke.py --repo . --build-dir <build> --module iterator
--file include/cxx14/iterator/iterator.hpp --line 644 --kind flip-comparison`
复跑：KILLED，`restore: OK`。行 2 为 v8.3.0 历史证据（本轮未重跑）。

### 5.1 签名级探针门禁（task-67 先红后绿，2026-12-08）

| 阶段 | 命令 | 结果 |
|---|---|---|
| 红（基线 `probe/base = 95e43b0`，无探针文件） | `python3 tools/conformance_guard.py --repo . --module iterator` | FAIL：35 条 A/B 行“缺少签名级探针”+ #34 C 类行负向证据不可解析，日志 `（已归档）` |
| 绿（新增 35 个签名探针 + #34 负向用例 + 证据列修正） | 同上 `--gate` | PASS，日志 `（已归档）` |

- C 类行 #34（initializer_list 的 range access 重载，C++98 语法不可表达）补真实负向
  用例 `tests/negative/iterator/neg_initializer_list_range_not_provided.cpp`
  （`NEG-EXPECT` + `NEG-LINE`，证明 `cxx14::initializer_list` 类型不存在），
  契约 #34 证据列同步引用该文件（原为“契约登记（无负向文件）”无法被门禁解析）。
- 探针编译期差异均为**探针期望错误**，未修改 `include/cxx14/iterator/`（0 个签名级
  实现缺陷）：`advance` 的迭代器形参是**引用**（`void(*)(int*&, ptrdiff_t)`）；
  `reverse_iterator` 比较以 base 反向序（`a<b` 为 false、`b-a` 为负值）。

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

## 7. 验收核对清单

- [x] 所有公开接口在本文件有行（38 行：A 32 / B 3 / C 2 / D 1）
- [x] 每行有标准条款、语义/边界、测试证据（gtest / oracle / 负向 / mutation）
- [x] 10 个 unit TU / 49 个 gtest 用例全绿（`ctest -L cxx14_module_iterator` 10/10 PASS）
- [x] oracle 双标准 20/20 两侧逐名同值
- [x] 负向 4/4 PASS（措辞无关正则）
- [x] 覆盖率 gate PASS：line 100%（341/341）/ branch 100%（39/39），0 例外（lcov 口径；gcov 原始臂的重复实例化臂/EH 边已在 §4 说明）
- [x] `test_purity.py --module iterator --gate` PASS；`test_scope_matrix.py --gate` PASS
- [x] mutation 2 条 KILLED
- [x] P3-1：`reverse_iterator_test` 越界指针算术（[expr.add] UB）修复；gcc11/gcc15 `-std=c++98 -O2/-O3 -Werror=array-bounds` **0 告警**（未关告警）
- [x] P3-3：`oracle/iterator_util.hpp` `BitRef` 补显式拷贝构造，clang `-Wextra -Werror` 0 告警
- [x] 未修改库实现；只改 `tests/{unit,negative}/iterator/**` + 本契约 + 报告

---

生成时间：2026-12-03；构建：本 worktree `build-cov`（g++ 15.2.0；被测侧 `-std=c++98`、参考侧 `-std=c++14`）。