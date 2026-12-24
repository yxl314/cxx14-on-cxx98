# algorithm 模块测试契约（[algorithms] 25 + [numeric.ops] 26.7）

> 测试体系同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；§2/§4/§5 历史 oracle/mutation/覆盖率叙述已改为存档。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `algorithm`（聚合头 `#include <cxx14/algorithm/algorithm.hpp>` / `<cxx14/algorithm/numeric.hpp>`） |
| 公开头文件 | `include/cxx14/algorithm/algorithm.hpp`（2896 行）、`include/cxx14/algorithm/numeric.hpp`（181 行）；共 **2** 个公开头（排除 `detail/`；合计 3077 行） |
| 标准依据 | C++14 [algorithms]（25.1–25.5）、[alg.*] 各节；[numeric.ops]（26.7）；[alg.random.shuffle]、[alg.heap.operations]、[alg.permutation.generators] |
| 测试目录 | `tests/unit/algorithm/`（23 个测试 TU + 1 个辅助 TU `exception_fallback_test_allocation.cpp` / **270 个 TEST**）；`tests/cxx14/algorithm/`（9 个 TU / **38 个 TEST**：7 个测试 TU + 2 个辅助 TU `algorithm_cxx14_linkage_test_tu2.cpp`/`algorithm_cxx14_template_instantiation_test_tu2.cpp`，另有 2 个共享头）；`tests/negative/algorithm/`（16 条负向用例；1.1.11 修订自 21 条）；跨模块断言见 `tests/integration/` |
| 契约维护 | 本轮测试重写同步 + 1.1.6 属性族复核（task-109）+ 1.1.7 接口属性族复核（task-167）+ 1.1.8 标准属性/对齐/TLS 复核（task-186）+ 1.1.9 声明与链接复核（task-221）+ 1.1.10 类型/成员/模板属性复核（task-241）+ 1.1.11 负向用例审计（task-263）：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；1.1.6 复核报告见 `docs/验证/1.1.6/algorithm.md`；1.1.7 复核报告见 `docs/验证/1.1.7/algorithm.md`；1.1.8 复核报告见 `docs/验证/1.1.8/algorithm.md`；1.1.9 复核报告见 `docs/验证/1.1.9/algorithm.md`；1.1.10 复核报告见 `docs/验证/1.1.10/algorithm.md`；1.1.11 负向审计报告见 `docs/验证/1.1.11/algorithm.md` |
| 完成状态 | **本轮测试重写交付 + 1.0.5 B 边界复核 + 1.1.6 属性族复核（task-109）+ 1.1.7 接口属性族复核（task-167）+ 1.1.8 标准属性/对齐/TLS 复核（task-186，P0 over-aligned 临时缓冲对齐修复）+ 1.1.9 声明与链接复核（task-221，P0=0、P1=0）+ 1.1.10 类型/成员/模板属性复核（task-241，P0=0、P1=0）+ 1.1.11 负向用例修订（task-263，N1/N2/N3 重分类，N3 清零，库源码零改动）**：契约 102 行（A 90 / B 3 / C 7 / D 2）；`tests/unit/algorithm/` 23 个测试 TU + 1 个辅助 TU / **270 TEST**；`tests/cxx14/algorithm/` 9 个 TU / **38 TEST**；负向 16 条（1.1.11 修订：删 7 条 N3、新增 2 条 N1、保留 14 条；见 §16）；契约对账 `python3 tools/check_contract_refs.py --repo . --module algorithm`（以命令输出为准）；覆盖率以 `tools/coverage_report.py --module algorithm --gate` 输出为准 |

**A/B/C/D 计数**：A 类 90 行、B 类 3 行、C 类 7 行、D 类 2 行（共 102 行）；1.0.5 复核把 #79/#80 `min`/`max` 两值形态由 B 升 A（见 §9）；1.1.6 复核把 #84 `minmax` 两值形态由 B 升 A（见 §11）；1.1.10 类型/成员/模板属性复核不新增/不升降契约行（仍 102 行），新测试证据以 `// CONTRACT` 标记回填既有 A/B 行。1.1.11 负向用例修订不新增/不删除契约行：#47 由 C 改 D、#100 保持 D（均取消负向锁定），#25/#46 保留 B（N2 登记），#99 保留 C（N2），#102 追加 2 条 N1 负向引用；变更见 §16。

## 1. 接口契约表

> 一行一个公开接口/重载族（同族 `[,pred]`/`[,comp]` 两形态在同一行，测试两形态均覆盖）。
> A = 语义等价；B = 有边界近似（边界已写并测）；C = C++98 不可诚实模拟/超出 C++14 目标（显式不提供，负向证明）；D = 已废弃/移除（不提供，负向证明）。
> 复杂度列是**契约断言**：`tests/unit/algorithm/complexity_dispatch_test.cpp` 用计次元素分别测 cxx14 与 std 的比较/写入次数，断言同阶（≤10×+松弛）且语义 checksum 一致，见 §6。

| # | 接口签名 | A/B/C/D | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | `all_of(first,last,pred)` | A | [alg.all_of] | 全满足返回 true；短路 | 空区间=true；首元素即假/尾部才假 | 谓词异常透传 | O(n) 谓词调用 | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, FindOnForwardAndBidirectionalRanges)`；`unit/algorithm/search_test.cpp:TEST(AlgorithmSearch, AllOfEmptyAndShortCircuit)` | `[x]` |
| 2 | `any_of(first,last,pred)` | A | [alg.any_of] | 任一满足返回 true；短路 | 空区间=false；命中在首/中/尾 | 同上 | O(n) | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, AnyOfNoneOfRandomAccessAllSlots)`；`unit/algorithm/search_test.cpp:TEST(AlgorithmSearch, AnyOfEmptyAndShortCircuit)` | `[x]` |
| 3 | `none_of(first,last,pred)` | A | [alg.none_of] | 全不满足返回 true；短路 | 空区间=true | 同上 | O(n) | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, AnyOfNoneOfRandomAccessAllSlots)`；`unit/algorithm/search_test.cpp:TEST(AlgorithmSearch, NoneOfEmptyAndMatches)` | `[x]` |
| 4 | `for_each(first,last,f)` | A | [alg.foreach] | 对每元素调用 f，返回 f（C++14 返回值） | 空区间不调用 f；返回值身份/状态可观察 | f 异常透传 | O(n) | `unit/algorithm/search_test.cpp:TEST(AlgorithmSearch, ForEachVisitsEveryElementAndReturnsFunctor)` | `[x]` |
| 5 | `find(first,last,value)` | A | [alg.find] | 首个等于 value 的位置，否则 last | 空/首/尾/重复值 | == 比较异常透传 | O(n) | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, FindIfRandomAccessUnrolledSlots)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, FindOnForwardAndBidirectionalRanges)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, FindIfPointerInstantiationAllSlots)`；`unit/algorithm/search_test.cpp:TEST(AlgorithmSearch, FindPositionsAndMissing)` | ；`unit/algorithm/type_member_test.cpp:TEST(AlgorithmTypeMembers, ExplicitTemplateArgumentsUseDeducedAndNamedParameters)` `[x]` |
| 6 | `find_if(first,last,pred)` | A | [alg.find] | 首个满足 pred 的位置 | 空/首/尾/无命中 | 谓词异常透传 | O(n) | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, FindIfRandomAccessUnrolledSlots)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, FindIfPointerInstantiationAllSlots)`；`unit/algorithm/search_test.cpp:TEST(AlgorithmSearch, FindIfMatchesPredicate)` | `[x]` |
| 7 | `find_if_not(first,last,pred)` | A | [alg.find] | 首个不满足 pred 的位置 | 空区间返回 last | 同上 | O(n) | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, FindIfRandomAccessUnrolledSlots)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, FindIfPointerInstantiationAllSlots)`；`unit/algorithm/search_test.cpp:TEST(AlgorithmSearch, FindIfNotMatchesNegatedPredicate)` | `[x]` |
| 8 | `find_end(first1,last1,first2,last2[,pred])` | A | [alg.find.end] | 最后一次出现的子序列起点，否则 last1 | 空 needle=last1；重复出现取最后；forward/bidi/random 三分派 | 谓词异常透传 | O(n*m) 最坏 | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, FindEndForwardEmptyNeedleAndNoMatch)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, FindEndPredicateBidirectionalEmptyNeedle)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, FindFamilyPointerAndVectorEmptyPredicate)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, FindEndAndFirstOfMixedIteratorTypes)`；`unit/algorithm/search_test.cpp:TEST(AlgorithmSearch, FindEndLastOccurrenceAndEmptyNeedle)` | `[x]` |
| 9 | `find_first_of(first1,last1,first2,last2[,pred])` | A | [alg.find.first.of] | 首个属于第二区间的元素 | 空区间；无匹配；谓词版 | 谓词异常透传 | O(n*m) | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, FindFirstOfForwardPredicateNoMatch)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, FindFirstOfNonPredicateEdges)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, FindFamilyPointerAndVectorEmptyPredicate)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, FindEndAndFirstOfMixedIteratorTypes)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, FindFirstOfMixedExtraShapes)`；`unit/algorithm/search_test.cpp:TEST(AlgorithmSearch, FindFirstOfMatchesSecondRange)` | `[x]` |
| 10 | `adjacent_find(first,last[,pred])` | A | [alg.adjacent.find] | 首个相邻相等（谓词为真）的位置 | 空/单元素返回 last；谓词版 | 同上 | O(n) | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, AdjacentFindBidirectionalEdges)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, AdjacentFindNonPredicateEdges)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, AdjacentFindBidirectionalEmpty)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, FindFamilyPointerAndVectorEmptyPredicate)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, AdjacentFindForwardEmpty)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, AdjacentFindAtLastPosition)`；`unit/algorithm/search_test.cpp:TEST(AlgorithmSearch, AdjacentFindBoundariesAndPredicate)` | `[x]` |
| 11 | `count(first,last,value)` | A | [alg.count] | 等于 value 的元素个数 | 空区间=0；无/全匹配 | 比较异常透传 | O(n) | `unit/algorithm/search_test.cpp:TEST(AlgorithmSearch, CountOccurrences)` | ；`unit/algorithm/type_member_test.cpp:TEST(AlgorithmTypeMembers, ExplicitTemplateArgumentsUseDeducedAndNamedParameters)` `[x]` |
| 12 | `count_if(first,last,pred)` | A | [alg.count] | 满足 pred 的元素个数 | 空区间=0；奇偶混合 | 同上 | O(n) | `unit/algorithm/search_test.cpp:TEST(AlgorithmSearch, CountIfPredicate)` | `[x]` |
| 13 | `mismatch(first1,last1,first2[,pred])` | A | [mismatch] | 首个不等位置对；只按第一区间长度 | 空/全等/首差异/长度不等 | 谓词异常透传 | O(min(n,m)) | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, MismatchThirdFormInputPredicate)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, MismatchPredicateBidirectional)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, MismatchEqualPointerEmptyRanges)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, MismatchEqualMixedIteratorExhaustion)`；`unit/algorithm/search_test.cpp:TEST(AlgorithmSearch, MismatchThreeIteratorForm)` | `[x]` |
| 14 | `mismatch(first1,last1,first2,last2[,pred])` | A | [mismatch] | 四迭代器版本：返回两区间同时结束的对 | 长度不等时按两者都耗尽 | 同上 | O(min) | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, MismatchAndEqualInputIterators)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, MismatchPredicateBidirectional)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, MismatchEqualPointerEmptyRanges)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, MismatchEqualMixedIteratorExhaustion)`；`unit/algorithm/search_test.cpp:TEST(AlgorithmSearch, MismatchFourIteratorForm)` | `[x]` |
| 15 | `equal(first1,last1,first2[,pred])` | A | [alg.equal] | 三迭代器：以第一区间为准逐元素比较 | 空/全等/首差异 | ==/谓词异常透传 | O(n) | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, EqualFourIteratorPredicateBranches)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, MismatchEqualPointerEmptyRanges)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, MismatchEqualMixedIteratorExhaustion)`；`unit/algorithm/search_test.cpp:TEST(AlgorithmSearch, EqualThreeIteratorForm)` | `[x]` |
| 16 | `equal(first1,last1,first2,last2[,pred])` | A | [alg.equal] | 四迭代器版本：长度相等且逐元素相等 | 长度不等=false | 同上 | O(min) | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, MismatchAndEqualInputIterators)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, EqualFourIteratorPredicateBranches)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, EqualFourIteratorInputPredicate)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, EqualFourIteratorPredicateBidirectional)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, MismatchEqualPointerEmptyRanges)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, MismatchEqualMixedIteratorExhaustion)`；`unit/algorithm/search_test.cpp:TEST(AlgorithmSearch, EqualFourIteratorFormChecksLength)` | `[x]` |
| 17 | `is_permutation(first1,last1,first2[,pred])` | A | [alg.is_permutation] | 第二区间是否第一区间的排列（三迭代器取第一区间长度） | 空/相同/同多重集/负值（谓词版必须等价关系） | 谓词异常透传 | O(n²) 最坏 | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, IsPermutationDuplicateSkip)`；`unit/algorithm/search_test.cpp:TEST(AlgorithmSearch, IsPermutationThreeIteratorForm)` | `[x]` |
| 18 | `is_permutation(first1,last1,first2,last2[,pred])` | A | [alg.is_permutation] | 四迭代器版本：长度相等且互为排列 | 长度不等=false | 同上 | O(n²) | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, IsPermutationDuplicateSkip)`；`unit/algorithm/search_test.cpp:TEST(AlgorithmSearch, IsPermutationFourIteratorFormChecksLength)` | `[x]` |
| 19 | `search(first1,last1,first2,last2[,pred])` | A | [alg.search] | 首个匹配子序列起点 | 空 needle=first1；单元素走 find 快速路径；匹配在末尾；无匹配 | 谓词异常透传 | O(n*m) 最坏 | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SearchForwardPartialMatchAndPredicate)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SearchBidirectionalEdges)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SearchPointerAndPartialAtEnd)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SearchPointerPredicateFastPaths)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SearchMixedIteratorTypes)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SearchPredicateMatchAtFirstAndExhausted)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, LateThrowingCallablesExerciseLoopArms)`；`unit/algorithm/search_test.cpp:TEST(AlgorithmSearch, SearchSubsequence)` | `[x]` |
| 20 | `search_n(first,last,count,value[,pred])` | A | [alg.search] | 首个连续 count 个等于 value 的起点 | count<=0=first；count>长度=last；尾部截断；谓词版 | 谓词异常透传 | O(n) | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SearchNForwardAndPredicateRuns)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SearchNBidirectionalAndPredicateMiss)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SearchNPredicateForwardAndList)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SearchPointerPredicateFastPaths)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SearchNPredicatePointerPartialRunContinues)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SearchNPredicateShortRuns)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, LateThrowingCallablesExerciseLoopArms)`；`unit/algorithm/search_test.cpp:TEST(AlgorithmSearch, SearchNCountBoundaries)` | `[x]` |
| 21 | `copy(first,last,result)` | A | [alg.copy] | 顺序复制到 result，返回 result+距离 | 空区间；重叠区域未定义（标准如此） | 元素赋值异常透传 | O(n) 赋值 | `unit/algorithm/complexity_dispatch_test.cpp:TEST(AlgorithmComplexity, CopyTransformLinearWrites)`；`unit/algorithm/copy_move_fill_test.cpp:TEST(AlgorithmCopyMoveFill, CopyReturnsEndAndCopiesElements)` | `[x]` |
| 22 | `copy_backward(first,last,result)` | A | [alg.copy] | 逆序复制（从尾部），返回 result-距离 | 空区间；重叠安全用于搬移 | 同上 | O(n) | `unit/algorithm/copy_move_fill_test.cpp:TEST(AlgorithmCopyMoveFill, CopyBackwardSupportsOverlap)` | `[x]` |
| 23 | `copy_if(first,last,result,pred)` | A | [alg.copy] | 复制满足 pred 的元素，返回新尾 | 空/全真/全假 | 谓词/赋值异常透传 | O(n) | `unit/algorithm/copy_move_fill_test.cpp:TEST(AlgorithmCopyMoveFill, CopyIfReturnsNewTail)` | `[x]` |
| 24 | `copy_n(first,n,result)` | A | [alg.copy] | 复制 n 个元素，返回 result+n | n=0；n=1；通用循环（无随机访问快速路径，`HUNT-R1-C3-03` 登记旧描述已删） | 同上 | O(n) | `unit/algorithm/copy_move_fill_test.cpp:TEST(AlgorithmCopyMoveFill, CopyNBoundariesAndIteratorCategories)` | `[x]` |
| 25 | `move(first,last,result)` | B | [alg.move] | tag 载体逐元素移动赋值；语义等价 C++14 std::move | **B 边界 BUG-ALGO-009**：C++98 无移动语义，类元素须实现 tag 移动赋值；move-only 类型不支持（负向 `neg_algorithm_move_requires_tag.cpp` 锁定；**1.1.11 复核为 N2**：C++14 `std::move(PlainCopyable)` 合法、C++98 无右值引用/移动重载，替代写法见 §16.5） | 移动赋值异常透传 | O(n) | `unit/algorithm/copy_move_fill_test.cpp:TEST(AlgorithmCopyMoveFill, MoveUsesTagCarrierForClassElements)` | `[x]` |
| 26 | `move_backward(first,last,result)` | B | [alg.move] | 逆序 tag 移动赋值 | 同上；自重叠搬移已测 | 同上 | O(n) | `unit/algorithm/copy_move_fill_test.cpp:TEST(AlgorithmCopyMoveFill, MoveBackwardMovesOverlappingTail)` | `[x]` |
| 27 | `swap_ranges(first1,last1,first2)` | A | [alg.swap] | 逐元素交换，返回 first2+距离 | 空/自交换/两区间重叠 | swap 异常透传 | O(n) | `unit/algorithm/copy_move_fill_test.cpp:TEST(AlgorithmCopyMoveFill, SwapRangesReturnsSecondEnd)` | `[x]` |
| 28 | `transform(first,last,result,op)` | A | [alg.transform] | 一元变换输出 | 空/单元素/恒等/平方 | op 异常透传 | O(n) | `unit/algorithm/complexity_dispatch_test.cpp:TEST(AlgorithmComplexity, CopyTransformLinearWrites)`；`unit/algorithm/copy_move_fill_test.cpp:TEST(AlgorithmCopyMoveFill, TransformUnary)` | ；`unit/algorithm/type_member_test.cpp:TEST(AlgorithmTypeMembers, ExplicitTemplateArgumentsUseDeducedAndNamedParameters)`；`tests/cxx14/algorithm/algorithm_cxx14_template_instantiation_test.cpp:TEST(AlgorithmCxx14TemplateInstantiation, ExplicitSpecializationsRunAcrossTUs)` `[x]` |
| 29 | `transform(first1,last1,first2,result,binop)` | A | [alg.transform] | 二元变换输出 | 空/多区间 | 同上 | O(n) | `unit/algorithm/copy_move_fill_test.cpp:TEST(AlgorithmCopyMoveFill, TransformBinary)` | `[x]` |
| 30 | `fill(first,last,value)` | A | [alg.fill] | 区间赋 value | 空/单元素 | 赋值异常透传 | O(n) | `unit/algorithm/copy_move_fill_test.cpp:TEST(AlgorithmCopyMoveFill, FillAssignsEveryElement)` | `[x]` |
| 31 | `fill_n(first,n,value)` | A | [alg.fill] | 前 n 个赋 value，返回 first+n | n=0；n=1 | 同上 | O(n) | `unit/algorithm/copy_move_fill_test.cpp:TEST(AlgorithmCopyMoveFill, FillNReturnsEnd)` | `[x]` |
| 32 | `generate(first,last,gen)` | A | [alg.generate] | 以 gen() 填充 | 空/单元素；gen 调用次数 | gen 异常透传 | O(n) | `unit/algorithm/copy_move_fill_test.cpp:TEST(AlgorithmCopyMoveFill, GenerateFillsOnEveryCall)` | `[x]` |
| 33 | `generate_n(first,n,gen)` | A | [alg.generate] | 以 gen() 填 n 个，返回 first+n | n=0 | 同上 | O(n) | `unit/algorithm/copy_move_fill_test.cpp:TEST(AlgorithmCopyMoveFill, GenerateNReturnsEndAndCallsN)` | `[x]` |
| 34 | `remove(first,last,value)` | A | [alg.remove] | 稳定删除等于 value 的元素，返回新尾（物理压缩） | 全等/全不等/空；返回尾验证前缀；move-only 元素（tag 移动） | ==/赋值异常透传 | O(n) | `unit/algorithm/complexity_dispatch_test.cpp:TEST(AlgorithmComplexity, RemoveUniquePredicateCallsLinear)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, UniquePredicatePointerInstantiation)`；`unit/algorithm/modify_test.cpp:TEST(AlgorithmModify, RemoveStableCompaction)` | `[x]` |
| 35 | `remove_if(first,last,pred)` | A | [alg.remove] | 稳定删除满足 pred 的元素 | 全真/全假/交替；move-only 元素 | 谓词异常透传 | O(n) | `unit/algorithm/modify_test.cpp:TEST(AlgorithmModify, RemoveIfPredicateAndStability)` | `[x]` |
| 36 | `remove_copy(first,last,result,value)` | A | [alg.remove] | 稳定复制非 value 元素 | 空/全等 | 同上 | O(n) | `unit/algorithm/modify_test.cpp:TEST(AlgorithmModify, RemoveCopyKeepsNonMatchingValues)` | `[x]` |
| 37 | `remove_copy_if(first,last,result,pred)` | A | [alg.remove] | 稳定复制不满足 pred 的元素 | 空/全真 | 同上 | O(n) | `unit/algorithm/modify_test.cpp:TEST(AlgorithmModify, RemoveCopyIfKeepsFalsePredicate)` | `[x]` |
| 38 | `replace(first,last,old,new)` | A | [alg.replace] | 等值替换 | 空/无匹配/全匹配 | 同上 | O(n) | `unit/algorithm/modify_test.cpp:TEST(AlgorithmModify, ReplaceEqualValue)` | `[x]` |
| 39 | `replace_if(first,last,pred,new)` | A | [alg.replace] | 谓词替换 | 空/全真 | 谓词异常透传 | O(n) | `unit/algorithm/modify_test.cpp:TEST(AlgorithmModify, ReplaceIfPredicate)` | `[x]` |
| 40 | `replace_copy(first,last,result,old,new)` | A | [alg.replace] | 复制并等值替换 | 空/无匹配 | 同上 | O(n) | `unit/algorithm/modify_test.cpp:TEST(AlgorithmModify, ReplaceCopyEqualValue)` | `[x]` |
| 41 | `replace_copy_if(first,last,result,pred,new)` | A | [alg.replace] | 复制并谓词替换 | 空/全真 | 同上 | O(n) | `unit/algorithm/modify_test.cpp:TEST(AlgorithmModify, ReplaceCopyIfPredicate)` | `[x]` |
| 42 | `reverse(first,last)` | A | [alg.reverse] | 原地反转 | 空/单元素/奇偶长度；bidi/random 分派 | swap 异常透传 | O(n) 交换 | `unit/algorithm/modify_test.cpp:TEST(AlgorithmModify, ReverseBoundariesAndIteratorCategories)` | ；`unit/algorithm/type_member_test.cpp:TEST(AlgorithmTypeMembers, ExplicitTemplateArgumentsUseDeducedAndNamedParameters)`；`tests/cxx14/algorithm/algorithm_cxx14_template_instantiation_test.cpp:TEST(AlgorithmCxx14TemplateInstantiation, ExplicitInstantiationSharesSingleAddressAcrossTUs)`；`tests/cxx14/algorithm/algorithm_cxx14_template_instantiation_test.cpp:TEST(AlgorithmCxx14TemplateInstantiation, ExplicitSpecializationsRunAcrossTUs)` `[x]` |
| 43 | `reverse_copy(first,last,result)` | A | [alg.reverse] | 反转复制，返回 result+距离 | 空/单元素 | 同上 | O(n) | `unit/algorithm/modify_test.cpp:TEST(AlgorithmModify, ReverseCopy)` | `[x]` |
| 44 | `rotate(first,middle,last)` | A | [alg.rotate] | 循环左移 middle-first 位，返回 first+(last-middle) | middle==first→返回 last；middle==last→返回 first；forward/bidi/random 三分派；n=0..6 全 k | swap/赋值异常透传 | O(n) 交换 | `unit/algorithm/complexity_dispatch_test.cpp:TEST(AlgorithmComplexity, ReverseRotateWritesLinear)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, RotateForwardAllSplits)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, RotateBidirectionalAllSplits)`；`unit/algorithm/modify_test.cpp:TEST(AlgorithmModify, RotateAllSplitsAndIteratorCategories)` | `[x]` |
| 45 | `rotate_copy(first,middle,last,result)` | A | [alg.rotate] | 旋转复制，返回 result+(last-first) | 空/middle 端点 | 同上 | O(n) | `unit/algorithm/modify_test.cpp:TEST(AlgorithmModify, RotateCopy)` | `[x]` |
| 46 | `shuffle(first,last,gen)` | B | [alg.random.shuffle] | 用引擎 gen 对区间洗牌；每元素都用引擎 | **B 边界**：引擎接口 = `gen(n)` 返回 [0,n)（C++14 URBG 的 C++98 载体），非 URBG；确定性引擎可复现置换；**1.1.11 复核为 N2**：C++14 `std::shuffle` 接受 URBG 右值（宿主 `std::minstd_rand(1)` 对拍通过），C++98 无转发引用/右值绑定，替代写法见 §16.5 | gen 异常透传 | O(n) 次 gen 调用 | `unit/algorithm/complexity_dispatch_test.cpp:TEST(AlgorithmComplexity, ShuffleEngineCallsLinear)`；`unit/algorithm/modify_test.cpp:TEST(AlgorithmModify, ShuffleEngineContractAndDeterminism)` | ；`tests/cxx14/algorithm/algorithm_cxx14_template_instantiation_test.cpp:TEST(AlgorithmCxx14TemplateInstantiation, GenericLambdaCallbacksDeduceTemplateArguments)` `[x]` |
| 47 | `shuffle(first,last)` | D | [alg.random.shuffle] | **D 政策不提供；1.1.11 取消负向锁定（N3 释放）**：无引擎 2 参形态非 C++14 标准接口（旧 random_shuffle 语义依赖全局 rand 状态、C++14 弃用/C++17 移除），策略不提供；原负向 `neg_random_shuffle_not_provided.cpp` 已删（N3），替代写法：显式引擎 `shuffle(first,last,gen)`（见 #46） | 1.1.11 起无负向锁定（N3 释放）；不改变“不提供”策略 | — | — | —（原 `neg_random_shuffle_not_provided.cpp` 已删） | `[x]` |
| 48 | `unique(first,last[,pred])` | A | [alg.unique] | 稳定去重，返回新尾 | 空/单元素/全同/交替/严格递增；无效等价谓词不承诺；move-only 元素（全不重复/前导重复组/谓词版） | 谓词异常透传 | O(n) | `unit/algorithm/complexity_dispatch_test.cpp:TEST(AlgorithmComplexity, RemoveUniquePredicateCallsLinear)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, UniquePredicateEmptyForwardRanges)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, UniqueNonPredicateEmptyAndFindPath)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, UniquePredicatePointerInstantiation)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, UniquePredicateVectorEmpty)`；`unit/algorithm/unique_partition_test.cpp:TEST(AlgorithmUniquePartition, UniqueStableDedup)`；`integration/xintegration_move_chain_test.cpp:TEST(IntegrationMoveChain, MoveOnlySortUniqueAndEraseOwnershipBalanced)` | `[x]` |
| 49 | `unique_copy(first,last,result[,pred])` | A | [alg.unique] | 复制时去重，返回新尾 | 空/全同/交替 | 同上 | O(n) | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, UniquePredicateEmptyForwardRanges)`；`unit/algorithm/unique_partition_test.cpp:TEST(AlgorithmUniquePartition, UniqueCopyDedupAndPredicate)` | `[x]` |
| 50 | `partition(first,last,pred)` | A | [alg.partition] | 不稳定划分，返回划分点 | 全真/全假/交替/无匹配；返回点即 is_partitioned 边界 | 谓词异常透传 | O(n) 交换 | `unit/algorithm/complexity_dispatch_test.cpp:TEST(AlgorithmComplexity, PartitionPredicateCallsLinear)`；`unit/algorithm/unique_partition_test.cpp:TEST(AlgorithmUniquePartition, PartitionReturnsBoundary)` | `[x]` |
| 51 | `stable_partition(first,last,pred)` | A | [alg.stable_partition] | 稳定划分，返回划分点；缓冲分配失败时回退原地分治 | 全真/全假/交替/前段/后段满足；OOM 回退；单元素 pred=true 返回 end（BUG-ALGO-004 回归）；move-only 元素（稳定划分）；**1.1.8 对齐**：over-aligned 元素临时缓冲按 `alignof(T)` 对齐（见 §13） | 谓词/拷贝构造异常透传 | O(n log n) 比较、O(n) 空间（可失败回退） | `unit/algorithm/complexity_dispatch_test.cpp:TEST(AlgorithmComplexity, PartitionPredicateCallsLinear)`；`unit/algorithm/exception_fallback_test.cpp:TEST(AlgorithmExceptionFallback, StablePartitionFallsBackWithoutBuffer)`；`unit/algorithm/exception_fallback_test.cpp:TEST(AlgorithmExceptionFallback, StablePartitionPropagatesElementCopyFailure)`；`unit/algorithm/exception_fallback_test.cpp:TEST(AlgorithmExceptionFallback, StablePartitionForwardRangeFallsBack)`；`unit/algorithm/exception_fallback_test.cpp:TEST(AlgorithmExceptionFallback, StablePartitionForwardAllTrueFallsBack)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, StablePartitionForwardIteratorFastPath)`；`unit/algorithm/unique_partition_test.cpp:TEST(AlgorithmUniquePartition, StablePartitionPreservesRelativeOrder)`；`tests/cxx14/algorithm/algorithm_cxx14_align_tls_test.cpp:TEST(AlgorithmCxx14AlignTls, OverAlignedStablePartitionUsesAlignedBuffer)` | `[x]` |
| 52 | `partition_copy(first,last,out_true,out_false,pred)` | A | [alg.partition] | 按谓词分别复制，返回两新尾对 | 空/全真/全假 | 同上 | O(n) | `unit/algorithm/unique_partition_test.cpp:TEST(AlgorithmUniquePartition, PartitionCopyReturnsTwoTails)` | `[x]` |
| 53 | `is_partitioned(first,last,pred)` | A | [alg.is_partitioned] | 是否已按谓词划分（前缀全真、后缀全假） | 空/单元素/全真/全假/交替 | 同上 | O(n) | `unit/algorithm/unique_partition_test.cpp:TEST(AlgorithmUniquePartition, IsPartitionedStates)` | `[x]` |
| 54 | `partition_point(first,last,pred)` | A | [alg.partition_point] | 已划分区间中首个不满足 pred 的位置（二分） | 空/全真→last/全假→first | 同上 | O(log n) 谓词调用 | `unit/algorithm/unique_partition_test.cpp:TEST(AlgorithmUniquePartition, PartitionPointLogarithmicBoundaries)` | `[x]` |
| 55 | `sort(first,last[,comp])` | A | [alg.sort] | 升序/按 comp 排序，不稳定 | n=0..40 全尺寸；有序/逆序/全等/随机/有机/谓词；**复杂度契约**：比较次数与 std 同阶（O(n log n)，历史 O(n²) 逃逸已锁定） | comp 异常透传 | O(n log n) 比较（introsort + 插入排序阈值 16） | `unit/algorithm/complexity_dispatch_test.cpp:TEST(AlgorithmComplexity, SortFamilyComparisonsStayLogLinear)`；`unit/algorithm/complexity_dispatch_test.cpp:TEST(AlgorithmComplexity, IntrosortDepthFallbackSortsRange)`；`unit/algorithm/exception_fallback_test.cpp:TEST(AlgorithmExceptionFallback, SortPropagatesComparatorFailure)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SortInsertionSortPatterns)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SortPointerIteratorPatterns)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SortComparatorInstantiationMatrix)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SortReverseAndGreaterPointerPatterns)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, LateThrowingCallablesExerciseLoopArms)`；`unit/algorithm/sort_test.cpp:TEST(AlgorithmSort, SortAllSizesPatternsAndComparator)`；`integration/sequence_pipeline_test.cpp:TEST(SequencePipeline, SharedOwnershipSurvivesSortFindAndClear)`；`integration/sequence_pipeline_test.cpp:TEST(SequencePipeline, MoveOnlyOwnersTransferredThroughContainerAndSort)`；`integration/sequence_pipeline_test.cpp:TEST(SequencePipeline, ComparatorExceptionPropagatesAndContainerStaysValid)`；`integration/xintegration_move_chain_test.cpp:TEST(IntegrationMoveChain, MoveOnlySortUniqueAndEraseOwnershipBalanced)`；`integration/xintegration_move_chain_test.cpp:TEST(IntegrationMoveChain, UniqueToSharedOwnershipAcrossSortedContainer)` | ；`unit/algorithm/type_member_test.cpp:TEST(AlgorithmTypeMembers, ExplicitTemplateArgumentsUseDeducedAndNamedParameters)`；`tests/cxx14/algorithm/algorithm_cxx14_template_instantiation_test.cpp:TEST(AlgorithmCxx14TemplateInstantiation, ExplicitInstantiationSharesSingleAddressAcrossTUs)`；`tests/cxx14/algorithm/algorithm_cxx14_template_instantiation_test.cpp:TEST(AlgorithmCxx14TemplateInstantiation, ExplicitSpecializationsRunAcrossTUs)`；`tests/cxx14/algorithm/algorithm_cxx14_template_instantiation_test.cpp:TEST(AlgorithmCxx14TemplateInstantiation, GenericLambdaCallbacksDeduceTemplateArguments)` `[x]` |
| 56 | `stable_sort(first,last[,comp])` | A | [alg.stable_sort] | 稳定排序；分配失败回退就地归并 | 稳定性（等价元素保持原序）；n 大/小；OOM 回退；部分缓冲 adaptive 路径；元素拷贝抛异常清理；move-only 元素（2 元素最小用例/重复/逆序）；**1.1.8 对齐**：over-aligned 元素临时缓冲按 `alignof(T)` 对齐（含 `alignas(1024)` 无 256 上限，见 §13） | comp/拷贝异常透传 | O(n log n) 比较；O(n) 空间（可失败回退为 O(n log² n) 原地） | `unit/algorithm/complexity_dispatch_test.cpp:TEST(AlgorithmComplexity, SortFamilyComparisonsStayLogLinear)`；`unit/algorithm/exception_fallback_test.cpp:TEST(AlgorithmExceptionFallback, StableSortFallsBackWithoutBufferAllocation)`；`unit/algorithm/exception_fallback_test.cpp:TEST(AlgorithmExceptionFallback, StableSortWithComparatorFallsBack)`；`unit/algorithm/exception_fallback_test.cpp:TEST(AlgorithmExceptionFallback, StableSortCleansUpWhenElementCopyThrows)`；`unit/algorithm/exception_fallback_test.cpp:TEST(AlgorithmExceptionFallback, StableSortUsesSmallerBufferWhenLargeOneFails)`；`unit/algorithm/exception_fallback_test.cpp:TEST(AlgorithmExceptionFallback, StableSortCopyThrowsAfterFirstBufferElement)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SortComparatorInstantiationMatrix)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SortReverseAndGreaterPointerPatterns)`；`unit/algorithm/sort_test.cpp:TEST(AlgorithmSort, StableSortKeepsEquivalentOrder)`；`tests/cxx14/algorithm/algorithm_cxx14_align_tls_test.cpp:TEST(AlgorithmCxx14AlignTls, OverAlignedStableSortUsesAlignedBuffer)`；`tests/cxx14/algorithm/algorithm_cxx14_align_tls_test.cpp:TEST(AlgorithmCxx14AlignTls, OverWideAlignmentHasNoCap)`；`tests/cxx14/algorithm/algorithm_cxx14_align_tls_test.cpp:TEST(AlgorithmCxx14AlignTls, OverAlignedTagMoveTypeThroughBuffer)`；`tests/cxx14/algorithm/algorithm_cxx14_align_tls_test.cpp:TEST(AlgorithmCxx14AlignTls, OverAlignedBufferCleansUpOnCopyThrow)`；`tests/cxx14/algorithm/algorithm_cxx14_align_tls_test.cpp:TEST(AlgorithmCxx14AlignTls, ThreadLocalSortIsIsolated)` | ；`unit/algorithm/type_member_test.cpp:TEST(AlgorithmTypeMembers, ExplicitTemplateArgumentsUseDeducedAndNamedParameters)`；`tests/cxx14/algorithm/algorithm_cxx14_template_instantiation_test.cpp:TEST(AlgorithmCxx14TemplateInstantiation, ExplicitInstantiationSharesSingleAddressAcrossTUs)`；`tests/cxx14/algorithm/algorithm_cxx14_template_instantiation_test.cpp:TEST(AlgorithmCxx14TemplateInstantiation, ExplicitSpecializationsRunAcrossTUs)` `[x]` |
| 57 | `partial_sort(first,middle,last[,comp])` | A | [alg.partial.sort] | 前 middle-first 个为最小并有序 | middle==first 不排序；middle==last 全排序；n=0..12 全 k | comp 异常透传 | O(n log k) 比较 | `unit/algorithm/complexity_dispatch_test.cpp:TEST(AlgorithmComplexity, SortFamilyComparisonsStayLogLinear)`；`unit/algorithm/heap_select_paths_test.cpp:TEST(AlgorithmSort, PartialSortHeapSelectFunctionPointerComparator)`；`unit/algorithm/heap_select_paths_test.cpp:TEST(AlgorithmSort, PartialSortHeapSelectFunctionObjectComparator)`；`unit/algorithm/heap_select_paths_test.cpp:TEST(AlgorithmSort, PartialSortHeapSelectValueTypeComparator)`；`unit/algorithm/sort_test.cpp:TEST(AlgorithmSort, PartialSortFrontRangeSorted)` | `[x]` |
| 58 | `partial_sort_copy(first,last,rfirst,rlast[,comp])` | A | [alg.partial.sort] | 复制后部分排序；输出区间满/不满 | 输出空→立即返回；输出大于输入；谓词版 | 同上 | O(n log k) | `unit/algorithm/sort_test.cpp:TEST(AlgorithmSort, PartialSortCopyOutputBoundaries)` | `[x]` |
| 59 | `nth_element(first,nth,last[,comp])` | A | [alg.nth] | nth 位置为第 nth 小，左侧不大于、右侧不小于 | nth==last 提前返回；nth 全位置；**复杂度契约**：平均 O(n) 比较（历史实现全排序已锁定） | comp 异常透传 | 平均 O(n) 比较（introselect，堆兜底 O(n log n)） | `unit/algorithm/complexity_dispatch_test.cpp:TEST(AlgorithmComplexity, SortFamilyComparisonsStayLogLinear)`；`unit/algorithm/complexity_dispatch_test.cpp:TEST(AlgorithmComplexity, NthElementAverageLinearComparisons)`；`unit/algorithm/complexity_dispatch_test.cpp:TEST(AlgorithmComplexity, IntroselectDepthFallbackHeapSelect)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, NthElementPointerAndBothCutArms)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, NthElementComparatorInstantiation)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, NthElementGreaterPointer)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, NthElementPointerMoreCutShapes)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, NthElementDuplicateHeavy)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, LateThrowingCallablesExerciseLoopArms)`；`unit/algorithm/sort_test.cpp:TEST(AlgorithmSort, NthElementPartitionInvariant)` | `[x]` |
| 60 | `is_sorted(first,last[,comp])` | A | [alg.is.sorted] | 升序（按 comp）返回 true | 空/单元素=true；逆序/末尾破坏 | comp 异常透传 | O(n) | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, IsSortedForwardBidirectionalEdges)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, IsSortedUntilPointerDefaultEdges)`；`unit/algorithm/sort_test.cpp:TEST(AlgorithmSort, IsSortedBoundaries)` | `[x]` |
| 61 | `is_sorted_until(first,last[,comp])` | A | [alg.is.sorted] | 返回首个破坏有序的位置 | 全有序=last；空=last | 同上 | O(n) | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, IsSortedForwardBidirectionalEdges)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, IsSortedUntilComparatorEmptyEdges)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, IsSortedUntilComparatorForward)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, IsSortedUntilPointerDefaultEdges)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, IsSortedUntilMoreInstantiations)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, LateThrowingCallablesExerciseLoopArms)`；`unit/algorithm/sort_test.cpp:TEST(AlgorithmSort, IsSortedUntilReturnsBreakPoint)` | `[x]` |
| 62 | `lower_bound(first,last,value[,comp])` | A | [alg.lower.bound] | 首个不小于 value 的位置 | 空=last；全部小于=last；重复值取首 | comp 异常透传 | O(log n) 比较 | `unit/algorithm/binary_search_test.cpp:TEST(AlgorithmBinarySearch, LowerBoundPositions)` | `[x]` |
| 63 | `upper_bound(first,last,value[,comp])` | A | [alg.upper.bound] | 首个大于 value 的位置 | 空=last；重复值取尾 | 同上 | O(log n) | `unit/algorithm/binary_search_test.cpp:TEST(AlgorithmBinarySearch, UpperBoundPositions)` | `[x]` |
| 64 | `equal_range(first,last,value[,comp])` | A | [alg.equal.range] | 返回 (lower_bound, upper_bound) | 无匹配时两迭代器相等 | 同上 | O(log n) | `unit/algorithm/binary_search_test.cpp:TEST(AlgorithmBinarySearch, EqualRangePair)` | `[x]` |
| 65 | `binary_search(first,last,value[,comp])` | A | [alg.binary.search] | 是否存在等价元素 | 空=false；首尾命中 | 同上 | O(log n) | `unit/algorithm/binary_search_test.cpp:TEST(AlgorithmBinarySearch, BinarySearchMembership)` | `[x]` |
| 66 | `merge(first1,last1,first2,last2,result[,comp])` | A | [alg.merge] | 稳定归并两有序区间 | 两区间空/一空/长度 0..3 矩阵；相等元素左侧优先 | comp/赋值异常透传 | O(n+m) | `unit/algorithm/complexity_dispatch_test.cpp:TEST(AlgorithmComplexity, MergeAndSetOperationsLinearComparisons)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, InplaceMergeAdaptiveBranches)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, InplaceMergePointerEarlyReturns)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, InplaceMergePointerComparatorEndpoints)`；`unit/algorithm/merge_set_test.cpp:TEST(AlgorithmMergeSet, MergeMatrixAndLeftFirstStability)` | `[x]` |
| 67 | `inplace_merge(first,middle,last[,comp])` | A | [alg.merge] | 原地稳定归并两有序区间；缓冲失败回退 __merge_without_buffer | 空半区提前返回；**双向迭代器（std::list / cxx14::list）编译+运行（BUG-ALGO-001 回归）**；len1>len2/len2>len1 两分支；已排序；OOM 回退；1+1 元素界限；move-only 元素（1+1/2+2 最小用例）；**1.1.8 对齐**：over-aligned 元素临时缓冲按 `alignof(T)` 对齐（见 §13） | comp/拷贝/赋值异常透传 | O(n log n) 比较、O(n) 空间（可失败回退） | `unit/algorithm/exception_fallback_test.cpp:TEST(AlgorithmExceptionFallback, InplaceMergeFallsBackWithoutBuffer)`；`unit/algorithm/exception_fallback_test.cpp:TEST(AlgorithmExceptionFallback, InplaceMergeUnequalHalvesWithoutBuffer)`；`unit/algorithm/exception_fallback_test.cpp:TEST(AlgorithmExceptionFallback, InplaceMergePropagatesElementCopyFailure)`；`unit/algorithm/exception_fallback_test.cpp:TEST(AlgorithmExceptionFallback, InplaceMergeUsesSmallerBufferWhenLargeOneFails)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, InplaceMergeAdaptiveBranches)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, InplaceMergeEndpointAndBidirectional)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, InplaceMergePointerEarlyReturns)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, InplaceMergePointerComparatorEndpoints)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, InplaceMergeMoveOnlyEndpoints)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, InplaceMergeTotalEmptyRanges)`；`unit/algorithm/merge_set_test.cpp:TEST(AlgorithmMergeSet, InplaceMergeVariantsAndBidirectionalIterators)`；`tests/cxx14/algorithm/algorithm_cxx14_align_tls_test.cpp:TEST(AlgorithmCxx14AlignTls, OverAlignedInplaceMergeUsesAlignedBuffer)` | `[x]` |
| 68 | `set_union(first1,last1,first2,last2,result[,comp])` | A | [alg.set.operations] | 并集（多重集取最大重数） | 空区间；重复元素；长度 0..3 矩阵 | comp/赋值异常透传 | O(n+m) | `unit/algorithm/complexity_dispatch_test.cpp:TEST(AlgorithmComplexity, MergeAndSetOperationsLinearComparisons)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SetOperationsSecondRangeSmaller)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SetOperationsComparatorEdges)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SetOperationsPointerAndComparatorArms)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SetOperationsCompAllShapes)`；`unit/algorithm/merge_set_test.cpp:TEST(AlgorithmMergeSet, SetUnionMultisetSemantics)` | `[x]` |
| 69 | `set_intersection(...)` | A | [alg.set.operations] | 交集（取最小重数） | 无交集→空输出 | 同上 | O(n+m) | `unit/algorithm/complexity_dispatch_test.cpp:TEST(AlgorithmComplexity, MergeAndSetOperationsLinearComparisons)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SetOperationsSecondRangeSmaller)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SetOperationsComparatorEdges)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SetOperationsCompAllShapes)`；`unit/algorithm/merge_set_test.cpp:TEST(AlgorithmMergeSet, SetIntersectionMultisetSemantics)` | `[x]` |
| 70 | `set_difference(...)` | A | [alg.set.operations] | 差集（多重集重数差） | 空/全包含 | 同上 | O(n+m) | `unit/algorithm/complexity_dispatch_test.cpp:TEST(AlgorithmComplexity, MergeAndSetOperationsLinearComparisons)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SetOperationsSecondRangeSmaller)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SetOperationsComparatorEdges)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SetOperationsPointerAndComparatorArms)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SetOperationsCompAllShapes)`；`unit/algorithm/merge_set_test.cpp:TEST(AlgorithmMergeSet, SetDifferenceMultisetSemantics)` | `[x]` |
| 71 | `set_symmetric_difference(...)` | A | [alg.set.operations] | 对称差（重数差绝对值） | 无交集/相等集合→空 | 同上 | O(n+m) | `unit/algorithm/complexity_dispatch_test.cpp:TEST(AlgorithmComplexity, MergeAndSetOperationsLinearComparisons)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SetOperationsSecondRangeSmaller)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SetOperationsComparatorEdges)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SetOperationsPointerAndComparatorArms)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SetOperationsCompAllShapes)`；`unit/algorithm/merge_set_test.cpp:TEST(AlgorithmMergeSet, SetSymmetricDifferenceMultisetSemantics)` | `[x]` |
| 72 | `includes(first1,last1,first2,last2[,comp])` | A | [alg.set.operations] | 第二区间是否第一区间的子多重集 | 空第二区间=true；空第一区间且第二非空=false | 同上 | O(n+m) | `unit/algorithm/complexity_dispatch_test.cpp:TEST(AlgorithmComplexity, MergeAndSetOperationsLinearComparisons)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SetOperationsComparatorEdges)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SetOperationsPointerAndComparatorArms)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, SetOperationsCompAllShapes)`；`unit/algorithm/merge_set_test.cpp:TEST(AlgorithmMergeSet, IncludesSubMultiset)` | `[x]` |
| 73 | `make_heap(first,last[,comp])` | A | [alg.heap.operations] | 构造堆 | n=0..9 全尺寸；谓词版（大顶/小顶） | comp/swap 异常透传 | O(n) 比较 | `unit/algorithm/heap_test.cpp:TEST(AlgorithmHeap, MakeHeapAllSizesAndComparator)` | `[x]` |
| 74 | `push_heap(first,last[,comp])` | A | [alg.heap.operations] | 插入末尾元素后上浮恢复堆 | **单元素；连续 push 序列；空区间为 [alg.heap.operations] 前置条件违反（UB），不承诺**（`HUNT-R1-C3-02`：契约旧文案「空」已改正，实现与 libstdc++ 同构、均解引用 `last-1`，非本库代码缺陷） | 同上 | O(log n) | `unit/algorithm/heap_test.cpp:TEST(AlgorithmHeap, PushHeapMaintainsHeapProperty)` | `[x]` |
| 75 | `pop_heap(first,last[,comp])` | A | [alg.heap.operations] | 弹出堆顶到 last-1 并恢复堆 | 空/单元素；逐元素 pop 得降序 | 同上 | O(log n) | `unit/algorithm/heap_test.cpp:TEST(AlgorithmHeap, PopHeapYieldsDescendingOrder)` | `[x]` |
| 76 | `sort_heap(first,last[,comp])` | A | [alg.heap.operations] | 堆排序得升序 | 空/单元素；谓词版 | 同上 | O(n log n) | `unit/algorithm/heap_test.cpp:TEST(AlgorithmHeap, SortHeapSortsInPlace)` | `[x]` |
| 77 | `is_heap(first,last[,comp])` | A | [alg.heap.operations] | 是否满足堆性质 | 空/单元素=true；破坏点检测 | comp 异常透传 | O(n) | `unit/algorithm/heap_test.cpp:TEST(AlgorithmHeap, IsHeapDetectsBrokenProperty)` | `[x]` |
| 78 | `is_heap_until(first,last[,comp])` | A | [alg.heap.operations] | 返回首个破坏堆性质的位置 | 全堆=last；空=last | 同上 | O(n) | `unit/algorithm/heap_test.cpp:TEST(AlgorithmHeap, IsHeapUntilReturnsBreakPoint)` | `[x]` |
| 79 | `min(a,b[,comp])` | A | [alg.min.max] | 返回较小者（两值；C++14 返回 `const T&`，本库同为引用） | **1.0.5 B→A**：两值形态返回 `const T&`，与 C++14 std 语义等价、无调用点差异（1.0.3 的 reference_only 为公开面抽取 artifact：实体在算法支撑头定义）；**1.1.6 属性族**：C++14 下 constexpr（`CXX14_DETAIL_CONSTEXPR`；container 侧 `detail/container/algorithm.hpp` 由 worker-7 修复，见 §11）；C++14 `min(initializer_list)` 重载不提供（C 类，不属本行，见 #99） | comp 异常透传 | O(1) | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, MinMaxTernaryAndReferenceArms)`；`unit/algorithm/minmax_permutation_test.cpp:TEST(AlgorithmMinMaxPermutation, MinTwoValueReferenceSemantics)`；`tests/cxx14/algorithm/algorithm_cxx14_constexpr_return_test.cpp:TEST(AlgorithmCxx14ConstexprReturn, ConstexprMinMaxFamily)` | ；`unit/algorithm/type_member_test.cpp:TEST(AlgorithmTypeMembers, ExplicitTemplateArgumentsUseDeducedAndNamedParameters)`；`tests/cxx14/algorithm/algorithm_cxx14_template_instantiation_test.cpp:TEST(AlgorithmCxx14TemplateInstantiation, ExplicitInstantiationSharesSingleAddressAcrossTUs)`；`tests/cxx14/algorithm/algorithm_cxx14_template_instantiation_test.cpp:TEST(AlgorithmCxx14TemplateInstantiation, ExplicitSpecializationsRunAcrossTUs)` `[x]` |
| 80 | `max(a,b[,comp])` | A | [alg.min.max] | 返回较大者（两值；C++14 返回 `const T&`，本库同为引用） | **1.0.5 B→A**：同 #79（两值 `const T&` 语义等价；initializer_list 形态另为 C 类，不属本行）；**1.1.6 属性族**：C++14 下 constexpr（container 侧，见 §11） | 同上 | O(1) | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, MinMaxTernaryAndReferenceArms)`；`unit/algorithm/minmax_permutation_test.cpp:TEST(AlgorithmMinMaxPermutation, MaxTwoValueReferenceSemantics)`；`tests/cxx14/algorithm/algorithm_cxx14_constexpr_return_test.cpp:TEST(AlgorithmCxx14ConstexprReturn, ConstexprMinMaxFamily)` | ；`unit/algorithm/type_member_test.cpp:TEST(AlgorithmTypeMembers, ExplicitTemplateArgumentsUseDeducedAndNamedParameters)`；`tests/cxx14/algorithm/algorithm_cxx14_template_instantiation_test.cpp:TEST(AlgorithmCxx14TemplateInstantiation, ExplicitInstantiationSharesSingleAddressAcrossTUs)`；`tests/cxx14/algorithm/algorithm_cxx14_template_instantiation_test.cpp:TEST(AlgorithmCxx14TemplateInstantiation, ExplicitSpecializationsRunAcrossTUs)` `[x]` |
| 81 | `min_element(first,last[,comp])` | A | [alg.min.max] | 最小元素迭代器（首个） | 空=last；谓词版空=last；**1.1.6 属性族**：C++14 下 constexpr（见 §11） | comp 异常透传 | O(n) | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, MinMaxElementComparatorUpdates)`；`unit/algorithm/minmax_permutation_test.cpp:TEST(AlgorithmMinMaxPermutation, MinElementFirstOccurrence)`；`tests/cxx14/algorithm/algorithm_cxx14_constexpr_return_test.cpp:TEST(AlgorithmCxx14ConstexprReturn, ConstexprMinMaxFamily)` | `[x]` |
| 82 | `max_element(first,last[,comp])` | A | [alg.min.max] | 最大元素迭代器（首个） | 空=last；谓词版空=last；**1.1.6 属性族**：C++14 下 constexpr（见 §11） | 同上 | O(n) | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, MinMaxElementComparatorUpdates)`；`unit/algorithm/minmax_permutation_test.cpp:TEST(AlgorithmMinMaxPermutation, MaxElementFirstOccurrence)`；`tests/cxx14/algorithm/algorithm_cxx14_constexpr_return_test.cpp:TEST(AlgorithmCxx14ConstexprReturn, ConstexprMinMaxFamily)` | `[x]` |
| 83 | `minmax_element(first,last[,comp])` | A | [alg.min.max] | 返回 (最小,最大) 迭代器对；两两比较策略 | 空={last,last}；n=0..10 全尺寸/奇偶；谓词版；**复杂度契约**：比较次数 ≤ ceil(3(n-1)/2)；**1.1.6 属性族**：C++14 下 constexpr（见 §11） | 同上 | O(n) 比较（约 3n/2） | `unit/algorithm/complexity_dispatch_test.cpp:TEST(AlgorithmComplexity, MinMaxElementThreeHalvesBound)`；`unit/algorithm/minmax_permutation_test.cpp:TEST(AlgorithmMinMaxPermutation, MinMaxElementAllSizesAndComplexity)`；`tests/cxx14/algorithm/algorithm_cxx14_constexpr_return_test.cpp:TEST(AlgorithmCxx14ConstexprReturn, ConstexprMinMaxFamily)` | `[x]` |
| 84 | `minmax(a,b[,comp])` | A | [alg.min.max] | 返回 (min,max) 对 | **1.1.6 B→A**：自 1.1.1 起返回 `pair<const T&,const T&>`（C++14 语义等价、无调用点差异；旧「C++98 按值返回 `pair<T,T>`」文案过时，1.1.6 订正）；**1.1.6 属性族**：C++14 下 constexpr（1.1.6 补，见 §11）；initializer_list 形态 C 类不提供（见 #99） | 同上 | O(1) | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, MinMaxTernaryAndReferenceArms)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, MinMaxComparatorBothArms)`；`unit/algorithm/minmax_permutation_test.cpp:TEST(AlgorithmMinMaxPermutation, MinMaxReturnsValuePair)`；`unit/algorithm/minmax_permutation_test.cpp:TEST(AlgorithmMinMaxPermutation, MinMaxReturnsReferencePair)`；`tests/cxx14/algorithm/algorithm_cxx14_constexpr_return_test.cpp:TEST(AlgorithmCxx14ConstexprReturn, ConstexprMinMaxFamily)`；`tests/cxx14/algorithm/algorithm_cxx14_constexpr_return_test.cpp:TEST(AlgorithmCxx14ConstexprReturn, AutoAndDecltypeAutoDeduction)` | ；`unit/algorithm/type_member_test.cpp:TEST(AlgorithmTypeMembers, ExplicitTemplateArgumentsUseDeducedAndNamedParameters)`；`tests/cxx14/algorithm/algorithm_cxx14_template_instantiation_test.cpp:TEST(AlgorithmCxx14TemplateInstantiation, GenericLambdaCallbacksDeduceTemplateArguments)` `[x]` |
| 85 | `lexicographical_compare(first1,last1,first2,last2[,comp])` | A | [alg.lex.comparison] | 字典序比较，仅在第一区间长度内比较 | 空/前缀关系/首差异；谓词版 | comp 异常透传 | O(n) | `unit/algorithm/minmax_permutation_test.cpp:TEST(AlgorithmMinMaxPermutation, LexicographicalCompare)` | `[x]` |
| 86 | `next_permutation(first,last[,comp])` | A | [alg.permutation.generators] | 下一个字典序排列；无则回绕为最小并返回 false | 空/单元素/全同→false；长降序后缀扫描；回绕；谓词版（Greater 定义序） | comp 异常透传 | O(n) 交换、O(n) 比较 | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, PermutationEmptyAndSingleVectorIterators)`；`unit/algorithm/minmax_permutation_test.cpp:TEST(AlgorithmMinMaxPermutation, NextPermutationAndWrapAround)` | `[x]` |
| 87 | `prev_permutation(first,last[,comp])` | A | [alg.permutation.generators] | 上一个字典序排列；无则回绕为最大并返回 false | 空/单元素/全同；谓词版 Greater 序下 {1,2,3} 的 prev={1,3,2} 且返回 true（与 std 一致） | 同上 | O(n) | `unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, PermutationEmptyAndSingleVectorIterators)`；`unit/algorithm/minmax_permutation_test.cpp:TEST(AlgorithmMinMaxPermutation, PrevPermutationAndWrapAround)` | `[x]` |
| 88 | `accumulate(first,last,init[,op])` | A | [numeric.ops] accumulate | 从左到右累加/op 折叠 | 空=init；单元素；自定义 op | op 异常透传 | O(n) | `unit/algorithm/numeric_test.cpp:TEST(AlgorithmNumeric, AccumulateFoldsLeftToRight)` | ；`unit/algorithm/type_member_test.cpp:TEST(AlgorithmTypeMembers, ExplicitTemplateArgumentsUseDeducedAndNamedParameters)`；`tests/cxx14/algorithm/algorithm_cxx14_template_instantiation_test.cpp:TEST(AlgorithmCxx14TemplateInstantiation, ExplicitInstantiationSharesSingleAddressAcrossTUs)`；`tests/cxx14/algorithm/algorithm_cxx14_template_instantiation_test.cpp:TEST(AlgorithmCxx14TemplateInstantiation, ExplicitSpecializationsRunAcrossTUs)`；`tests/cxx14/algorithm/algorithm_cxx14_template_instantiation_test.cpp:TEST(AlgorithmCxx14TemplateInstantiation, GenericLambdaCallbacksDeduceTemplateArguments)` `[x]` |
| 89 | `inner_product(first1,last1,first2,init[,op1,op2])` | A | [numeric.ops] inner_product | 内积/广义折叠 | 空=init；自定义 op | 同上 | O(n) | `unit/algorithm/numeric_test.cpp:TEST(AlgorithmNumeric, InnerProductAndCustomOperations)` | `[x]` |
| 90 | `partial_sum(first,last,result[,op])` | A | [numeric.ops] partial_sum | 前缀和/前缀折叠 | 空；单元素；自定义 op；返回新尾 | 同上 | O(n) | `unit/algorithm/numeric_test.cpp:TEST(AlgorithmNumeric, PartialSumPrefixesAndCustomOperation)`；`unit/algorithm/numeric_test.cpp:TEST(AlgorithmNumeric, EmptyCustomOperationVersions)` | `[x]` |
| 91 | `adjacent_difference(first,last,result[,op])` | A | [numeric.ops] adjacent_difference | 相邻差/相邻折叠；首元素原样 | 空；单元素；自定义 op | 同上 | O(n) | `unit/algorithm/numeric_test.cpp:TEST(AlgorithmNumeric, AdjacentDifferenceKeepsFirstElement)`；`unit/algorithm/numeric_test.cpp:TEST(AlgorithmNumeric, EmptyCustomOperationVersions)` | `[x]` |
| 92 | `iota(first,last,value)` | A | [numeric.ops] iota | 从 value 递增填充（返回 void） | 空区间；value 递增 | 赋值异常透传 | O(n) | `unit/algorithm/numeric_test.cpp:TEST(AlgorithmNumeric, IotaIncrementsFromValue)` | `[x]` |
| 93 | `clamp(v,lo,hi)` | C | [alg.clamp]（C++17） | C++17 新增，超出 C++14 目标范围 → 不提供 | 负向 `neg_clamp_not_provided.cpp` | — | — | negative/algorithm/neg_clamp_not_provided.cpp | `[x]` |
| 94 | `sample(first,last,out,n,g)` | C | [alg.random.sample]（C++17） | C++17 新增 → 不提供 | 负向 `neg_sample_not_provided.cpp` | — | — | negative/algorithm/neg_sample_not_provided.cpp | `[x]` |
| 95 | `for_each_n(first,n,f)` | C | [alg.foreach]（C++17） | C++17 新增 → 不提供 | 负向 `neg_for_each_n_not_provided.cpp` | — | — | negative/algorithm/neg_for_each_n_not_provided.cpp | `[x]` |
| 96 | `reduce(first,last[,init,op])` | C | [numeric.ops]（C++17） | C++17 新增 → 不提供 | 负向 `neg_reduce_not_provided.cpp` | — | — | negative/algorithm/neg_reduce_not_provided.cpp | `[x]` |
| 97 | `gcd(a,b) / lcm(a,b)` | C | [numeric.ops]（C++17） | C++17 新增 → 不提供 | 负向 `neg_gcd_lcm_not_provided.cpp` | — | — | negative/algorithm/neg_gcd_lcm_not_provided.cpp | `[x]` |
| 98 | `search(first,last,searcher)（C++17 searcher 重载）` | C | [alg.search]（C++17） | Boyer-Moore 等 searcher 形态 C++17 新增 → 不提供 | 负向 `neg_search_searcher_not_provided.cpp` | — | — | negative/algorithm/neg_search_searcher_not_provided.cpp | `[x]` |
| 99 | `min/max/minmax(initializer_list)` | C | [alg.min.max]（C++11） | initializer_list 重载需花括号实参语法，C++98 无法书写/模拟 → 不提供（**1.1.11 N2 保留/C**：C++14 合法、纯 C++98 不可表达；替代写法：两值 min/max/minmax 或手写循环/数组，见 §16.5） | 负向 `neg_minmax_initializer_list_not_provided.cpp` 改为花括号三值调用（`cxx14::min({a,b,c})`），两编译器均 `no matching function`；宿主 `std::min({a,b,c})` 对拍通过 | — | — | negative/algorithm/neg_minmax_initializer_list_not_provided.cpp | `[x]` |
| 100 | `random_shuffle(first,last[,gen])` | D | [alg.random.shuffle]（C++14 弃用/C++17 移除） | **D 政策不提供；1.1.11 取消负向锁定（N3 释放）**：C++14 仍保留该名（仅弃用）、不属“C++14 明确不提供”，故按 N3 释放负向锁定且不改 D 为 N1；按 P6 政策不提供；替代写法：`shuffle(first,last,gen)` | 1.1.11 起无负向锁定（N3 释放）；原 `neg_random_shuffle_not_provided.cpp` 已删 | — | — | —（原 `neg_random_shuffle_not_provided.cpp` 已删） | `[x]` |
| 101 | `安装期/迭代器辅助：iter_swap / swap（来自 detail 公共名转出）` | A | [alg.swap] | iter_swap 交换两迭代器所指；swap 交换值 | 经公开聚合头可用；被 reverse/rotate/sort 等复用 | swap 异常透传 | O(1) | `unit/algorithm/complexity_dispatch_test.cpp:TEST(AlgorithmComplexity, ReverseRotateWritesLinear)`；`unit/algorithm/copy_move_fill_test.cpp:TEST(AlgorithmCopyMoveFill, IterSwapAndSwapUsePublicProtocol)` | `[x]` |
| 102 | `排序族随机访问约束` | A | [algorithms.general] | sort/partial_sort/nth_element 要求 RandomAccessIterator；不符合时诚实编译失败 | 负向 `neg_sort_forward_iterator.cpp`（1.1.9）＋ `neg_algorithm_stable_sort_forward_iterator.cpp` / `neg_algorithm_nth_element_forward_iterator.cpp`（1.1.11 补齐 N1；std::list 被拒绝） | — | — | `unit/algorithm/complexity_dispatch_test.cpp:TEST(AlgorithmComplexity, SortingRequiresRandomAccessIteratorPositiveForm)` | `[x]` |

> 注：`copy/copy_backward/copy_n/fill/fill_n/equal/lexicographical_compare/min/max/find/find_if/count/count_if/lower_bound/upper_bound/equal_range/binary_search/make_heap/push_heap/pop_heap/sort_heap/iter_swap/swap_ranges` 的定义在 `detail/container/algorithm.hpp`（detail 不进覆盖率分母），但**公开形态由 algorithm.hpp 提供**且属 [algorithms] 契约，本表按公开接口登记；测试经公开聚合头调用（`test_purity.py` 禁止 detail include）。

## 2. oracle 双标准差分清单

> **历史记录**：旧 `tests/unit/algorithm/oracle/` 双标准差分资产已随测试重写移除；
> 本轮契约证据见 §1「测试用例」列的 `// CONTRACT:` 标记对账（`python3 tools/check_contract_refs.py --repo . --module algorithm`）。

## 3. 负向测试清单（16 条，g++ 15.2 与 clang++ 22.1 全部 PASS；1.1.11 修订）

> 1.1.11 按 `docs/1.1.11计划书.md` §3 对 1.1.10 基线 21 条重分类：**N1 13 条、N2 3 条、N3 0 条（清零）**；删除 7 条 N3（`_Temporary_buffer` 6 条 + `random_shuffle` 1 条）、新增 2 条 N1（`stable_sort`/`nth_element` 前向迭代器被拒）、保留 14 条（其中 `minmax` 花括号负向为 N2 改写）。依据与替代写法见 §16 与 `docs/验证/1.1.11/algorithm.md`。

| # | 类 | 契约点 | 用例文件 | NEG-EXPECT（措辞无关正则） | 期望 |
|---|---|---|---|---|---|
| 1 | N1 | clamp（C++17 超出目标） | `tests/negative/algorithm/neg_clamp_not_provided.cpp` | `is not a member of\|no member named` | 编译失败（`NEG-LINE` 定位） |
| 2 | N1 | sample（C++17） | `tests/negative/algorithm/neg_sample_not_provided.cpp` | `is not a member of\|no member named` | 编译失败（`NEG-LINE` 定位） |
| 3 | N1 | gcd/lcm（C++17 [numeric.ops]） | `tests/negative/algorithm/neg_gcd_lcm_not_provided.cpp` | `is not a member of\|no member named` | 编译失败（`NEG-LINE` 定位） |
| 4 | N1 | for_each_n（C++17） | `tests/negative/algorithm/neg_for_each_n_not_provided.cpp` | `is not a member of\|no member named` | 编译失败（`NEG-LINE` 定位） |
| 5 | N1 | reduce（C++17 <numeric>） | `tests/negative/algorithm/neg_reduce_not_provided.cpp` | `is not a member of\|no member named` | 编译失败（`NEG-LINE` 定位） |
| 6 | N1 | search 的 C++17 searcher 重载 | `tests/negative/algorithm/neg_search_searcher_not_provided.cpp` | `no matching function\|no match for` | 编译失败（`NEG-LINE` 定位；三参 search(searcher) 无匹配） |
| 7 | N1 | sort 要求随机访问迭代器（forward 被拒绝；#102） | `tests/negative/algorithm/neg_sort_forward_iterator.cpp` | `no matching function\|no match for .operator-\|invalid operands` | 编译失败（`NEG-LINE` 定位） |
| 8 | N1 | stable_sort 要求随机访问迭代器（1.1.11 补；#56/#102） | `tests/negative/algorithm/neg_algorithm_stable_sort_forward_iterator.cpp` | `no match for .operator-\|invalid operands\|no matching function` | 编译失败（`NEG-LINE` 定位；std::list 被 `_RandomAccessIterator` 拒绝） |
| 9 | N1 | nth_element 要求随机访问迭代器（1.1.11 补；#59/#102） | `tests/negative/algorithm/neg_algorithm_nth_element_forward_iterator.cpp` | `no matching function\|no match for .operator-\|invalid operands` | 编译失败（`NEG-LINE` 定位；std::list 被 `_RandomAccessIterator` 拒绝） |
| 10 | N2 | move（B 类边界：无 tag 的类类型被拒绝；#25/#26） | `tests/negative/algorithm/neg_algorithm_move_requires_tag.cpp` | `no matching function\|no match for .operator=\|no viable overloaded` | 编译失败（`NEG-LINE` 定位；C++14 合法、C++98 无右值引用/移动重载；替代写法见 §16.5） |
| 11 | N2 | shuffle 引擎须非 const 左值（B 类边界；#46） | `tests/negative/algorithm/neg_algorithm_shuffle_temporary_engine.cpp` | `no matching (function\|member function)\|no match for .call\|no matching function for call\|cannot bind` | 编译失败（`NEG-LINE` 定位；C++14 `std::shuffle` 接受 URBG 右值、C++98 无转发引用；替代写法见 §16.5） |
| 12 | N2 | min/max/minmax 的 initializer_list/三值形态（C 类；#99） | `tests/negative/algorithm/neg_minmax_initializer_list_not_provided.cpp` | `no matching function\|no match for` | 编译失败（`NEG-LINE` 定位；C++14 合法、花括号语法 C++98 不可表达；`cxx14::min({a,b,c})` 无匹配） |
| 13 | N1 | over-aligned 临时缓冲区不改成字节拷贝捷径（#51/#56/#67） | `tests/negative/algorithm/neg_algorithm_overaligned_private_copy.cpp` | `is private\|within this context\|private constructor\|cannot access` | 编译失败（`NEG-LINE` 定位；`alignas(64)` 平凡可复制但拷贝构造/赋值 private） |
| 14 | N1 | TLS/over-aligned 不豁免元素可构造/可赋值要求（#51/#56/#67） | `tests/negative/algorithm/neg_algorithm_overaligned_thread_local_deleted_copy.cpp` | `use of deleted\|deleted function\|deleted constructor\|no matching constructor\|no matching function` | 编译失败（`NEG-LINE` 定位；`thread_local alignas(64)` 拷贝/移动删除且无 tag） |
| 15 | N1 | 公开算法名只位于 `cxx14` 命名空间，不向全局命名空间泄露（#55/#79 等） | `tests/negative/algorithm/neg_algorithm_global_namespace_no_leak.cpp` | `not a member of '::'\|no member named 'sort'\|not declared in this scope\|has not been declared\|no matching function\|no match for` | 编译失败（`NEG-LINE` 定位；不注入 `using namespace std` 或全局别名） |
| 16 | N1 | 两值 `min/max/minmax` 要求同一 `_Tp`，不做隐式转换（#79/#80/#84） | `tests/negative/algorithm/neg_algorithm_min_mixed_types.cpp` | `no matching function\|deduced conflicting types\|no match for` | 编译失败（`NEG-LINE` 定位；`min(int, long)` 推导冲突，与 GCC 6.4 同构） |

运行：`python3 tools/run_negative_tests.py --repo . --module algorithm --cxx g++` / `--cxx clang++` → **16/16 PASS**（g++ 15.2.0、clang++ 22.1.2；1.1.10 基线为 21/21，1.1.9 为 17/17）。每文件 `NEG-LINE` 指向真实诊断行；C++14 用例带 `// NEG-STD: c++14`。

## 4. 覆盖率记录（公开接口口径，v8.3 实测）

> **历史记录**：以下为测试重写前的覆盖率数字（旧测试体系），已失效、不再维护。
> 本轮重写后的实测以 `python3 tools/coverage_report.py --module algorithm --gate` 输出为准；本文件不固化新数字。

## 5. 先红后绿（mutation + 签名探针）证据

> **历史记录**：旧先红后绿（mutation）证据由已移除的变异工具采集，仅存档、不再执行；
> 本轮测试有效性由契约标记对账（§1）与覆盖率门禁（§4）承担。

## 6. 复杂度契约断言（模块重点）

机制：`complexity_test.cpp`（cxx14 侧，C++98）+ `oracle/complexity_stdref.cpp`（std 侧，C++14）共享场景表 `oracle/complexity_scenarios.inc`；`Tracked` 元素计比较/拷贝/swap，指针计数器谓词计调用；42 个场景。断言：

1. **同阶**：对每个场景 `cxx_primary <= 10*std_primary + 1000` 且反向亦成立（primary=比较/谓词/二元运算），aux（写入）同理；
2. **语义**：确定性结果 checksum 与 std 逐位相同（大规模正确性，n 最大 4096）；
3. **非空转**：每场景两侧至少一个计数 > 0；
4. **场景覆盖**：≥36 个场景，且必须包含 sort_random/stable_sort_random/nth_element/sort_heap（历史 3 条复杂度缺陷位置）。

实测（`complexity_test.cpp` 输出，n=2048 排序/1024 稳定排序/1024 堆/4096 查找等）：

| 场景 | std 比较/主操作 | cxx14 比较 | 比值 | std 写入 | cxx14 写入 |
|---|---|---|---|---|---|
| `sort_random` | 25797 | 25797 | 1.00 | 13235 | 20999 |
| `sort_sorted` | 24853 | 24853 | 1.00 | 6266 | 6772 |
| `sort_reverse` | 18698 | 18698 | 1.00 | 7164 | 9464 |
| `sort_same` | 16779 | 16779 | 1.00 | 11262 | 25598 |
| `sort_organic` | 21228 | 21228 | 1.00 | 10440 | 19614 |
| `sort_compare` | 25933 | 25933 | 1.00 | 13359 | 20985 |
| `stable_sort_random` | 10008 | 10008 | 1.00 | 13539 | 14050 |
| `partial_sort` | 19277 | 19277 | 1.00 | 26828 | 27534 |
| `partial_sort_copy` | 19364 | 19364 | 1.00 | 26526 | 28647 |
| `nth_element` | 5521 | 5521 | 1.00 | 1037 | 3099 |
| `make_heap` | 1688 | 1688 | 1.00 | 3330 | 3330 |
| `pop_heap` | 10 | 10 | 1.00 | 14 | 14 |
| `push_heap` | 10 | 10 | 1.00 | 13 | 13 |
| `sort_heap` | 8911 | 8911 | 1.00 | 13013 | 13013 |
| `is_heap` | 1023 | 1023 | 1.00 | 0 | 0 |
| `is_sorted` | 4095 | 4095 | 1.00 | 0 | 0 |
| `minmax_element` | 6142 | 6142 | 1.00 | 0 | 0 |
| `binary_search` | 13 | 13 | 1.00 | 0 | 0 |
| `merge` | 2047 | 2047 | 1.00 | 2048 | 2048 |
| `inplace_merge` | 2047 | 2047 | 1.00 | 4096 | 5120 |
| `set_operations` | 3070 | 3070 | 1.00 | 2048 | 2048 |
| `includes` | 2046 | 2046 | 1.00 | 0 | 0 |
| `lexicographical_compare` | 1 | 1 | 1.00 | 0 | 0 |
| `find` | 4096 | 4096 | 1.00 | 0 | 0 |
| `find_if` | 1 | 1 | 1.00 | 0 | 0 |
| `equal` | 4096 | 4096 | 1.00 | 0 | 0 |
| `search` | 4096 | 4096 | 1.00 | 0 | 0 |
| `partition` | 4096 | 4096 | 1.00 | 1024 | 6141 |
| `stable_partition` | 4096 | 4096 | 1.00 | 10239 | 10238 |
| `reverse` | 0 | 0 | 1.00 | 2048 | 6144 |
| `rotate` | 0 | 0 | 1.00 | 4095 | 12285 |
| `unique` | 4095 | 4095 | 1.00 | 1023 | 1023 |
| `remove` | 4096 | 4096 | 1.00 | 4048 | 4048 |
| `copy` | 0 | 0 | 1.00 | 4096 | 4096 |
| `fill` | 0 | 0 | 1.00 | 4096 | 4096 |
| `transform` | 4096 | 4096 | 1.00 | 4096 | 4096 |
| `accumulate` | 4096 | 4096 | 1.00 | 0 | 0 |
| `inner_product` | 2048 | 2048 | 1.00 | 0 | 0 |
| `partial_sum` | 4095 | 4095 | 1.00 | 8192 | 8192 |
| `adjacent_difference` | 4095 | 4095 | 1.00 | 12287 | 16382 |
| `replace` | 4096 | 4096 | 1.00 | 41 | 41 |
| `is_permutation` | 8193 | 10208 | 1.25 | 0 | 0 |

> 结论：排序族 6 个场景（sort_random/sorted/reverse/same/organic/compare）**比较次数与 std 逐字节相同**（25797/25797 等），stable_sort/partial_sort/nth_element/堆族/归并/集合/极值全部 1.00；`is_permutation` 1.25（O(n²) 实现内的常数差异，同阶）。写入次数差异来自 C++98 无移动语义（拷贝替代移动），但同阶，符合 B 类边界预期。

## 7. 已知差异 / 新发现缺陷

1. **BUG-ALGORITHM-001（已修复，`HUNT-R1-C3-03` 复核）**：原缺陷为 cxx14 算法的 tag 分派拒绝宿主 `std::` 迭代器（`cxx14::find_end/reverse/rotate` 传 `std::vector/list` 迭代器编译失败），与 BUG-CONTAINER-SEQ-001 / 已修 BUG-ITERATOR-001 同族。现由 `include/cxx14/iterator/iterator.hpp` 的 `__host_iterator_tag` / `__iterator_category_of` 把宿主 `std::*_iterator_tag` 归一为 `cxx14::*_iterator_tag`，实测 84/84 个公开算法形态对 `std::vector<int>::iterator` 编译+运行通过（含 `find_end`/`reverse`/`rotate`）。旧「测试用自有 `tagged_iterator` 夹具避开该缺陷」的叙述已过时删除；契约 A 类「接受任意满足概念的迭代器」照常成立。**派生 tag 面（`HUNT-R2-B-01`）**：`iterator_category` **派生自** `std::*_iterator_tag` 的宿主迭代器（如 range-v3 的 `contiguous_iterator_tag : std::random_access_iterator_tag`）曾因 `__host_iterator_tag` 只用精确特化而在 12 个入口被拒；**已修复（`c05a58a`）**：按「派生自 std 迭代器类别的宿主迭代器按类别归一化」承诺（`__host_iterator_tag` 对类 tag 用 `cxx14::is_base_of` 逐级归一），回归 `tests/regression/iterator/hunt_r2_b_01_test.cpp`（12 入口编译+结果），详见 `iterator.md` §6-11。
2. **B 类边界（文档化差异，非缺陷）**：`move/move_backward` 的 tag 载体（类元素须实现 tag 移动赋值；move-only 不支持，BUG-ALGO-009 已文档化 + 负向锁定）；`shuffle` 引擎接口为 `gen(n)`；`random_shuffle`/无引擎 `shuffle` 按 D 政策不提供（1.1.11 负向锁定按 N3 释放，见 §16）；C++17 名字（clamp/sample/for_each_n/reduce/gcd/lcm/searcher）C 类不提供。（`minmax(2 值)` 自 1.1.1 起已返回 `pair<const T&,const T&>`，不属边界；1.1.6 已升 A，见 §11。）内部类 `_Temporary_buffer` 为归并缓冲实现细节：拷贝构造/赋值保持私有（1.1.7 曾以 C++98/C++14 双档负向锁定，1.1.11 按 N3 释放，见 §16），不承诺作为公开接口；`_Temporary_buffer` 不派生、无语义 override 面。
3. **BUG-ALGO-001..009**（历史缺陷）已由基线修复提交 `51093c6` 修复；本模块回归覆盖见 `sort_heap_test.cpp`（复杂度/等价性）、`modify_test.cpp`（stable_partition 单元素）、`search_test.cpp`（find_end 谓词版）。
4. **1.1.8 对齐缺陷（已修复，P0）**：`__get_temporary_buffer` 原先对所有元素统一用 `::operator new` 取原始存储；在 C++98/C++11/C++14 档 `::operator new` 只保证基础对齐（`alignof(long double)`，i386 为 4、x86-64 为 16），over-aligned 元素（如 `alignas(64)`/`alignas(1024)`）被静默放进未对齐地址（UB），影响 `stable_sort`/`stable_partition`/`inplace_merge` 的临时缓冲。1.1.8 改为与 `cxx14::allocator` 扩展对齐路径同一判据与助手（`detail/container/allocator.hpp` 的 `__aligned_alloc`/`__aligned_free`），基础对齐类型仍走 `::operator new/delete`；`__return_temporary_buffer` 对称分支并补空指针守卫。正向证据：`AlgorithmCxx14AlignTls.*` 7 TEST（含 `alignas(1024)` 无 256 上限、拷贝抛异常清理、TLS 隔离）；负向 #14/#15；i386/64 位 ABI 探针 8 组。详见 §13 与 `docs/验证/1.1.8/algorithm.md`。

5. **1.1.9 声明与链接复核（P0=0 / P1=0）**：公开函数全部为模板或 `inline`（header-only）；`nm -C` 对辅助 TU 目标文件显示模板/内联公开函数均为弱符号 `W`、无 `cxx14::*` 强符号 `T`，两 TU 函数地址逐项相等且流水线结果一致（`algorithm_cxx14_linkage_test` 3 TEST；1.1.9 跨 TU 用例）。GCC 6.4 的 `__lg` 为 6 个 `constexpr` 重载（`bits/stl_algobase.h:999-1021`），本实现为 `int`/`long` 两个 `inline` 重载 + 模板兜底（`algorithm.hpp:147/151/160`，C++14 档亦非 `constexpr`）；`__lg` 仅内部使用、非公开 API，沿用 1.1.6 限定的实现定义 B 边界，不新增契约行（详见 §14.1）。`generate`/`generate_n` 的 `tag<_Generator>` 重载仍为 1.1.6 已登记 B；无 inline 变量、无匿名 namespace、无 `using` 导出；负向 #16 锁定全局命名空间无泄漏、#17 锁定 `min` 混合类型不可推导。详见 §14 与 `docs/验证/1.1.9/algorithm.md`。

6. **1.1.10 类型/成员/模板属性复核（P0=0 / P1=0）**：公开算法/数值头无公开类/结构体/枚举类型（唯一 class 模板为内部 `_Temporary_buffer`）；无静态/非静态数据成员、无别名模板/变量模板、无类级 `final`、无访问限定外的隐藏成员；`_Temporary_buffer` 保持 GCC 6.4 形状（私有拷贝构造+私有拷贝赋值、protected 三成员、`size()/requested_size()` const、`begin()/end()` 非 const、用户 (first,last) 构造/析构、非聚合、无默认构造/不可拷贝/不可移动/标准布局/非平凡/不可平凡复制；与 GCC 6.4 唯一不可观察差异：私有拷贝赋值返回 `_Temporary_buffer&` 而非 `void`）；`detail/container/algorithm.hpp` 内部模板 `__less_hetero`/`__is_proxy_reference`/`__move_value_result`/`__move_value` 为完整类/成员模板且住于 `namespace cxx14`（非匿名/无静态数据）；9 个公开模板特化的 `extern template`+显式实例化跨 TU 地址一致、结果一致；泛型 lambda 经 `sort`/`transform`/`accumulate`/`find_if`/`all_of`/`any_of`/`for_each`/`minmax`/`shuffle`/`generate` 推导无 SFINAE 失败。负向 #18–#21 锁定访问控制/非聚合/非 const 成员边界；既有 1.1.6–1.1.9 结论不回退。详见 §15 与 `docs/验证/1.1.10/algorithm.md`。

7. **1.1.11 负向用例修订（task-263，库源码零改动）**：按 `docs/1.1.11计划书.md` §3 的 N1/N2/N3 规则复核 1.1.10 基线 21 条负向：删除 7 条 N3（`_Temporary_buffer` 内部类 6 条 + `random_shuffle` 1 条）、新增 2 条 N1（`stable_sort`/`nth_element` 前向迭代器被拒）、保留 14 条；N3 清零。`random_shuffle` 释放后 #100 保持 D 并注明取消负向锁定（不改 D 为 N1）；#47 同步 D 政策不提供；#99 `min/max/minmax(initializer_list)` 保留 C/N2 并改写花括号实参负向；`move`/`shuffle` 保留 B/N2 并补替代写法；`_Temporary_buffer` 正测保留并注明形状取自 GCC 6.4 非 C++14 强制项。详见 §16 与 `docs/验证/1.1.11/algorithm.md`。

## 8. 验收核对清单

- [x] 所有公开接口在本文件有行（102 行：A 90 / B 3 / C 7 / D 2；1.1.11 将 #47 由 C 改 D、#100 保持 D，A/B 行数不变；1.1.6 复核后计数；1.1.10 复核后仍为 102 行）
- [x] 每行有标准条款、语义/边界、测试证据（gtest / oracle / 负向 / mutation）
- [x] 23 个 unit 测试 TU（另 1 个辅助 TU）/ 270 个 gtest 用例 + 9 个 cxx14 TU（7 个测试 TU + 2 个辅助 TU、2 个共享头）/ 38 个 gtest 用例全绿（1.1.10 本机独立 CMake/Ninja 构建 `ctest -R 'cxx14_test_(unit|cxx14)_algorithm'` **30/30 PASS**（unit 23 + cxx14 7）；1.1.11 本机独立 CMake/Ninja 全量构建 1096/1096 步 0 warning/0 error、`ctest -j2` **509/509 PASS**（4.36 s）；1.1.9 为 22 unit TU / 266 用例 + 6 cxx14 TU / 31 用例、27/27 PASS；1.1.8 为 4 个 cxx14 TU / 28 用例、26/26 PASS；历史 2026-12-11 于 main `519a21bf` 实测 16 TU/201 用例；1.1.6 轻量验证见 §11，1.1.7 轻量验证见 §12，1.1.8 见 §13，1.1.9 见 §14，1.1.10 见 §15）
- [x] oracle 双标准：29 值语义 + 42 复杂度场景，两侧逐名同值
- [x] 负向 **16/16 PASS**（g++ 15.2.0 与 clang++ 22.1.2；措辞无关正则，不绑定编译器；1.1.11 修订：删 7 条 N3、增 2 条 N1、保留 14 条，见 §16；1.1.7–1.1.10 历史新增见 §12–§15）
- [x] `coverage_report.py --module algorithm --gate` PASS（line 100% / branch 100%，21 条例外登记，两数分布见 §4）
- [x] `test_purity.py --module algorithm --gate` PASS
- [x] mutation 2 条 KILLED（含仅由复杂度断言杀死 1 条）
- [x] 复杂度断言：42 场景同阶 + checksum；排序族比较次数与 std 逐字节相同
- [x] 1.1.6/1.1.7 未修改库代码；1.1.8 在 algorithm 写域修改 `include/cxx14/algorithm/algorithm.hpp`（P0 over-aligned 临时缓冲区对齐修复，见 §13）；1.1.9 未改库代码（`include/cxx14/algorithm/**` 零差异），仅新增 2-TU 链接用例/负向用例 + 本契约 + 报告；1.1.10 同样未改库代码（`include/cxx14/algorithm/**` 与 `include/cxx14/detail/container/algorithm.hpp` 零差异），仅新增类型/成员/模板属性测试、显式实例化 2-TU 用例、负向 4 条 + 本契约 + 报告；共享平台头/其它模块/`numeric.hpp`/`tests/CMakeLists.txt` 未改；1.1.11 同样未改库源码（`include/**` 零差异），仅修订 `tests/negative/algorithm/**`、本契约与报告（负向用例重分类/删增，见 §16）

---

生成时间：2026-12-03；构建：本 worktree `build-cov`（g++ 15.2.0，`-std=c++98` 被测侧 / `-std=c++14` 参考侧）。

## 9. 1.0.5 B 类边界复核（task-26）

> 输入：`docs/API分析/api-surface/classification/core.csv` algorithm 模块 B 行 **9** 条（minmax-value 6 / move-tag 2 / shuffle 1）；逐行处置见 `docs/API分析/api-surface/b-actions/core.csv`（`disposition` 列），摘要见 `b-actions/core.md` §3。
> 口径：B = 可复现边界（C++98 语言/宿主限制），**不得当 A 等价**；1.0.5 只做边界可复现化与证据固化，除下表升级项外保留 B。

| 组 | B 行 | 处置 | 可复现边界（C++98/平台限制） | 证据（契约行/测试/负向） |
|---|---:|---|---|---|
| `algorithm-minmax-value` | 6 | upgrade-A 4（`min`/`max` 两值）+ keep-B 2（`minmax` 两值） | `min`/`max` 两值：返回 `const T&`、比较顺序与 C++14 std 一致，无调用点差异（1.0.3 的 reference_only 为抽取 artifact）→ 升 A；`minmax` 两值：C++98 `pair` 不能持引用成员 → 按值 `pair<T,T>`（C++14 为 `pair<const T&,const T&>`），元素被拷贝、无引用身份 → 保留 B | #79/#80（1.0.5 改 A）、#84；`unit/algorithm/minmax_permutation_test.cpp:TEST(AlgorithmMinMaxPermutation, MinTwoValueReferenceSemantics)/(MaxTwoValueReferenceSemantics)/(MinMaxReturnsValuePair)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, MinMaxTernaryAndReferenceArms)`；impl `include/cxx14/detail/container/algorithm.hpp:372-397`、`include/cxx14/algorithm/algorithm.hpp:2606-2621` |
| `algorithm-move-tag` | 2 | keep-B | 算法版 `move`/`move_backward` 经 `cxx14::tag<T>` 载体逐元素搬移（C++98 无右值引用）：类元素须实现 tag 移动赋值；无 tag 移动的类类型经公开 move 入口编译失败（文档化边界） | #25/#26；`unit/algorithm/copy_move_fill_test.cpp:TEST(AlgorithmCopyMoveFill, MoveUsesTagCarrierForClassElements)/(MoveBackwardMovesOverlappingTail)`；负向 `negative/algorithm/neg_algorithm_move_requires_tag.cpp` |
| `algorithm-shuffle` | 1 | fix（1.0.5 补证据） | 引擎接口 = `gen(n)` 返回 `[0,n)`（C++14 URBG 的 C++98 载体，非 URBG）；形参为非 const 左值引用（无转发引用）→ 临时/const 引擎不可绑定。原用例未锁定不可绑定边界 | #46；`unit/algorithm/modify_test.cpp:TEST(AlgorithmModify, ShuffleEngineContractAndDeterminism)`；`unit/algorithm/complexity_dispatch_test.cpp:TEST(AlgorithmComplexity, ShuffleEngineCallsLinear)`；**1.0.5 新增** `negative/algorithm/neg_algorithm_shuffle_temporary_engine.cpp` |

> 不破坏声明：本次未改 `include/` 源码与既有 A/C/D 行；新增负向用例只锁定既有 B 边界；`min`/`max` 升 A 不改实现（仅订正分类与契约）。

## 10. 1.0.8 B 类收口复核（task-35）

> 输入：1.0.3 冻结 `classification/core.csv`（core B=852）－1.0.5 `upgrade-A` 5 = **847 条 core B**；本组 **5** 条。逐行处置（keep/upgrade/fix + evidence）见 `docs/API分析/api-surface/b-review/core.csv`，汇总见 `b-review/core.md`。
> 复核证据：`b-review/probes/probe_b_boundaries.cpp`（C++98 严格档正向边界探针）+ `b-review/probes/negative/*.cpp`（边界编译失败锁定）+ `b-review/probes/consumer_cxx14_strict.cpp`（C++14 消费方严格档回归）。

| 组 | B 行 | 1.0.8 处置 | 复核结论 |
|---|---:|---|---|
| `algorithm-minmax-value` | 2 | keep-B 2 | 边界可复现（正向探针 + 负向片段 + 契约/测试锚点齐全）；不升级 A（C++98 语言限制/载体形态，不冒充等价） |
| `algorithm-move-tag` | 2 | keep-B 2 | 边界可复现（正向探针 + 负向片段 + 契约/测试锚点齐全）；不升级 A（C++98 语言限制/载体形态，不冒充等价） |
| `algorithm-shuffle` | 1 | keep-B 1 | 边界可复现（正向探针 + 负向片段 + 契约/测试锚点齐全）；不升级 A（C++98 语言限制/载体形态，不冒充等价） |

- **升级 A：0 行**。算法版 min/max/minmax/move/shuffle 的 C++98 语言限制（按值返回、tag 载体、引擎接口） 均为 C++98 语言/载体/元数限制，1.0.5 已把纯抽取 artifact（同族 `min`/`max` 两值、`default_delete`）升级，本组剩余项无诚实升级依据。
- **修复（fix）：0 行**；B 类 bug 复核：本组未发现实现缺陷，边界描述/证据与1.0.5 登记一致（`算法版 min/max/minmax/move/shuffle 的 C++98 语言限制（按值返回、tag 载体、引擎接口）`）。
- **边界可复现**：算法版 min/max/minmax/move/shuffle 的 C++98 语言限制（按值返回、tag 载体、引擎接口）；对应正向探针 key：`algorithm:minmax_value`、`algorithm:move_tag`、`algorithm:shuffle_engine`。

> 不破坏声明：未改本组 A/C/D 行与 A 实现；A 复审记录（`a-review/core.csv`）零改动；C++98 forwarded/既有实现形态未动。

## 11. 1.1.6 属性族复核（task-109）

> 输入：`docs/验证/1.1.6/` 的 1.1.6 属性族（constexpr / auto 返回 / 返回类型）审计范围；`algorithm` 模块自有写域为 `include/cxx14/algorithm/algorithm.hpp`、`tests/cxx14/algorithm/**`、本契约与 `docs/验证/1.1.6/algorithm.md`。

### 11.1 审计结论（只读复核）

- **constexpr**：1.1.6 前 `algorithm.hpp` 公开接口无 constexpr 标注；1.1.6 只补 **极值 6 族**（`min`/`max`/`min_element`/`max_element`/`minmax_element`/`minmax`，含 `[,comp]` 两形态）的 `CXX14_DETAIL_CONSTEXPR`，其余算法不标 constexpr（与 C++14 标准 `<algorithm>` 一致，标准仅 `min/max/minmax/minmax_element/min_element/max_element` 为 constexpr）。
- **返回类型**：公开算法返回类型与 C++14 标准一致（迭代器/输出迭代器/`bool`/`void`/`pair<It,It>`/`pair<const T&,const T&>`/数值类型）；`minmax(a,b[,comp])` 自 1.1.1 起返回 `pair<const T&,const T&>`，旧契约 #84 的「C++98 按值返回 `pair<T,T>`」文案过时，本次订正并升 A。
- **auto / 返回类型推导**：C++14 下 `auto`/`decltype(auto)`/尾置返回类型对全部公开返回形态可正常推导与引用绑定（新 cxx14 测试覆盖）。
- **跨模块 P0（X-1）**：`cxx14::min/max` 四载定义在 `include/cxx14/detail/container/algorithm.hpp`（container 写域，非本模块可改）；1.1.6 审计发现其缺 `CXX14_DETAIL_CONSTEXPR`，导致 `static_assert(cxx14::min(2,1)==1)` 在 C++14 下失败。已登记并通知 lead，由 worker-7（task-104）修复（现 :378/385/392/399 加 `CXX14_DETAIL_CONSTEXPR`，container 侧测试 5/5 通过，见 `docs/验证/1.1.6/container.md` A-CONTAINER-1.1.6-003）；algorithm 侧测试依赖该修复收紧。

### 11.2 本模块改动（algorithm 写域）

- `include/cxx14/algorithm/algorithm.hpp`：为 `__minmax_element` 前置声明/定义、`min_element`/`max_element` 各 2 载、`minmax_element` 2 载、`minmax` 2 载补 `CXX14_DETAIL_CONSTEXPR`（共 15+/10- 行）；未改语义与 C++98 兼容（`CXX14_DETAIL_CONSTEXPR` 在 C++98/11 展开为空）。
- `tests/cxx14/algorithm/algorithm_cxx14_constexpr_return_test.cpp`（新增，837 行）：5 个 TEST / 129 条 `static_assert` + 105 条 `EXPECT_*`，覆盖 6 族 constexpr 编译期求值、`std` 对拍、空区间、返回类型、字面类型、`auto`/`decltype(auto)`/尾置返回推导、pair 返回族、numeric 族；`// CONTRACT: algorithm:79` 起标记覆盖 #79-#84。
- `docs/test-contract/algorithm.md`：概览计数、#79-#84 行证据与 #84 B→A 订正、§7.2、§8 清单、本节。

### 11.3 真实轻量验证（2026-12-21，worker-2 独立路径 `/tmp/cxx14-116-worker2`）

| 项 | 命令（要点） | 结果 |
|---|---|---|
| 新 cxx14 测试 g++ | `g++ -std=c++14 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Ithird_party/googletest/include tests/cxx14/algorithm/algorithm_cxx14_constexpr_return_test.cpp /tmp/cxx14-116-worker2/gtest_build/libgtest116w2.a -lpthread` | 编译 0、5/5 PASS |
| 新 cxx14 测试 clang++ | 同上，`clang++` | 编译 0、5/5 PASS |
| 既有 cxx14 noexcept 回归 | 同上替换 `algorithm_cxx14_noexcept_test.cpp` | 12/12 PASS |
| 单元测试回归（C++98） | `minmax_permutation_test` / `numeric_test` / `ref_binding_test` / `empty_range_edges_test`，`-std=c++98 -Wall -Wextra -Werror -isystem third_party/googletest/include -Iinclude -Itests` | 11/11、6/6、12/12、5/5 PASS |
| C++98 兼容卫生 | `/tmp/cxx14-116-worker2/algo_hygiene98.cpp`（`min_element`/`max_element`/`sort`/`iota`/`accumulate`），g++ 与 clang++ `-std=c++98 -Wall -Wextra -Werror -pedantic-errors -Iinclude` | 编译+运行 exit 0 |
| 多标准头检查 | g++ c++11/14/17/20、clang++ c++98/11/14 `-fsyntax-only` include `algorithm.hpp`+`numeric.hpp` | 全部 OK |
| 纯度门禁 | `python3 tools/test_purity.py --repo . --module algorithm --gate` | 16/16 PASS（EXIT 0） |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module algorithm` | 5/5 PASS（A/B 行 93、353 标记/26 文件） |

> 注：未跑全量 `build-1.1.6`/ctest（遵守不与其他 worker 并发全量构建约束）；上表为本模块独立路径的轻量真实验证。§9/§10 的 1.0.5/1.0.8 历史 B 复核记录保留原文，其中 `algorithm-minmax-value` 的 `minmax` keep-B 结论已由本节 1.1.6 升 A 覆盖（历史不复改）。

## 12. 1.1.7 接口属性族复核（task-167）

> 输入：`docs/1.1.7计划书.md`、`接口属性审查范围.md` §4（1.1.7 行）、`docs/验证/1.1.6/algorithm.md`；基准 GCC 6.4 `third_party/gcc-6.4` C++14 分支。

### 12.1 审计结论（只读复核）

- **虚析构**：`algorithm.hpp` / `numeric.hpp` 公开接口全为自由函数模板，无公开类层次；唯一 `class _Temporary_buffer`（`algorithm.hpp:363`）为归并缓冲内部类，无虚函数、不可拷贝、不承诺公开接口，无须虚析构（1.1.7 不新增虚析构）。
- **override/final**：两个头零 `override`/`final` 关键字（唯一命中为注释，且非虚覆盖面）；`-Wsuggest-override` 探针 0 告警。
- **异常规范**：公开入口与 GCC 6.4 一致不写 `noexcept`；1.1.6 noexcept 族复核未回退（12/12 PASS）。
- **访问控制**：`_Temporary_buffer` 拷贝构造/赋值保持 `private` 未定义（1.1.7 曾以 C++98/C++14 双档负向锁定；**1.1.11 N3 释放**，见 §16）；其余算法入口只要求标准迭代器/元素概念，无隐藏访问面。
- **内部类**：`_Temporary_buffer` 不加 `final`（不承诺派生面，也无派生/虚覆盖需求）；`make_heap/push_heap/pop_heap/sort_heap` 等堆族定义在 `detail/container/algorithm.hpp`，属 container 写域，本模块不越界。
- **1.1.6 不回退**：1.1.6 的 constexpr 族/返回类型族/极值族测试回归全绿（5/5、12/12）；`back_insert_iterator` 等修复属 iterator 模块，本模块无相关改动。

### 12.2 本模块改动（algorithm 写域）

- **`include/` 库代码：未修改**（P0 = 0、P1-B = 0）。
- `tests/cxx14/algorithm/algorithm_cxx14_virtual_final_test.cpp`（新增，596 行 / 4 TEST / 34 条 `static_assert` / 97 条 `EXPECT_*` / 13 条 `// CONTRACT: algorithm:<row>` 标记，覆盖 #4/#34/#35/#48/#51/#56/#67/#79/#80/#81/#82/#83/#84）：多态基类 `Form`（虚析构、虚函数 `name`/`score`、存活计数）与 `FinalOrder final`（`~FinalOrder() override`、`name() override`、`score() override`、tag 搬移载体）；`final` 比较器具 `operator()` override、纯虚 `ScoreOp`/`KeepPredicate`/`FormVisitor` 与 `final` 实现；`stable_sort`/`stable_partition`/`inplace_merge` 的稳定性与引用/返回类型；`min`/`max`/`minmax`/`min_element`/`max_element`/`minmax_element` 引用身份（`cxx14::pair`）；`remove`/`remove_if`/`unique`/`for_each` 返回值与多态调用；`auto`/`decltype(auto)`/尾置返回推导；`new FinalOrder` 经 `Form*` 删除后存活计数归零；期间不触碰 `dynamic_cast`/`typeid`（C++98 档卫生）。
- `tests/negative/algorithm/neg_algorithm_temporary_buffer_copy.cpp`（C++98）与 `neg_algorithm_temporary_buffer_copy_cxx14.cpp`（`// NEG-STD: c++14`）：锁定内部类 `_Temporary_buffer` 拷贝构造/赋值私有访问控制；A 类。（**1.1.11 注**：该 2 条已按 N3 删除，见 §16）
- `docs/test-contract/algorithm.md`：概览计数、§3（11→13 条）、§7.2（内部类访问控制句）、§8 清单、本节。
- P2（文档化边界，不锁定）：`_Temporary_buffer` 其余内部实现细节（`__uninitialized_construct_buf` 等）不承诺稳定；堆族归属 container 写域。

### 12.3 真实轻量验证（2026-12-21，worker-2 独立路径 `/tmp/cxx14-117-worker2`）

| 项 | 命令（要点） | 结果 |
|---|---|---|
| 新 cxx14 测试 g++/clang++ | 严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -isystem third_party/googletest/include` + gtest 库 | 两编译器均编译 0 警告、**4/4 PASS** |
| 既有 cxx14 回归 | `algorithm_cxx14_constexpr_return_test.cpp` / `algorithm_cxx14_noexcept_test.cpp`（g++/clang++ 同严格档） | **5/5 PASS**、**12/12 PASS** |
| 负向测试 | `python3 tools/run_negative_tests.py --repo . --module algorithm --jobs 2`（g++）；`--cxx clang++` | **13/13 PASS**（两编译器） |
| 纯度门禁 | `python3 tools/test_purity.py --repo . --module algorithm --gate` | 16 项 FAIL 0（EXIT 0） |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module algorithm` | 5/5 PASS（A/B 行 93、标记 366 个/27 文件） |
| 单元抽样（C++98 严格档） | `sort_test` / `merge_set_test` / `unique_partition_test`，`-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests` | 7/7、7/7、7/7 PASS |
| 多标准头检查 | `include algorithm.hpp`+`numeric.hpp`，`g++ c++98/11/14/17/20`、`clang++ c++98/11/14/17`，严格档 `-fsyntax-only` | 全部 OK（exit 0） |
| override 建议探针 | `g++ -std=c++14 -O2 -Wall -Wextra -Wsuggest-override -pedantic-errors -Iinclude -fsyntax-only`（两算法头） | 0 告警 |

> 注：未跑全量 `ctest`/`build-1.1.7`（遵守独立构建约束）；上表为本模块独立路径真实验证。§9/§10 历史 B 复核记录保留原文，不再复改。

## 13. 1.1.8 标准属性 / 对齐 / TLS 复核（task-186）

> 输入：`接口属性审查范围.md` §5（1.1.8 专章）、`docs/1.1.8计划书.md`、`docs/铁面测试规范.md`、`docs/验证/1.1.7/algorithm.md`；基准 GCC 6.4 `third_party/gcc-6.4` C++14 分支；宿主 `std` 仅作标准强制可观察语义补充。本模块写域：`include/cxx14/algorithm/**`、`tests/{cxx14,unit,negative}/algorithm/**`、本契约、`docs/验证/1.1.8/algorithm.md`；共享平台头 `include/cxx14/detail/platform/**`（含 `attributes.hpp` 的 `CXX14_ALIGNOF`）只读引用，未修改。

### 13.1 审计结论（只读复核 + P0 修复）

- **标准属性（A 级无适用项，B/C 登记）**：`include/cxx14/algorithm/algorithm.hpp` 与 `numeric.hpp` 对 `CXX14_NORETURN`/`CXX14_DEPRECATED`/`CXX14_CARRIES_DEPENDENCY`/`[[`/`__attribute__`/`noreturn`/`deprecated`/`carries_dependency` 的 grep 命中 **0**；GCC 6.4 `bits/stl_algo.h`/`bits/stl_tempbuf.h`/`bits/stl_numeric.h` 同口径命中 **0**。公开算法全为自由函数模板，GCC 6.4 不给算法入口加 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`；`std::random_shuffle` 的 C++14 弃用属 D 类不提供（既有负向 #1；**1.1.11 已按 N3 释放**，见 §16），无 `[[deprecated]]` 消费点；算法不涉及原子 consume 接口，无 `[[carries_dependency]]` 消费点；本模块无 `[[noreturn]]` 公开消费点（T0 统一维护 `CXX14_NORETURN` 映射）。**不新增宏/标注**。C++98 无标准属性语法 → 既有 B 边界；`[[deprecated]]`/`[[carries_dependency]]` 无公开消费点 → 登记 B/C。
- **对齐（P0 已修）**：算法头唯一原始存储分配点是 `__get_temporary_buffer`（`algorithm.hpp:341-362`，1.1.8 现 `:344-356` 判据/分配），唯一释放点是 `__return_temporary_buffer`（`:366-378`）；`_Temporary_buffer`（`:391`，ctor `:459-484`、dtor `:486-493`）仅由 `__stable_partition`（`:1558`）、`inplace_merge`（`:2281`）、`__stable_sort`（`:2343`）使用。审阅确认原实现统一 `::operator new`：在 C++98/C++11/C++14 档只保证基础对齐，`CXX14_ALIGNOF(_Tp) > __aligned_default_align()`（`alignof(long double)`）的 over-aligned 元素会被静默放到未对齐地址（UB）。1.1.8 P0 改为与 `cxx14::allocator` 扩展对齐路径同一判据与助手：over-aligned 走 `detail::container::__aligned_alloc`/`__aligned_free`（`allocator.hpp` 的 malloc+隐藏原指针槽），基础对齐仍走 `::operator new`/`::operator delete`；`__return_temporary_buffer` 对称分支并补空指针守卫（与 `::operator delete(0)` 语义一致，避免 `__aligned_free(0)` 读 `(char*)0-8`）。配对释放按同一 `CXX14_ALIGNOF(_Tp)` 判据；`__aligned_alloc` 返回地址原样存于 `_M_buffer`、不偏移；`_Temporary_buffer` ctor 在 `__uninitialized_construct_buf` 抛异常时先销毁已构造成员（`algorithm.hpp:429-454` catch 逐元素 `__destroy_one`）再由 ctor catch 归还缓冲并置空，dtor 对空缓冲不调用释放且仅对 `_M_buffer` 非空归还；空指针归还安全。算法头无 `memcpy/memmove/memset` 元素捷径（grep 0），除 P0 两处外无其它 `operator new/delete`/`malloc/free`；`numeric.hpp` 无原始存储分配、无对齐/TLS 追加。over-aligned 缓冲分配经 malloc 助手、不经过可替换全局 `operator new`（与 `cxx14::allocator` 一致；OOM 注入测试使用基础对齐 `int`，行为不变）——设计说明，见 1.1.8 报告 §5。
- **TLS（B/C 登记，不新增公开 API）**：两算法头无 `thread_local`/`__thread`/`pthread_key`/`FlsAlloc`/`TlsAlloc` 载体（grep 0）；算法为无共享状态的自由函数模板，临时缓冲按调用栈分配、不跨线程共享；不新增公开 TLS API、不伪造跨平台 TLS 能力。`thread_local` 公开 API 缺口按 1.1.8 统一口径登记 B/C（本模块 0 公开 TLS 消费点）；`thread_local` 元素经算法临时缓冲的隔离行为由新 C++14 测试锁定（TLS 用例用普通对齐元素；AppleClang 的 TLS 基址不保证 over-aligned 对齐）；TLS/对齐不豁免元素构造/赋值要求由负向 #15（1.1.11 表中 #14）锁定；C++98 无 `thread_local` → B 边界。
- **i386/ABI**：探针 `/tmp/cxx14-118-worker5/i386/abi_probe.cpp`（原创：`aligned(64) Pinned`、`aligned(1024) Wide`、`CXX14_ALIGNOF`、`__get_temporary_buffer` 长度/对齐、空指针归还、`stable_sort` 稳定性+对齐、Wide 分配）重建并运行 g++/clang++ × c++98/c++14 × `-m32`/`-m64` 共 **8/8 exit 0**；i386：`sizeof(void*)=4`、`alignof(long double)=4`、`alignof(Pinned)=64`、`alignof(Wide)=1024`、`__alignof__(Pinned)=64`、缓冲 `len=4 aligned=1`、空指针归还 ok、`stable_sort sorted=1 aligned=1`、Wide `aligned=1`；x86-64：`sizeof(void*)=8`、`alignof(long double)=16`，其余同；over-aligned 无 256 上限。
- **1.1.6/1.1.7 不回退**：`algorithm_cxx14_constexpr_return_test` **5/5**、`algorithm_cxx14_noexcept_test` **12/12**、`algorithm_cxx14_virtual_final_test` **4/4**（g++/clang++ 严格档）；C++98 单元 22 TU / 266 TEST 全绿（g++ 与 clang++）。

### 13.2 本模块改动（algorithm 写域）

- **P0 修复** `include/cxx14/algorithm/algorithm.hpp`：`__get_temporary_buffer` 按 `CXX14_ALIGNOF(_Tp) > detail::container::__aligned_default_align()` 分派（over-aligned → `__aligned_alloc`；否则 `::operator new`）；`__return_temporary_buffer` 对称分派并补 `if (__p == 0) return;` 守卫；补充注释（1.1.8 P0 为非 GCC 6.4 原文的 cxx14 适配）。未改 `numeric.hpp`；未改共享平台头。
- **新增** `tests/cxx14/algorithm/algorithm_cxx14_align_tls_test.cpp`（525 行；7 TEST；10 `static_assert`；49 `EXPECT_*`；7 条 `// CONTRACT: algorithm:<row>` 标记，覆盖 #51/#56/#67）：`OverAlignedStableSortUsesAlignedBuffer`（#56，`alignas(64)` 17 元素自定义比较器）、`OverAlignedInplaceMergeUsesAlignedBuffer`（#67，16 元素两半区、默认 `<`）、`OverAlignedStablePartitionUsesAlignedBuffer`（#51，16 元素，谓词为真（偶数）在前且稳定、返回 `values+8`）、`OverWideAlignmentHasNoCap`（#56，`alignas(1024)` 8 元素，验证超过 256 无上限）、`OverAlignedTagMoveTypeThroughBuffer`（#56，`alignas(128)` tag 搬移类型）、`OverAlignedBufferCleansUpOnCopyThrow`（#56，第二拷贝抛异常：`g_live` 归位、原区间不变、无错位缓冲写、`catch` 后作用域结束 `g_live==0`）、`ThreadLocalSortIsIsolated`（#56，`thread_local TlsItem` 数组主线程与子线程各自 `stable_sort`，缓冲地址不同、互不污染、对齐/稳定均满足；普通对齐元素，不依赖 Apple TLS over-aligned 基址）。
- **新增负向 2 条**（均 `// NEG-STD: c++14`）：`neg_algorithm_overaligned_private_copy.cpp`（#14；`alignas(64)` 且 `is_trivially_copyable` 但拷贝构造/赋值 default 且 private，`stable_sort` 必须因不可访问而编译失败——锁定 over-aligned 缓冲不改成字节拷贝捷径）；`neg_algorithm_overaligned_thread_local_deleted_copy.cpp`（#15；`thread_local alignas(64)` 类型拷贝/移动删除且无 tag，锁定 TLS/对齐不豁免元素构造/赋值要求）。（**1.1.11 注**：2 条保留，表中重编号为 #13/#14；见 §16）均只用公开 `cxx14::stable_sort`，不引用内部名。
- `docs/test-contract/algorithm.md`：概览计数（cxx14 3→4 TU、21→28 TEST、负向 13→15 条）、§1 #51/#56/#67 行（对齐边界 + 新测试证据）、§3（15 条 + #14/#15 + 运行口径）、§7.4（1.1.8 对齐缺陷修复）、§8 清单、本节。
- `docs/验证/1.1.8/algorithm.md`（新增，9 节报告）。
- P1/P2：P1-B/C = C++98 无标准属性/`alignas`/`alignof`/`thread_local` 语法（既有 B 边界，不伪造）；`[[deprecated]]`/`[[carries_dependency]]` 无公开消费点、不新增无消费点宏；不新增公开 TLS API。P2 = 本契约/报告同步与 `_Temporary_buffer` 内部细节不承诺稳定（沿用 §12 P2 口径）。

### 13.3 真实验证（2026-12-22，worker `w118b-5`，独立路径 `/tmp/cxx14-118-worker5`）

| 项 | 命令（要点） | 结果 |
|---|---|---|
| 新 cxx14 测试 g++/clang++ | `{g++,clang++} -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include tests/cxx14/algorithm/algorithm_cxx14_align_tls_test.cpp /tmp/cxx14-118-worker5/gtest_build/libgtest14.a` | 两编译器均编译 0 警告、**7/7 PASS** |
| 修复前回归判别 | 同源编译加 `-I/tmp/cxx14-118-worker5/orig_include`（`git show HEAD:include/cxx14/algorithm/algorithm.hpp` 快照，P0 前） | **0 PASS / 7 FAILED**（均因 `g_misaligned != 0`；证明新测试能捕获修复前缺陷） |
| 既有 cxx14 回归 | `constexpr_return` / `noexcept` / `virtual_final`（g++/clang++ 严格档） | **5/5**、**12/12**、**4/4 PASS**（两编译器） |
| C++98 单元全量 | `tests/unit/algorithm/*_test.cpp`（21 TU + `exception_fallback` 2 TU 链入）= 22 TU；`-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests` + gtest | g++ **22 TU / 266 TEST PASS**；clang++ **22 TU / 266 TEST PASS** |
| 负向测试 | `python3 tools/run_negative_tests.py --repo . --filter algorithm --cxx g++`；`--cxx clang++` | **15/15 PASS**（g++ 15.2.0）、**15/15 PASS**（clang++ 22.1.2）（1.1.11 修订后 16/16，见 §16） |
| 纯度门禁 | `python3 tools/test_purity.py --repo . --module algorithm --gate` | 16 项 FAIL 0（R1–R16 违规均 0，EXIT 0） |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module algorithm` | 5/5 PASS（A/B 行 93、B 边界 0、标记 **373 个/28 文件**） |
| 独立 CMake/Ninja 构建 + ctest | `cmake -S . -B /tmp/cxx14-118-worker5/cmake_build -G Ninja -DCMAKE_BUILD_TYPE=Release`；`ninja` 26 个 algorithm 目标；`ctest -R 'cxx14_test_(unit|cxx14)_algorithm'` | 构建 exit 0；**26/26 PASS**（22 unit + 4 cxx14） |
| 多标准头检查 | include 两算法头，g++/clang++ × c++98/11/14/17/20，严格档 `-fsyntax-only` | **10/10 OK** |
| i386/64 ABI 探针 | `g++/clang++ -std=c++98/c++14 -m32/-m64 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude abi_probe.cpp` | **8/8 exit 0**（关键值见 §13.1） |

> 注：未跑三机矩阵（centos6/win11/macos）与全量 `ctest`（由 lead 最终轮统一执行）；上表为本模块独立路径真实验证。gtest 静态库为本 worker 独立路径构建（`/tmp/cxx14-118-worker5/gtest_build/libgtest14.a`、`libgtest98.a`），以 `-isystem` 引入 gtest 头避免严格档污染。修复前快照 `orig_include` 仅用于回归判别，不参与门禁。

### 13.4 残留风险与边界

- 跨模块/共享：over-aligned 分配助手 `__aligned_alloc`/`__aligned_free` 属 `detail/container` 写域（container 维护），本模块只读调用；其 malloc 路径不经过可替换全局 `operator new`，与本库 `cxx14::allocator` 的扩展对齐路径一致；极端 ``alignas``（接近 `PTRDIFF_MAX`）的加法溢出不在算法模块处理范围，按共享助手现状登记（见 1.1.8 报告 §5）。
- `__aligned_alloc` 的失败折半重试沿用 `__get_temporary_buffer` 原 `catch (...)` 循环；over-aligned 分配失败同样回退到 `0`（就地归并/原地分治），由 `_Temporary_buffer` ctor 的 `if (_M_buffer)` 分支承接。
- 内部类 `_Temporary_buffer` 的实现细节（`__uninitialized_construct_buf` 等）仍不承诺稳定（沿用 §12 P2）；1.1.8 未新增公开类/虚面/TLS API。
- 负向诊断措辞随编译器变化，已用措辞无关正则并在 g++ 15.2/Clang 22.1 双编译器实测；其他编译器/平台由 lead 三机矩阵覆盖。
- 未跑全量 22 TU 之外的集成/回归测试（本轮 C++98 单元全量与 C++14 4 TU 已实测；integration/regression 由 lead 最终轮统一执行）。

## 14. 1.1.9 声明与链接复核（task-221）

### 14.1 审计结论（只读复核 + 探针；P0=0、P1=0）

- **声明与可见性**：`algorithm.hpp` 的 `namespace cxx14`（`algorithm.hpp:79-2891`）顶层仅 186 个 `FunctionTemplateDecl`（含 `__` 内部助手）、4 个 `FunctionDecl`（`__lg(int)`/`__lg(long)` 两个 `inline`，加编译器合成的 `__builtin_clz`/`__builtin_clzl` 两个 `extern` 引用）、2 个 `EnumDecl`（`_S_threshold` :1675、`_S_chunk_size` :2197）、1 个 `ClassTemplateDecl`（内部类 `_Temporary_buffer` :390）；无 `static`/`extern` 函数定义、无 inline 变量、无匿名 namespace、无 `using`/`using namespace` 导出、无默认实参（`ParmVarDecl` 的 `cinit` 0 处）、无模板默认实参（0 处）。`numeric.hpp:40-179` 的公开函数均为模板或 `inline`。公开函数签名/重载/返回类型沿用 1.1.6/1.1.7 对 GCC 6.4 的逐项复核，本轮未发现公开面遗漏或新增默认实参。
- **链接属性**：所有公开函数均为函数模板或 `inline`（header-only，无强符号定义）。两 TU 独立编译后链接（`tests/cxx14/algorithm/algorithm_cxx14_linkage_test.cpp` + `algorithm_cxx14_linkage_test_tu2.cpp` + 共享头 `algorithm_cxx14_linkage_shared.hpp`）：50 个公开函数地址逐项 `==`（`sort/min/max/minmax/...` 含模板实例），流水线结果与校验和一致；`nm -C` 辅助 TU 目标文件：模板/内联公开函数均为弱符号 `W`（如 `cxx14::sort<int*>`、`cxx14::min<int>`、`cxx14::minmax<int>`、`cxx14::iota<int*, int>` 等），无 `cxx14::*` 强符号 `T`，强 `T` 仅辅助 TU 自身的 `tu2_addresses`/`tu2_pipeline`（57 `W` / 2 `T` / 27 `t`）。`inline` 函数/模板在 2-TU 下无多重定义（`-O2` 链接成功即证）。
- **`__lg` 实现定义变体（沿用 1.1.6 B，不新增契约行）**：GCC 6.4 `bits/stl_algobase.h:999-1021` 提供 `__lg` 六个 `constexpr` 重载；本实现 `algorithm.hpp:147`/`151` 为 `inline`（非 `constexpr`），`160` 为模板兜底（非 `constexpr`、C++14 档亦同）；`__lg` 仅内部（排序阈值/堆深度等）使用、非公开 API。`generate`/`generate_n` 的 `tag<_Generator>` 重载（`algorithm.hpp:1098-1100`/`1109-1110`）仍为 1.1.6 已登记 B，不属于 1.1.9 链接缺陷。
- **全局命名空间与宏面**：算法两公开头 `grep` 无 `using namespace`/`using std::`/`static`/`extern` 定义；`min`/`max` 在 `cxx14` 命名空间内经 `detail/container/algorithm.hpp` 的 `(min)`/`(max)`（:386/:379，comp 版 :400/:393）定义并防宏；`tag` 位于 `cxx14` 命名空间（`move.hpp:435`/`tag<void>` :489），无 `using` 导出到全局。负向 #16 锁定 `::sort` 不可见；负向 #17 锁定 `cxx14::min(int, long)` 推导冲突（不引入混合类型重载）。
- **多标准/多平台**：两公开头在 g++/clang++ × c++98/11/14/17/20 严格档全部通过（10/10）；头内仅 include guard 与 `CXX14_COMPILER_GNU_BEFORE_4006` 诊断 pragma 等既有平台宏，不改变声明/链接面。2-TU 地址与结果在 i386（`-m32`）与 x86-64 的 g++/clang++ 上均成立（4/4 exit 0；i386: `sizeof(void*)=4, alignof(long double)=4`；x86-64: `8/16`）。
- **TLS / 对齐**：算法两公开头无 `thread_local`/`__thread`/属性宏/`alignas`/`alignof` 公开消费点（1.1.8 已复核；内部临时缓冲走 `detail/container` 助手）；1.1.9 未新增任何公开 TLS/对齐 API。

### 14.2 本模块改动（algorithm 写域）

- 新增 `tests/cxx14/algorithm/algorithm_cxx14_linkage_test.cpp`（449 行；3 TEST、46 个 `static_assert`、15 行 EXPECT/ASSERT、86 个 `// CONTRACT` 标记）、`algorithm_cxx14_linkage_test_tu2.cpp`（82 行，辅助 TU，无 TEST）、`algorithm_cxx14_linkage_shared.hpp`（268 行；共享声明/50 字段地址表/流水线，仅聚合头 + 标准头，无 `detail/`/内部宏）。
- 新增 `tests/negative/algorithm/neg_algorithm_global_namespace_no_leak.cpp`（21 行；#16）、`neg_algorithm_min_mixed_types.cpp`（22 行；#17）；均 `NEG-STD: c++14`，带 `NEG-EXPECT` 措辞无关正则与 `NEG-LINE`。（**1.1.11 注**：2 条保留，表中重编号为 #15/#16；见 §16）
- 更新本契约：§0、§3（17 条）、§7（新增第 5 条）、§8、本 §14。`include/cxx14/algorithm/**` 零改动；未改 `tests/CMakeLists.txt`、共享平台头或其它模块写域。
- 新建 `docs/验证/1.1.9/algorithm.md`（9 节）。

### 14.3 真实验证（2026-12-22，worker `w118b-5`，独立路径 `/tmp/cxx14-118b-5/a119`）

| 项 | 命令（要点） | 结果 |
|---|---|---|
| 新 2-TU 用例 g++/clang++ | `{g++,clang++} -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include tests/cxx14/algorithm/algorithm_cxx14_linkage_test.cpp tests/cxx14/algorithm/algorithm_cxx14_linkage_test_tu2.cpp /tmp/cxx14-118b-5/a119/build-cmake/tests/libcxx14_gtest{,_main}.a` | 两编译器编译 0 警告、**3/3 PASS** |
| 既有 cxx14 回归 | `align_tls`/`constexpr_return`/`noexcept`/`virtual_final`（严格档，同上 gtest 链接） | **7/7、5/5、12/12、4/4 PASS**（两编译器；合计 5 TU / **31 TEST**） |
| C++98 单元全量 | `tests/unit/algorithm/*_test.cpp`（22 测试 TU + `exception_fallback` 辅助 TU 链入）`-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests` + gtest | g++ **22 TU / 266 TEST PASS**；clang++ **22 TU / 266 TEST PASS** |
| 负向测试 | `python3 tools/run_negative_tests.py --repo . --module algorithm --cxx g++`；`--cxx clang++` | **17/17 PASS**（g++ 15.2.0）、**17/17 PASS**（clang++ 22.1.2）（1.1.11 修订后 16/16，见 §16） |
| 纯度门禁 | `python3 tools/test_purity.py --repo . --module algorithm --gate` | 16 项 FAIL 0 |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module algorithm` | 5/5 PASS（A/B 行 93、B 边界 0、标记 **459 个/29 文件**） |
| 独立 CMake/Ninja 构建 + ctest | `cmake -S . -B /tmp/cxx14-118b-5/a119/build-cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`；`ninja` 27 个 algorithm 目标；`ctest -R 'cxx14_test_(cxx14|unit)_algorithm' --output-on-failure` | 构建 exit 0；**27/27 PASS**（cxx14 5 + unit 22） |
| 多标准头检查 | `algorithm.hpp` + `numeric.hpp`，g++/clang++ × c++98/11/14/17/20，`-O2 -Wall -Wextra -Werror -pedantic-errors -c` | **10/10 PASS** |
| 2-TU 符号检查 | `nm -C` TU2 目标文件 | 公开模板/内联函数全 `W`；无 `cxx14::*` 强 `T`；57 `W`/2 `T`/27 `t` |
| i386/64 2-TU ABI 探针 | `/tmp/cxx14-118b-5/a119/probe/abi_{tu1,tu2,shared}`，g++/clang++ × `-m32/-m64` 严格档 | **4/4 exit 0**；`addr_ok=1 pipe_ok=1 ref_ok=1 sorted=1`；i386 `ptr=4 align_ld=4`、x86-64 `8/16` |
| 其它检查 | `python3 tools/check_license_headers.py --repo .`；`git diff --check -- include/cxx14/algorithm/ tests/cxx14/algorithm/ tests/negative/algorithm/ docs/test-contract/algorithm.md` | license total=1132 derived=68 self=1064 bad=0；diff --check rc=0 |

> 注：未跑三机矩阵与全量 `ctest`（由 lead 最终轮统一执行）；未跑 `coverage_report.py`（本轮无库代码改动）、mutation、ASan；本轮以独立路径真实执行结果为准。`check_test_includes.py --repo .` 报 2 条 FAIL，均位于 functional 写域（`tests/cxx14/functional/functional_cxx14_decl_link_test.cpp:28` 与 `..._tu2.cpp:11` include `cxx14/functional/result_of.hpp`），非本模块改动，已在 1.1.9 报告 §8 交接。

### 14.4 残留风险与边界

- 2-TU 地址相等是「同一实例化/同一 inline 函数跨 TU 合并」的实测证据；不同实例化（不同迭代器/比较器类型）不承诺地址相同（与 GCC/Itanium ABI 一致）。
- 辅助 TU `algorithm_cxx14_linkage_test_tu2.cpp` 按 CMake 规则自动链接（`<stem>_test.cpp` + `<stem>_test_*.cpp`），不含 `TEST()`，不参与契约标记覆盖计数；其 82 行计入 cxx14 目录 TU 数但不计入 31 个 TEST。
- `__lg` 非 `constexpr`（C++14 档亦同）沿用 1.1.6 限定的实现定义边界；若未来标准要求公开可见的 `constexpr` 辅助或新增公开 `__lg` 契约行，需另行评估，本轮不改。
- 负向正则已实测 g++ 15.2 / Clang 22.1；其它编译器诊断措辞由三机矩阵覆盖。

## 15. 1.1.10 类型 / 成员 / 模板属性复核（task-241）

### 15.1 审计结论（只读复核 + 探针；P0=0、P1=0）

- **范围**：`include/cxx14/algorithm/algorithm.hpp`（2896 行）、`include/cxx14/algorithm/numeric.hpp`（181 行）、`include/cxx14/detail/container/algorithm.hpp`（753 行，只读，与 container 共享）。依据：`接口属性审查范围.md` §7（1.1.10 专章：类型、成员与模板属性）与 `docs/1.1.10计划书.md`。
- **公开面扫描（grep 原始证据）**：两公开头中 `CXX14_NORETURN`/`[[...]]`/`__attribute__`/`alignas`/`thread_local`/`__thread`/`__declspec`/`__asm__`/`__extension__` 命中均为 **0**；默认模板实参 0、命名空间级 `static`/`extern` 定义 0、类内静态数据成员 0、`friend` 0、匿名 namespace 0、`extern template`/显式实例化 0、`using` 导出 0；公开函数全部为函数模板或 `inline`，无公开类/结构体/枚举。
- **公开头内唯一类模板**：`cxx14::_Temporary_buffer`（`algorithm.hpp:391-427`；ctor `:460`、dtor `:486`；实现 `:460-493`）为 `stable_sort`/`inplace_merge` 内部缓冲类（非公开 API 契约行），对照 GCC 6.4 `bits/stl_tempbuf.h:122-180`：类型成员 `value_type`/`pointer`/`iterator`/`size_type`（`stl_tempbuf.h:134-136`）、protected 成员 `_M_original_len`/`_M_len`/`_M_buffer`（`:400-402`）、`size() const`/`requested_size() const`（`:406-411`）、非 const `begin()`/`end()`（`:414-419`）、用户 ctor/dtor（`:421-422`）、私有拷贝 ctor 与私有拷贝赋值（`:425-426`）逐项同形；差异仅私有 `operator=` 返回 `_Temporary_buffer&`（GCC 6.4 `void`，private 不可观察）与构造/析构走 1.1.8 over-aligned `__aligned_alloc/__aligned_free` 路径。异常安全同 GCC：ctor 中 `__uninitialized_construct_buf` 抛出时已构造元素逐个析构并归还缓冲，dtor 析构全部元素后归还。
- **内部辅助项（`namespace cxx14`，非公开契约行，未新增 B/C 行）**：`detail/container/algorithm.hpp` 的 `__less_hetero`（`:81`，空 struct + 成员模板 `operator()` const）、`__is_proxy_reference`（`:116`）、`__move_value_result` 主模板与 `<It,true>/<It,false>` 偏特化（`:156/159/163`）、`__move_value`（`:188`）；`algorithm.hpp` 的 `_S_threshold = 16`（`:1675`）、`_S_chunk_size = 7`（`:2197`）、`__lg(int)`/`__lg(long)` 重载与模板兜底（`:147/151/160`，非 `constexpr`）分别同 GCC 6.4 `bits/stl_algo.h:1872/2698`、`bits/stl_algobase.h:1000-1020`。
- **探针**（`/home/wpx/桌面/tmp/cxx14-1110-probe-w118b-5/probe_types.cpp`、`abi_probe.cpp`；g++ 15.2、clang++ 22.1 严格档；`-m32`/`-m64`）：`cxx14::_Temporary_buffer<int*, int>` 标准类型属性与宿主 `std::_Temporary_buffer<int*, int>` 一致：x86-64 `sizeof=24`/`align=8`、i386 `12`/`4`；`is_standard_layout=1`、`is_trivial=0`、`is_trivially_copyable=0`、`is_trivially_destructible=0`、`is_aggregate=0`（`__is_aggregate` 内建）、`is_literal_type=0`、`is_empty=0`、`is_final=0`、default/copy/move ctor 与 assign 均 `0`（copy assign 为 private）、`is_nothrow_destructible=1`；类型成员 4 项与运行期 `requested_size=3`、`size=3`、`end()-begin()=3`、`begin()` 指向 `_M_buffer` 全部吻合。`__less_hetero`：empty/standard_layout/trivially_copyable/aggregate=1、final=0；`__is_proxy_reference<int&>=0`、`<int>=1`；`__move_value_result<int*,false>::type=const int&`、`<int*,true>::type=int&`。
- **P0 = 0 / P1 = 0**：未发现库缺陷；不新增 B/C/D 行（仍 A 90 / B 3 / C 8 / D 1 = 102 行）。既有 1.1.6 constexpr、1.1.7 virtual/final、1.1.8 对齐/TLS、1.1.9 声明/链接结论不回退（本轮复跑全过，§15.3）。

### 15.2 本模块改动（algorithm 写域）

- **库零改动**：`include/cxx14/algorithm/**`、`include/cxx14/detail/container/algorithm.hpp` 无 diff（`git diff --numstat` 0）；未改共享平台头、其它模块、`tests/CMakeLists.txt`。
- **新增 C++14 用例**：
  - `tests/cxx14/algorithm/algorithm_cxx14_type_member_test.cpp`（233 行；4 TEST：`TemporaryBufferTypeMembersAndTraits`、`TemporaryBufferProtectedMembersAndRuntimeShape`、`TemporaryBufferMemberFunctionsKeepCvQualification`、`TemporaryBufferEmptyAndSingleElementRanges`；含类型成员/标准布局/平凡性/大小对齐断言、`BufferProbe` 派生读 protected、成员函数指针 cv 限定、空/单元素/第二实例化 `_Temporary_buffer<long*, long>`；10 个 `// CONTRACT` 标记）。
  - `tests/cxx14/algorithm/algorithm_cxx14_template_instantiation_test.cpp`（214 行；3 TEST：`ExplicitInstantiationSharesSingleAddressAcrossTUs`、`ExplicitSpecializationsRunAcrossTUs`、`GenericLambdaCallbacksDeduceTemplateArguments`）＋ `algorithm_cxx14_template_instantiation_test_tu2.cpp`（60 行，辅助 TU，9 个 `extern template` 对应显式实例化定义 + 9 个地址函数）＋ `algorithm_cxx14_template_instantiation_shared.hpp`（47 行；共享 typedef `Descending`/`Square`/`ascending` 等；仅标准头，无内部名/宏）。
- **新增 C++98 用例**：`tests/unit/algorithm/type_member_test.cpp`（249 行；4 TEST：`TemporaryBufferTypeMembersAndTraitsInCxx98Mode`、`TemporaryBufferProtectedMembersAndRuntimeShape`、`ExplicitTemplateArgumentsUseDeducedAndNamedParameters`、`InternalLgOverloadsAndTemplateFallback`；`cxx14::is_*` 运行期 trait 断言 + 显式模板实参调用 + `__lg` 内部重载/模板兜底数值）。
- **新增负向 4 条**（`NEG-EXPECT` + `NEG-LINE`）：`neg_algorithm_temporary_buffer_copy_assign.cpp`（#18）、`neg_algorithm_temporary_buffer_aggregate_init_cxx14.cpp`（#19，`NEG-STD: c++14`）、`neg_algorithm_temporary_buffer_protected_access.cpp`（#20）、`neg_algorithm_temporary_buffer_const_begin_cxx14.cpp`（#21，`NEG-STD: c++14`）。（**1.1.11 注**：该 4 条均按 N3 删除，见 §16）
- **契约同步**：§0（unit `23 测试 TU + 1 辅助 TU / 270 TEST`、cxx14 `9 TU / 38 TEST`、负向 21、标记 485 个/31 文件）、§1（11 行证据回填：行 5/11/28/42/46/55/56/79/80/84/88，无新 A/B 行）、§3（21 条，新增 #18–#21、运行注 21/21）、§7（第 6 条：1.1.10 类型/成员/模板属性复核 P0=0/P1=0）、§8（行 3 计数、行 5 负向 21/21 + §15、1.1.10 库零改动说明）、本 §15。

### 15.3 真实验证（2026-12-24，worker `w118b-5`，独立路径 `/home/wpx/桌面/tmp/cxx14-1110-build-w118b-5/`）

| 项 | 命令（要点） | 结果 |
|---|---|---|
| 新 C++14 用例两编译器 | `{g++,clang++} -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include` + `template_instantiation_{test,test_tu2}.cpp`、`type_member_test.cpp`；链接 `libgtest{,_main}_{g,clang}_c++14.a` | g++：3/3 + 4/4 PASS；clang++：3/3 + 4/4 PASS |
| 新 C++98 用例两编译器 | `{g++,clang++} -std=c++98 ...` + `tests/unit/algorithm/type_member_test.cpp` + `libgtest{,_main}_{g,clang}_c++98.a` | 两编译器各 **4/4 PASS** |
| 既有 cxx14 回归 | 严格档 `-std=c++14` 直编 5 个既有测试 TU + 新 2 个 | align_tls 7/7、constexpr_return 5/5、linkage 3/3、noexcept 12/12、virtual_final 4/4；cxx14 合计 **7 二进制 / 38 TEST PASS**（两编译器） |
| C++98 unit 全量 | `tests/unit/algorithm/*_test.cpp`（23 测试 TU）+ `exception_fallback_test_allocation.cpp` 辅助 TU，`-std=c++98` 严格档，gtest | g++ **270 TEST PASS**；clang++ **270 TEST PASS** |
| 负向测试 | `python3 tools/run_negative_tests.py --repo . --module algorithm --cxx g++` / `--cxx clang++` | **21/21 PASS**（g++ 15.2.0）、**21/21 PASS**（clang++ 22.1.2）（1.1.11 修订为 16/16，见 §16） |
| 纯度门禁 | `python3 tools/test_purity.py --repo . --module algorithm --gate` | 16 项 FAIL 0 |
| 测试包含粒度 | `python3 tools/check_test_includes.py --repo .`（该工具无 `--gate` 参数） | PASS：1554 条 cxx14 include / 允许 21 头 / 0 条细粒度或 detail include |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module algorithm` | 5/5 PASS（A/B 行 93、B 边界 0、标记 **485 个/31 文件**） |
| 独立 CMake/Ninja + ctest | `cmake -S . -B /home/wpx/桌面/tmp/cxx14-1110-build-w118b-5/cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`；`ninja` 30 个 algorithm 目标；`ctest -R 'cxx14_test_(unit\|cxx14)_algorithm' --output-on-failure` | configure rc=0；构建 rc=0（69 步）；**30/30 PASS**（unit 23 + cxx14 7；0.16 s） |
| i386/x86-64 ABI 探针 | `/home/wpx/桌面/tmp/cxx14-1110-probe-w118b-5/abi_probe.cpp`，g++/clang++ × c++98/c++14 × `-m32/-m64` 严格档 | **8/8 exit 0**；i386 `ptr=4 size=12 align_ld=4`、x86-64 `8/24/16`；`sl=1 triv=0 def=0 copy=0 empty=0`；类型成员/运行期形状断言全 1 |
| 头矩阵 | `algorithm.hpp` + `numeric.hpp`，g++/clang++ × c++98/11/14/17/20，`-O2 -Wall -Wextra -Werror -pedantic-errors -c` | **20/20 PASS**（10 组合 × 2 公开头） |
| 其它 | `python3 tools/check_license_headers.py --repo .`；`git diff --check` | license total=1247 derived=68 self=1179 bad=0；diff --check rc=0 |

> 注：未跑三机 8 配置矩阵（由 lead 在打 tag 前统一执行）、未跑全量 `ctest`（本模块 30 项已跑；全量由 lead 统一执行）、未跑 `coverage_report.py`（本轮无库代码改动）、mutation、ASan；未更新 `九机验证报告.md`（1.1.10 口径）。`docs/验证/1.1.10/README.md` 索引状态由 T1/lead 维护，本 worker 未改。

### 15.4 残留风险与边界

- 内部类 `_Temporary_buffer` 私有 `operator=` 返回类型与 GCC 6.4 不同（本库 `_Temporary_buffer&`、GCC 6.4 `void`）；private 成员不可观察，仅当未来公开或派生访问才需复核。其标准布局/大小/成员布局已在 x86-64/i386 实测，其它平台由三机矩阵覆盖。
- 内部辅助名（`__less_hetero`、`__is_proxy_reference`、`__move_value_result`、`__move_value`、`__lg`、`_S_threshold`、`_S_chunk_size`、`_Temporary_buffer`）不是公开契约行；本轮仅以 `_Temporary_buffer` 的 A 类访问控制/成员限定写入负向与契约 §15，未将其 ABI 承诺为公开接口。
- `detail/container/algorithm.hpp` 与 container（task-237）共享：本轮只读审计、零改动；若 container 后续修改该文件，需复核本模块 `move`/`copy`/`iter_swap` 及迭代器移动语义（§54/§55/§56/§67）不回归。
- `__lg` 仍非 `constexpr`（沿用 1.1.9 B 登记）；`_Temporary_buffer` 的 `requested_size()` 依赖 `__get_temporary_buffer` 实现定义容量（本库取 `(last-first)*sizeof(_Tp)`，GCC 6.4 相同策略），不承诺跨实现容量一致。
- 三机矩阵与全量 ctest 由 lead 最终轮执行；本报告验证以本机 g++ 15.2.0 / clang++ 22.1.2 真实执行结果为准。

## 16. 1.1.11 负向用例修订（task-263，N1/N2/N3 重分类；库源码零改动）

> 输入：`docs/1.1.11计划书.md` §3（N1/N2/N3 分类规则与负向规范）、`接口属性审查范围.md` §8（1.1.11 专章）、`docs/验证/1.1.10/algorithm.md`、`docs/铁面测试规范.md`；基准 `third_party/gcc-6.4/`（C++14 参照）+ C++14 标准；宿主 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14` 仅作标准强制可观察语义的补充对照。写域：`tests/negative/algorithm/**`、本契约、`docs/验证/1.1.11/algorithm.md`；**库源码零改动**（`include/**` 零差异）、正测零改动、未改共享 `docs/test-contract/cxx14.md`、未改其它模块。

### 16.1 审计结论（N1/N2/N3 重分类；N3 清零）

- 1.1.10 基线 **21 条**负向 → 1.1.11 重分类后 **16 条**：**N1 = 13 条、N2 = 3 条、N3 = 0 条（清零）**。
- **删除 7 条 N3**：`_Temporary_buffer` 内部类 6 条（拷贝构造 C++98/C++14、拷贝赋值、非聚合、protected 成员、非 const `begin()`）+ `random_shuffle` 1 条。
- **新增 2 条 N1**：`stable_sort` 前向迭代器被拒、`nth_element` 前向迭代器被拒（`std::list` 实参；C++14 [alg.stable_sort]/[alg.nth.element] 要求 RandomAccessIterator，GCC 6.4 形参 `_RandomAccessIterator`，宿主 `std::stable_sort`/`std::nth_element` 对拍同失败）。
- **保留 14 条**：N1 11 条（clamp/sample/gcd_lcm/for_each_n/reduce/searcher/sort_forward/overaligned×2/global_no_leak/min_mixed）+ N2 3 条（move tag、shuffle 临时引擎、minmax initializer_list）。其中 `move`/`shuffle`/`minmax` 补写 C++14 对照与替代写法；`minmax` 负向由“三值调用解析到比较器重载”改写为 `cxx14::min({a,b,c})` 花括号三值实参（两编译器均 `no matching function`）。
- **无“C++14 合法接口被负向误锁”**：coverage 探针确认 `std::move(PlainCopyable)`、`std::shuffle(..., std::minstd_rand(1))`、`std::min({a,b,c})`、`std::min({3,1,2})` 在 C++14 宿主合法；cxx14 假阴性仅 `move`/`shuffle`/`minmax` 三处，均登记为 N2/B-C 并给替代写法，不改库、不伪装支持。`random_shuffle` 在 C++14 仍保留（仅弃用），不属“C++14 明确不提供”，故 #100 保持 D、取消负向锁定而非改 D 为 N1；#47（无引擎 2 参 `shuffle`）同步改 D 政策不提供；`_Temporary_buffer` 为内部类、其访问控制/聚合性/const 成员属 GCC 6.4 实现形状、非公开 C++14 强制项，正测保留并注明形状来源（`algorithm_cxx14_type_member_test.cpp` 文件头已注明“内部实现细节、非公开 API、形态对齐 GCC 6.4 bits/stl_tempbuf.h:122-187”），负向按 N3 释放。

### 16.2 逐条分类总表（1.1.10 基线 21 条 → 判定/去向）

| 1.1.10 # | 用例文件（`tests/negative/algorithm/`） | 原契约点 | 判定 | 处理 / 依据（C++14 + GCC 6.4 + 宿主对拍） |
|---|---|---|---|---|
| 1 | `neg_random_shuffle_not_provided.cpp` | #100（D） | **N3** | 删除。C++14 [alg.random.shuffle] 仍保留 `random_shuffle`（仅弃用），对 C++14 不属“明确不提供”；D 为政策不提供，原负向锁定的是政策/弃用状态而非 C++14 强制可观察语义 → N3 释放，#100 保持 D |
| 2 | `neg_clamp_not_provided.cpp` | #93（C） | **N1** | 保留。clamp 为 C++17 [alg.clamp] 新增；C++14 无此名；GCC 6.4 `bits/stl_algo.h` 无 clamp；宿主 `std::clamp` 不存在（N1） |
| 3 | `neg_sample_not_provided.cpp` | #94（C） | **N1** | 保留。C++17 [alg.random.sample]；GCC 6.4 `algorithm`/`numeric` 无 sample；宿主 `std::sample` 不存在 |
| 4 | `neg_gcd_lcm_not_provided.cpp` | #97（C） | **N1** | 保留。C++17 [numeric.ops]；GCC 6.4 `bits/stl_numeric.h` 无 gcd/lcm（仅 `ext/experimental/numeric`）；宿主 `std::gcd/lcm` 不存在 |
| 5 | `neg_for_each_n_not_provided.cpp` | #95（C） | **N1** | 保留。C++17 [alg.foreach]；GCC 6.4 `bits/stl_algo.h` 无 for_each_n；宿主 `std::for_each_n` 不存在 |
| 6 | `neg_reduce_not_provided.cpp` | #96（C） | **N1** | 保留。C++17 [numeric.ops]；GCC 6.4 `bits/stl_numeric.h` 无 reduce；宿主 `std::reduce` 不存在 |
| 7 | `neg_search_searcher_not_provided.cpp` | #98（C） | **N1** | 保留。C++17 [alg.search] searcher 重载；GCC 6.4 无此形态；宿主三参 `std::search(searcher)` 同样无匹配 |
| 8 | `neg_algorithm_move_requires_tag.cpp` | #25（B） | **N2** | 保留。C++14 [alg.move] 对可拷贝类合法（宿主 `std::move(PlainCopyable)` 编译通过）；C++98 无右值引用/移动重载，本库以 `tag<T>` 为载体（B 边界 `operator=(const tag<T>&)`）；替代写法见 §16.5 |
| 9 | `neg_sort_forward_iterator.cpp` | #102（A） | **N1** | 保留。C++14 [alg.sort] 要求 RandomAccessIterator；GCC 6.4 `bits/stl_algo.h:4697` `_RandomAccessIterator`；宿主 `std::sort(list)` 同失败（`operator-` 无匹配） |
| 10 | `neg_minmax_initializer_list_not_provided.cpp` | #99（C） | **N2** | 保留并改写。C++14 两值 `min/max/minmax` 合法、`min(initializer_list)` 合法（宿主 `std::min({a,b,c})` 编译通过；GCC 6.4 `bits/stl_algo.h:3447/3459/3471`）；C++98 无 initializer_list 类型/花括号实参，无法书写/模拟 → 保留为 N2/C；负向改为 `cxx14::min({a,b,c})` 花括号实参（两编译器 `no matching function`） |
| 11 | `neg_algorithm_shuffle_temporary_engine.cpp` | #46（B） | **N2** | 保留。C++14 [alg.random.shuffle] `shuffle(first,last,URBG&&)` 接受临时引擎（宿主 `std::shuffle(..., std::minstd_rand(1))` 编译通过；GCC 6.4 `bits/stl_algo.h:3719`）；C++98 无转发引用/右值绑定，本库形参 `URNG&`；替代写法见 §16.5 |
| 12 | `neg_algorithm_temporary_buffer_copy.cpp` | #12（C++98 双档负向） | **N3** | 删除。内部类 `_Temporary_buffer` 非公开契约行；其拷贝构造私有是 GCC 6.4 `bits/stl_tempbuf.h:171/180` 实现形状，非 C++14 强制公开语义；正测保留并注明来源 |
| 13 | `neg_algorithm_temporary_buffer_copy_cxx14.cpp` | #13 | **N3** | 删除。同上（C++14 档不改变内部类性质） |
| 14 | `neg_algorithm_overaligned_private_copy.cpp` | #14（1.1.8） | **N1** | 保留（新表 #13）。C++14 [alg.stable_sort] 元素需可构造/可赋值；`alignas(64)` 平凡可复制但拷贝构造/赋值 private 仍非法；宿主 `std::stable_sort` 对拍同失败；锁定 over-aligned 缓冲不改成字节拷贝捷径 |
| 15 | `neg_algorithm_overaligned_thread_local_deleted_copy.cpp` | #15（1.1.8） | **N1** | 保留（新表 #14）。C++14 [alg.stable_sort]/[basic.stc.thread]；`thread_local alignas(64)` 且拷贝/移动删除且无 tag 入口非法；宿主对拍同失败 |
| 16 | `neg_algorithm_global_namespace_no_leak.cpp` | #16（1.1.9） | **N1** | 保留（新表 #15）。C++14 标准名位于 `std`；宿主含 `<algorithm>` 后 `::sort` 仍不可见；本库公开名只在 `cxx14`、不向全局注入 |
| 17 | `neg_algorithm_min_mixed_types.cpp` | #17（1.1.9） | **N1** | 保留（新表 #16）。C++14 [alg.min.max] 两值 `min/max` 要求同一 `_Tp`；GCC 6.4 两值模板 `min(const _Tp&, const _Tp&)`；宿主 `std::min(int,long)` 同失败 |
| 18 | `neg_algorithm_temporary_buffer_copy_assign.cpp` | #18（1.1.10） | **N3** | 删除。同 #12：私有拷贝赋值/返回类型属内部实现形状 |
| 19 | `neg_algorithm_temporary_buffer_aggregate_init_cxx14.cpp` | #19（1.1.10） | **N3** | 删除。非聚合/无默认构造由内部类 private/protected 成员与用户 ctor 推导，属 GCC 6.4 实现形状；C++14 无聚合强制要求 |
| 20 | `neg_algorithm_temporary_buffer_protected_access.cpp` | #20（1.1.10） | **N3** | 删除。protected 成员名/访问控制非公开契约（GCC 6.4 同形），N3 |
| 21 | `neg_algorithm_temporary_buffer_const_begin_cxx14.cpp` | #21（1.1.10） | **N3** | 删除。`begin()/end()` 非 const 属 GCC 6.4 内部成员限定，非公开标准要求，N3 |
| 新增 | `neg_algorithm_stable_sort_forward_iterator.cpp` | #56/#102（A） | **N1** | 新增（新表 #8）。C++14 [alg.stable_sort] 要求 RandomAccessIterator；GCC 6.4 `bits/stl_algo.h:4902/4936` `_RandomAccessIterator`；宿主 `std::stable_sort(list)` 同失败 |
| 新增 | `neg_algorithm_nth_element_forward_iterator.cpp` | #59/#102（A） | **N1** | 新增（新表 #9）。C++14 [alg.nth.element] 要求 RandomAccessIterator；GCC 6.4 `bits/stl_algo.h:4621/4660` `_RandomAccessIterator`；宿主 `std::nth_element(list)` 同失败 |

### 16.3 删除 / 改写 / 新增清单

- **删除 7 条**：`neg_random_shuffle_not_provided.cpp`、`neg_algorithm_temporary_buffer_copy.cpp`、`neg_algorithm_temporary_buffer_copy_cxx14.cpp`、`neg_algorithm_temporary_buffer_copy_assign.cpp`、`neg_algorithm_temporary_buffer_aggregate_init_cxx14.cpp`、`neg_algorithm_temporary_buffer_protected_access.cpp`、`neg_algorithm_temporary_buffer_const_begin_cxx14.cpp`（均 N3；`tests/negative/algorithm/` 由 21 → 14 文件）。
- **新增 2 条 N1**：`neg_algorithm_stable_sort_forward_iterator.cpp`、`neg_algorithm_nth_element_forward_iterator.cpp`（目录 14 → 16 文件）。
- **改写 1 条**：`neg_minmax_initializer_list_not_provided.cpp` 由三值 `cxx14::min(a,b,c)`（会解析到三参比较器重载）改为花括号 `cxx14::min({a,b,c})` 三调用，NEG-EXPECT 收窄为 `no matching function|no match for`，`NEG-LINE` 指向该调用。
- **注释补依据**：保留的 13 条文件均补 N1/N2 依据注释（C++14 条款/标准名 + GCC 6.4 锚点 + 宿主 std 对拍结论；C++14 用例带 `// NEG-STD: c++14`，C++98 用例不带）。
- **正测/库/CMake**：零改动（`include/**`、`tests/cxx14/algorithm/**`、`tests/unit/algorithm/**`、`tests/CMakeLists.txt` 无 diff）。`_Temporary_buffer` 正测断言保留（1.1.10 建立），其“GCC 6.4 实现形状、非公开 API”口径已在测试文件头与契约 §15/§16 注明。

### 16.4 N1 依据（C++14 条款 + GCC 6.4 锚点 + 真实诊断/对照）

- **C++17 名不属 C++14**：clamp（[alg.clamp]）、sample（[alg.random.sample]）、for_each_n（[alg.foreach]）、reduce/gcd/lcm（[numeric.ops]）、searcher 重载（[alg.search]）均 C++17 新增；GCC 6.4 `<algorithm>`/`<numeric>`/`bits/stl_algo.h`/`bits/stl_numeric.h` 无这些名（仅 `ext/experimental/numeric`、`experimental/algorithm`）；宿主 C++14 `std::` 不存在。保留为 C 类 N1（“C++14 明确不提供”性质的负向证明）。
- **排序族随机访问约束**：C++14 [alg.sort]/[alg.stable_sort]/[alg.nth.element] 要求 RandomAccessIterator；GCC 6.4 `bits/stl_algo.h:4697/4902/4936/4621/4660` 形参 `_RandomAccessIterator`；宿主 `std::sort`/`std::stable_sort`/`std::nth_element` 对 `std::list` 同样编译失败（诊断含 `no match for 'operator-'`/`invalid operands`）。三条负向覆盖 sort（既有）+ stable_sort/nth_element（1.1.11 补齐）。
- **命名空间不泄漏**：C++14 标准库名位于 `std`；宿主在 `#include <algorithm>` 后 `::sort` 仍不可见（`'::sort' has not been declared`/`no member named 'sort' in the global namespace`）；本库公开名只在 `cxx14`，不注入全局/不使用 `using namespace std`。
- **min/max 同型要求**：C++14 [alg.min.max] 两值 `min/max` 模板 `const T& min(const T&, const T&)` 要求两实参推导同一 `_Tp`；GCC 6.4 `bits/stl_algo.h` 两值模板同形；宿主 `std::min(int, long)` 同样 `no matching function`（推导冲突）。混合类型不提供隐式转换重载。
- **over-aligned 元素访问控制**：C++14 [alg.stable_sort] 要求元素可构造/可赋值（MoveConstructible/MoveAssignable/ValueSwappable 等）；`alignas(64)` 类型即使 `is_trivially_copyable` 为真，拷贝构造/赋值 private（#13）或 copy/move 删除且无 tag 入口（#14）时，`std::stable_sort` 与本库同样失败。锁定 over-aligned 临时缓冲不得走字节拷贝捷径、TLS/对齐不豁免元素要求。

### 16.5 N2 登记与替代写法

| 行 | 用例 | 为什么是 N2（不是 N1） | 替代写法 / 边界 |
|---|---|---|---|
| #25/#26 `move`/`move_backward`（B） | `neg_algorithm_move_requires_tag.cpp`（诊断：`algorithm.hpp:987` / `__move_forward_dispatch` `no match for operator=`） | C++14 合法：宿主 `std::move(PlainCopyable)` 编译+运行通过；C++98 无右值引用/移动重载，本库以显式 `tag<T>` 为载体（仅隐式 `operator=(const PlainCopyable&)` 不匹配 `tag<PlainCopyable>`） | 可拷贝类型走 copy/赋值；需 tag 搬移的类补 `PlainCopyable& operator=(const cxx14::tag<PlainCopyable>&)`；move-only 类型本库不承诺（BUG-ALGO-009 已文档化） |
| #46 `shuffle`（B） | `neg_algorithm_shuffle_temporary_engine.cpp`（临时引擎不能绑定 `URNG&`） | C++14 合法：宿主 `std::shuffle(v.begin(), v.end(), std::minstd_rand(1))` 编译+运行通过；GCC 6.4 `bits/stl_algo.h:3719` 以 `_UniformRandomNumberGenerator&&` 接受右值；C++98 无转发引用，本库形参 `URNG&` 并要求 `gen(n)` 返回 `[0,n)` | 传具名左值引擎，或自定义引擎包装对象（`operator()(n)` 返回 `[0,n)` 的 C++98 载体）；确定性引擎置换可复现 |
| #99 `min/max/minmax(initializer_list)`（C） | `neg_minmax_initializer_list_not_provided.cpp`（花括号实参 `no matching function`） | C++14 合法：宿主 `std::min({a,b,c})`、`std::min({3,1,2})` 编译+运行通过；GCC 6.4 `bits/stl_algo.h:3447/3459/3471` 提供 initializer_list 重载；纯 C++98 无 initializer_list 类型与花括号实参语法，无法书写/模拟 | 两值 `min(a,b)`/`max(a,b)`/`minmax(a,b)`，或手写循环/数组取极值；不提供 `initializer_list` 形态 |

### 16.6 负向计数与验证（真实执行，2026-12-24）

| 项 | 命令（要点） | 结果 |
|---|---|---|
| 负向（g++） | `python3 tools/run_negative_tests.py --repo . --module algorithm --cxx g++` | **16/16 PASS**（FAIL 0，豁免 0；`NEG-STD` 7 条 `c++14`、9 条默认 C++98） |
| 负向（clang++） | `python3 tools/run_negative_tests.py --repo . --module algorithm --cxx clang++` | **16/16 PASS**（FAIL 0） |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module algorithm` | **5/5 PASS**（A/B 行 93、B 边界 0、契约标记 **485 个/31 文件**；标记数不变，因本轮未改正测 TU） |
| 纯度门禁 | `python3 tools/test_purity.py --repo . --module algorithm --gate` | **16 项 FAIL 0**（R1–R16 全 0） |
| 测试包含粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（1625 条 cxx14 include / 允许 21 头 / 0 条细粒度或 detail） |
| 全量构建 | `cmake -S . -B /home/wpx/桌面/tmp/cxx14-1111-build-w118b-5/cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`；`ninja -C ... -j2` | configure/build rc=0；**1096/1096 步、0 warning、0 error** |
| 全量 ctest | `ctest -j2 --output-on-failure`（同构建目录；日志 `ctest.log`） | **509/509 PASS**（0 failed，Total Test time 4.36 s；含 algorithm 全部 unit/cxx14 target 与 guards） |
| License | `python3 tools/check_license_headers.py --repo .` | total=1301 derived=68 self=1233 **bad=0** |
| 差异检查 | `git diff --check -- docs/test-contract/algorithm.md tests/negative/algorithm/`；`git diff --numstat -- include/` | rc=0；`include/` 0 行差异 |

> 说明：全量构建/ctest 为本机独立构建目录（`/home/wpx/桌面/tmp/cxx14-1111-build-w118b-5/`），不占用共享构建；负向/契约/纯度/包含/license 均在 `/home/wpx/桌面/tmp/cxx14-111-base` 上执行。gtest 静态库/CMake 均新建于该独立目录。

### 16.7 跨模块 / 残留与未执行声明

- **库源码零改动**：未触碰 `include/cxx14/algorithm/**`、`include/cxx14/detail/**`、其它模块；未改 `tests/CMakeLists.txt`；未新增宏/平台分支/条件编译；未伪造可选设施（`random_shuffle` 仍不提供、`shuffle` 引擎接口保持 `gen(n)`、`move` 仍以 tag 为载体）。
- **其它模块**：`cstddef`/`cstdint` 等负向修订由各自 worker 负责；本模块未触碰 `tests/negative/cxx14/**`。`docs/验证/1.1.11/README.md` 索引由 lead/T1 收口，本 worker 不改；`docs/验证/1.1.11/algorithm.md` 已建（9 节）。
- **未执行**：三机 8 配置矩阵（由 lead 在打 tag 前统一执行）、ASan/UBSan、`coverage_report.py`（本轮无库代码/正测改动，延续 1.1.10 口径）、mutation、其它编译器（MSVC/AppleClang/GCC 14）实测；以上由 lead 最终轮覆盖。未 `git commit`/切分支/`push`。
- **残留**：负向诊断措辞依赖编译器，已用措辞无关正则并在 g++ 15.2.0/clang++ 22.1.2 双编译器实测；N1 依据中 GCC 6.4 行号为 `third_party/gcc-6.4` 源码锚点。`random_shuffle`/无引擎 `shuffle` 与 `_Temporary_buffer` 不再有负向锁定，其“不提供/内部形状”仅由契约与正测说明（N3 释放后的已知边界）。
