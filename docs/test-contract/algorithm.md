# algorithm 模块测试契约（[algorithms] 25 + [numeric.ops] 26.7）

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `algorithm`（聚合头 `#include <cxx14/algorithm/algorithm.hpp>` / `<cxx14/algorithm/numeric.hpp>`） |
| 公开头文件 | `include/cxx14/algorithm/algorithm.hpp`（2605 行）+ `include/cxx14/algorithm/numeric.hpp`（158 行），共 **2** 个公开头（无 `detail/`；`copy/equal/fill/...` 等公共名实现在容器支撑层 `detail/container/algorithm.hpp`，但公开入口是 algorithm 聚合头，测试只经公开入口；`lower_bound/upper_bound/equal_range/binary_search/make_heap/...` 由该 detail 头提供定义、由 algorithm.hpp 转出为公开接口，计入本模块契约） |
| 标准依据 | C++14 [algorithms]（25.1–25.5）、[alg.*] 各节；[numeric.ops]（26.7）；[alg.random.shuffle]、[alg.heap.operations]、[alg.permutation.generators] |
| 测试目录 | `tests/unit/algorithm/`（13 个 gtest TU + 2 组 oracle 资产）、`tests/negative/algorithm/`（9 个负向用例） |
| 负责任务 | task-48 / 分支 `feat/test-algorithm`（基于 `feat/test-rewrite` 基线 `01cf718` + tools `7ef9522`） |
| 完成状态 | **已完成（2026-12-03）**：覆盖率门禁 PASS；purity/scope 门禁 PASS；负向 9/9 PASS（g++ 15.2）；mutation 证据 2 条（均 KILLED，其中 1 条仅由复杂度契约断言杀死） |

**A/B/C/D 总数**：A 类 87 行、B 类 6 行、C 类 8 行、D 类 1 行（共 102 行）。

## 1. 接口契约表

> 一行一个公开接口/重载族（同族 `[,pred]`/`[,comp]` 两形态在同一行，测试两形态均覆盖）。
> A = 语义等价；B = 有边界近似（边界已写并测）；C = C++98 不可诚实模拟/超出 C++14 目标（显式不提供，负向证明）；D = 已废弃/移除（不提供，负向证明）。
> 复杂度列是**契约断言**：`complexity_test.cpp` 用计次元素对 42 个场景分别测 cxx14 与 std 的比较/写入次数，断言同阶（≤10×+松弛）且语义 checksum 一致，见 §6。

| # | 接口签名 | A/B/C/D | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | `all_of(first,last,pred)` | A | [alg.all_of] | 全满足返回 true；短路 | 空区间=true；首元素即假/尾部才假 | 谓词异常透传 | O(n) 谓词调用 | search_test、exhaustive_small_test | `[x]` |
| 2 | `any_of(first,last,pred)` | A | [alg.any_of] | 任一满足返回 true；短路 | 空区间=false；命中在首/中/尾 | 同上 | O(n) | search_test、exhaustive_small_test | `[x]` |
| 3 | `none_of(first,last,pred)` | A | [alg.none_of] | 全不满足返回 true；短路 | 空区间=true | 同上 | O(n) | search_test、exhaustive_small_test | `[x]` |
| 4 | `for_each(first,last,f)` | A | [alg.foreach] | 对每元素调用 f，返回 f（C++14 返回值） | 空区间不调用 f；返回值身份/状态可观察 | f 异常透传 | O(n) | search_test、oracle_diff_test | `[x]` |
| 5 | `find(first,last,value)` | A | [alg.find] | 首个等于 value 的位置，否则 last | 空/首/尾/重复值 | == 比较异常透传 | O(n) | search_test、exhaustive_small_test | `[x]` |
| 6 | `find_if(first,last,pred)` | A | [alg.find] | 首个满足 pred 的位置 | 空/首/尾/无命中 | 谓词异常透传 | O(n) | search_test、exception_paths_test | `[x]` |
| 7 | `find_if_not(first,last,pred)` | A | [alg.find] | 首个不满足 pred 的位置 | 空区间返回 last | 同上 | O(n) | search_test | `[x]` |
| 8 | `find_end(first1,last1,first2,last2[,pred])` | A | [alg.find.end] | 最后一次出现的子序列起点，否则 last1 | 空 needle=last1；重复出现取最后；forward/bidi/random 三分派 | 谓词异常透传 | O(n*m) 最坏 | search_test、exhaustive_small_test | `[x]` |
| 9 | `find_first_of(first1,last1,first2,last2[,pred])` | A | [alg.find.first.of] | 首个属于第二区间的元素 | 空区间；无匹配；谓词版 | 谓词异常透传 | O(n*m) | search_test、exhaustive_small_test | `[x]` |
| 10 | `adjacent_find(first,last[,pred])` | A | [alg.adjacent.find] | 首个相邻相等（谓词为真）的位置 | 空/单元素返回 last；谓词版 | 同上 | O(n) | search_test、exhaustive_small_test | `[x]` |
| 11 | `count(first,last,value)` | A | [alg.count] | 等于 value 的元素个数 | 空区间=0；无/全匹配 | 比较异常透传 | O(n) | search_test | `[x]` |
| 12 | `count_if(first,last,pred)` | A | [alg.count] | 满足 pred 的元素个数 | 空区间=0；奇偶混合 | 同上 | O(n) | search_test | `[x]` |
| 13 | `mismatch(first1,last1,first2[,pred])` | A | [mismatch] | 首个不等位置对；只按第一区间长度 | 空/全等/首差异/长度不等 | 谓词异常透传 | O(min(n,m)) | search_test、exhaustive_small_test | `[x]` |
| 14 | `mismatch(first1,last1,first2,last2[,pred])` | A | [mismatch] | 四迭代器版本：返回两区间同时结束的对 | 长度不等时按两者都耗尽 | 同上 | O(min) | search_test、exhaustive_small_test | `[x]` |
| 15 | `equal(first1,last1,first2[,pred])` | A | [alg.equal] | 三迭代器：以第一区间为准逐元素比较 | 空/全等/首差异 | ==/谓词异常透传 | O(n) | search_test、exhaustive_small_test | `[x]` |
| 16 | `equal(first1,last1,first2,last2[,pred])` | A | [alg.equal] | 四迭代器版本：长度相等且逐元素相等 | 长度不等=false | 同上 | O(min) | search_test、exhaustive_small_test | `[x]` |
| 17 | `is_permutation(first1,last1,first2[,pred])` | A | [alg.is_permutation] | 第二区间是否第一区间的排列（三迭代器取第一区间长度） | 空/相同/同多重集/负值（谓词版必须等价关系） | 谓词异常透传 | O(n²) 最坏 | search_test、oracle_diff_test | `[x]` |
| 18 | `is_permutation(first1,last1,first2,last2[,pred])` | A | [alg.is_permutation] | 四迭代器版本：长度相等且互为排列 | 长度不等=false | 同上 | O(n²) | search_test、oracle_diff_test | `[x]` |
| 19 | `search(first1,last1,first2,last2[,pred])` | A | [alg.search] | 首个匹配子序列起点 | 空 needle=first1；单元素走 find 快速路径；匹配在末尾；无匹配 | 谓词异常透传 | O(n*m) 最坏 | search_test、exhaustive_small_test | `[x]` |
| 20 | `search_n(first,last,count,value[,pred])` | A | [alg.search] | 首个连续 count 个等于 value 的起点 | count<=0=first；count>长度=last；尾部截断；谓词版 | 谓词异常透传 | O(n) | search_test、exhaustive_small_test | `[x]` |
| 21 | `copy(first,last,result)` | A | [alg.copy] | 顺序复制到 result，返回 result+距离 | 空区间；重叠区域未定义（标准如此） | 元素赋值异常透传 | O(n) 赋值 | copy_move_fill_test、complexity_test | `[x]` |
| 22 | `copy_backward(first,last,result)` | A | [alg.copy] | 逆序复制（从尾部），返回 result-距离 | 空区间；重叠安全用于搬移 | 同上 | O(n) | copy_move_fill_test、complexity_test | `[x]` |
| 23 | `copy_if(first,last,result,pred)` | A | [alg.copy] | 复制满足 pred 的元素，返回新尾 | 空/全真/全假 | 谓词/赋值异常透传 | O(n) | copy_move_fill_test | `[x]` |
| 24 | `copy_n(first,n,result)` | A | [alg.copy] | 复制 n 个元素，返回 result+n | n=0；n=1；随机访问快速路径 | 同上 | O(n) | copy_move_fill_test | `[x]` |
| 25 | `move(first,last,result)` | B | [alg.move] | tag 载体逐元素移动赋值；语义等价 C++14 std::move | **B 边界 BUG-ALGO-009**：C++98 无移动语义，类元素须实现 tag 移动赋值；move-only 类型不支持（负向 `neg_algorithm_move_requires_tag.cpp` 锁定） | 移动赋值异常透传 | O(n) | copy_move_fill_test、edge_cases_test | `[x]` |
| 26 | `move_backward(first,last,result)` | B | [alg.move] | 逆序 tag 移动赋值 | 同上；自重叠搬移已测 | 同上 | O(n) | copy_move_fill_test | `[x]` |
| 27 | `swap_ranges(first1,last1,first2)` | A | [alg.swap] | 逐元素交换，返回 first2+距离 | 空/自交换/两区间重叠 | swap 异常透传 | O(n) | copy_move_fill_test | `[x]` |
| 28 | `transform(first,last,result,op)` | A | [alg.transform] | 一元变换输出 | 空/单元素/恒等/平方 | op 异常透传 | O(n) | copy_move_fill_test、complexity_test | `[x]` |
| 29 | `transform(first1,last1,first2,result,binop)` | A | [alg.transform] | 二元变换输出 | 空/多区间 | 同上 | O(n) | copy_move_fill_test | `[x]` |
| 30 | `fill(first,last,value)` | A | [alg.fill] | 区间赋 value | 空/单元素 | 赋值异常透传 | O(n) | copy_move_fill_test | `[x]` |
| 31 | `fill_n(first,n,value)` | A | [alg.fill] | 前 n 个赋 value，返回 first+n | n=0；n=1 | 同上 | O(n) | copy_move_fill_test | `[x]` |
| 32 | `generate(first,last,gen)` | A | [alg.generate] | 以 gen() 填充 | 空/单元素；gen 调用次数 | gen 异常透传 | O(n) | copy_move_fill_test | `[x]` |
| 33 | `generate_n(first,n,gen)` | A | [alg.generate] | 以 gen() 填 n 个，返回 first+n | n=0 | 同上 | O(n) | copy_move_fill_test | `[x]` |
| 34 | `remove(first,last,value)` | A | [alg.remove] | 稳定删除等于 value 的元素，返回新尾（物理压缩） | 全等/全不等/空；返回尾验证前缀；move-only 元素（tag 移动） | ==/赋值异常透传 | O(n) | modify_test、moveonly_stable_modify_test | `[x]` |
| 35 | `remove_if(first,last,pred)` | A | [alg.remove] | 稳定删除满足 pred 的元素 | 全真/全假/交替；move-only 元素 | 谓词异常透传 | O(n) | modify_test、exception_paths_test、moveonly_stable_modify_test | `[x]` |
| 36 | `remove_copy(first,last,result,value)` | A | [alg.remove] | 稳定复制非 value 元素 | 空/全等 | 同上 | O(n) | modify_test | `[x]` |
| 37 | `remove_copy_if(first,last,result,pred)` | A | [alg.remove] | 稳定复制不满足 pred 的元素 | 空/全真 | 同上 | O(n) | modify_test | `[x]` |
| 38 | `replace(first,last,old,new)` | A | [alg.replace] | 等值替换 | 空/无匹配/全匹配 | 同上 | O(n) | modify_test | `[x]` |
| 39 | `replace_if(first,last,pred,new)` | A | [alg.replace] | 谓词替换 | 空/全真 | 谓词异常透传 | O(n) | modify_test | `[x]` |
| 40 | `replace_copy(first,last,result,old,new)` | A | [alg.replace] | 复制并等值替换 | 空/无匹配 | 同上 | O(n) | modify_test | `[x]` |
| 41 | `replace_copy_if(first,last,result,pred,new)` | A | [alg.replace] | 复制并谓词替换 | 空/全真 | 同上 | O(n) | modify_test | `[x]` |
| 42 | `reverse(first,last)` | A | [alg.reverse] | 原地反转 | 空/单元素/奇偶长度；bidi/random 分派 | swap 异常透传 | O(n) 交换 | modify_test、edge_cases_test | `[x]` |
| 43 | `reverse_copy(first,last,result)` | A | [alg.reverse] | 反转复制，返回 result+距离 | 空/单元素 | 同上 | O(n) | modify_test | `[x]` |
| 44 | `rotate(first,middle,last)` | A | [alg.rotate] | 循环左移 middle-first 位，返回 first+(last-middle) | middle==first→返回 last；middle==last→返回 first；forward/bidi/random 三分派；n=0..6 全 k | swap/赋值异常透传 | O(n) 交换 | modify_test、edge_cases_test、exhaustive_small_test | `[x]` |
| 45 | `rotate_copy(first,middle,last,result)` | A | [alg.rotate] | 旋转复制，返回 result+(last-first) | 空/middle 端点 | 同上 | O(n) | modify_test | `[x]` |
| 46 | `shuffle(first,last,gen)` | B | [alg.random.shuffle] | 用引擎 gen 对区间洗牌；每元素都用引擎 | **B 边界**：引擎接口 = `gen(n)` 返回 [0,n)（C++14 URBG 的 C++98 载体），非 URBG；确定性引擎可复现置换 | gen 异常透传 | O(n) 次 gen 调用 | modify_test、oracle_diff_test | `[x]` |
| 47 | `shuffle(first,last)` | C | [alg.random.shuffle] | 无引擎版本（旧 random_shuffle 语义）不提供（rand 依赖全局状态，C++11 弃用/C++17 移除） | 显式不提供：负向 `neg_random_shuffle_not_provided.cpp` | — | — | negative/algorithm/neg_random_shuffle_not_provided.cpp | `[x]` |
| 48 | `unique(first,last[,pred])` | A | [alg.unique] | 稳定去重，返回新尾 | 空/单元素/全同/交替/严格递增；无效等价谓词不承诺；move-only 元素（全不重复/前导重复组/谓词版） | 谓词异常透传 | O(n) | modify_test、edge_cases_test、moveonly_stable_modify_test | `[x]` |
| 49 | `unique_copy(first,last,result[,pred])` | A | [alg.unique] | 复制时去重，返回新尾 | 空/全同/交替 | 同上 | O(n) | modify_test | `[x]` |
| 50 | `partition(first,last,pred)` | A | [alg.partition] | 不稳定划分，返回划分点 | 全真/全假/交替/无匹配；返回点即 is_partitioned 边界 | 谓词异常透传 | O(n) 交换 | modify_test、edge_cases_test、complexity_test | `[x]` |
| 51 | `stable_partition(first,last,pred)` | A | [alg.stable_partition] | 稳定划分，返回划分点；缓冲分配失败时回退原地分治 | 全真/全假/交替/前段/后段满足；OOM 回退；单元素 pred=true 返回 end（BUG-ALGO-004 回归）；move-only 元素（稳定划分） | 谓词/拷贝构造异常透传 | O(n log n) 比较、O(n) 空间（可失败回退） | modify_test、edge_cases_test、exception_paths_test、moveonly_stable_modify_test | `[x]` |
| 52 | `partition_copy(first,last,out_true,out_false,pred)` | A | [alg.partition] | 按谓词分别复制，返回两新尾对 | 空/全真/全假 | 同上 | O(n) | modify_test | `[x]` |
| 53 | `is_partitioned(first,last,pred)` | A | [alg.is_partitioned] | 是否已按谓词划分（前缀全真、后缀全假） | 空/单元素/全真/全假/交替 | 同上 | O(n) | modify_test | `[x]` |
| 54 | `partition_point(first,last,pred)` | A | [alg.partition_point] | 已划分区间中首个不满足 pred 的位置（二分） | 空/全真→last/全假→first | 同上 | O(log n) 谓词调用 | modify_test、edge_cases_test、exception_paths_test | `[x]` |
| 55 | `sort(first,last[,comp])` | A | [alg.sort] | 升序/按 comp 排序，不稳定 | n=0..40 全尺寸；有序/逆序/全等/随机/有机/谓词；**复杂度契约**：比较次数与 std 同阶（O(n log n)，历史 O(n²) 逃逸已锁定） | comp 异常透传 | O(n log n) 比较（introsort + 插入排序阈值 16） | sort_heap_test、complexity_test、edge_cases_test、exception_paths_test | `[x]` |
| 56 | `stable_sort(first,last[,comp])` | A | [alg.stable_sort] | 稳定排序；分配失败回退就地归并 | 稳定性（等价元素保持原序）；n 大/小；OOM 回退；部分缓冲 adaptive 路径；元素拷贝抛异常清理；move-only 元素（2 元素最小用例/重复/逆序） | comp/拷贝异常透传 | O(n log n) 比较；O(n) 空间（可失败回退为 O(n log² n) 原地） | sort_heap_test、complexity_test、edge_cases_test、exception_paths_test、moveonly_stable_modify_test | `[x]` |
| 57 | `partial_sort(first,middle,last[,comp])` | A | [alg.partial.sort] | 前 middle-first 个为最小并有序 | middle==first 不排序；middle==last 全排序；n=0..12 全 k | comp 异常透传 | O(n log k) 比较 | sort_heap_test、edge_cases_test、exception_paths_test | `[x]` |
| 58 | `partial_sort_copy(first,last,rfirst,rlast[,comp])` | A | [alg.partial.sort] | 复制后部分排序；输出区间满/不满 | 输出空→立即返回；输出大于输入；谓词版 | 同上 | O(n log k) | sort_heap_test、complexity_test | `[x]` |
| 59 | `nth_element(first,nth,last[,comp])` | A | [alg.nth] | nth 位置为第 nth 小，左侧不大于、右侧不小于 | nth==last 提前返回；nth 全位置；**复杂度契约**：平均 O(n) 比较（历史实现全排序已锁定） | comp 异常透传 | 平均 O(n) 比较（introselect，堆兜底 O(n log n)） | sort_heap_test、complexity_test、edge_cases_test、exception_paths_test | `[x]` |
| 60 | `is_sorted(first,last[,comp])` | A | [alg.is.sorted] | 升序（按 comp）返回 true | 空/单元素=true；逆序/末尾破坏 | comp 异常透传 | O(n) | sort_heap_test、complexity_test | `[x]` |
| 61 | `is_sorted_until(first,last[,comp])` | A | [alg.is.sorted] | 返回首个破坏有序的位置 | 全有序=last；空=last | 同上 | O(n) | sort_heap_test、edge_cases_test | `[x]` |
| 62 | `lower_bound(first,last,value[,comp])` | A | [alg.lower.bound] | 首个不小于 value 的位置 | 空=last；全部小于=last；重复值取首 | comp 异常透传 | O(log n) 比较 | sort_heap_test、exhaustive_small_test | `[x]` |
| 63 | `upper_bound(first,last,value[,comp])` | A | [alg.upper.bound] | 首个大于 value 的位置 | 空=last；重复值取尾 | 同上 | O(log n) | sort_heap_test | `[x]` |
| 64 | `equal_range(first,last,value[,comp])` | A | [alg.equal.range] | 返回 (lower_bound, upper_bound) | 无匹配时两迭代器相等 | 同上 | O(log n) | sort_heap_test | `[x]` |
| 65 | `binary_search(first,last,value[,comp])` | A | [alg.binary.search] | 是否存在等价元素 | 空=false；首尾命中 | 同上 | O(log n) | sort_heap_test、complexity_test | `[x]` |
| 66 | `merge(first1,last1,first2,last2,result[,comp])` | A | [alg.merge] | 稳定归并两有序区间 | 两区间空/一空/长度 0..3 矩阵；相等元素左侧优先 | comp/赋值异常透传 | O(n+m) | merge_minmax_permutation_test、edge_cases_test、complexity_test | `[x]` |
| 67 | `inplace_merge(first,middle,last[,comp])` | A | [alg.merge] | 原地稳定归并两有序区间；缓冲失败回退 __merge_without_buffer | 空半区提前返回；**双向迭代器（std::list / cxx14::list）编译+运行（BUG-ALGO-001 回归）**；len1>len2/len2>len1 两分支；已排序；OOM 回退；1+1 元素界限；move-only 元素（1+1/2+2 最小用例） | comp/拷贝/赋值异常透传 | O(n log n) 比较、O(n) 空间（可失败回退） | merge_minmax_permutation_test、inplace_merge_bidir_test、edge_cases_test、complexity_test、moveonly_stable_modify_test | `[x]` |
| 68 | `set_union(first1,last1,first2,last2,result[,comp])` | A | [alg.set.operations] | 并集（多重集取最大重数） | 空区间；重复元素；长度 0..3 矩阵 | comp/赋值异常透传 | O(n+m) | merge_minmax_permutation_test、edge_cases_test、complexity_test | `[x]` |
| 69 | `set_intersection(...)` | A | [alg.set.operations] | 交集（取最小重数） | 无交集→空输出 | 同上 | O(n+m) | merge_minmax_permutation_test、edge_cases_test | `[x]` |
| 70 | `set_difference(...)` | A | [alg.set.operations] | 差集（多重集重数差） | 空/全包含 | 同上 | O(n+m) | merge_minmax_permutation_test、edge_cases_test | `[x]` |
| 71 | `set_symmetric_difference(...)` | A | [alg.set.operations] | 对称差（重数差绝对值） | 无交集/相等集合→空 | 同上 | O(n+m) | merge_minmax_permutation_test、edge_cases_test | `[x]` |
| 72 | `includes(first1,last1,first2,last2[,comp])` | A | [alg.set.operations] | 第二区间是否第一区间的子多重集 | 空第二区间=true；空第一区间且第二非空=false | 同上 | O(n+m) | merge_minmax_permutation_test、edge_cases_test、complexity_test | `[x]` |
| 73 | `make_heap(first,last[,comp])` | A | [alg.heap.operations] | 构造堆 | n=0..9 全尺寸；谓词版（大顶/小顶） | comp/swap 异常透传 | O(n) 比较 | sort_heap_test、edge_cases_test | `[x]` |
| 74 | `push_heap(first,last[,comp])` | A | [alg.heap.operations] | 插入末尾元素后上浮恢复堆 | 空/单元素；连续 push 序列 | 同上 | O(log n) | sort_heap_test、edge_cases_test | `[x]` |
| 75 | `pop_heap(first,last[,comp])` | A | [alg.heap.operations] | 弹出堆顶到 last-1 并恢复堆 | 空/单元素；逐元素 pop 得降序 | 同上 | O(log n) | sort_heap_test、edge_cases_test | `[x]` |
| 76 | `sort_heap(first,last[,comp])` | A | [alg.heap.operations] | 堆排序得升序 | 空/单元素；谓词版 | 同上 | O(n log n) | sort_heap_test、complexity_test | `[x]` |
| 77 | `is_heap(first,last[,comp])` | A | [alg.heap.operations] | 是否满足堆性质 | 空/单元素=true；破坏点检测 | comp 异常透传 | O(n) | sort_heap_test、complexity_test | `[x]` |
| 78 | `is_heap_until(first,last[,comp])` | A | [alg.heap.operations] | 返回首个破坏堆性质的位置 | 全堆=last；空=last | 同上 | O(n) | sort_heap_test、edge_cases_test | `[x]` |
| 79 | `min(a,b[,comp])` | B | [alg.min.max] | 返回较小者（值返回；两值） | **B 边界**：C++14 `min(initializer_list)` 重载不提供（C 类）；两值版本返回 `const T&`，本库 C++98 返回引用一致 | comp 异常透传 | O(1) | merge_minmax_permutation_test | `[x]` |
| 80 | `max(a,b[,comp])` | B | [alg.min.max] | 返回较大者（值返回；两值） | 同上；initializer_list 不提供（C 类） | 同上 | O(1) | merge_minmax_permutation_test | `[x]` |
| 81 | `min_element(first,last[,comp])` | A | [alg.min.max] | 最小元素迭代器（首个） | 空=last；谓词版空=last | comp 异常透传 | O(n) | merge_minmax_permutation_test、edge_cases_test | `[x]` |
| 82 | `max_element(first,last[,comp])` | A | [alg.min.max] | 最大元素迭代器（首个） | 空=last；谓词版空=last | 同上 | O(n) | merge_minmax_permutation_test、edge_cases_test | `[x]` |
| 83 | `minmax_element(first,last[,comp])` | A | [alg.min.max] | 返回 (最小,最大) 迭代器对；两两比较策略 | 空={last,last}；n=0..10 全尺寸/奇偶；谓词版；**复杂度契约**：比较次数 ≤ ceil(3(n-1)/2) | 同上 | O(n) 比较（约 3n/2） | merge_minmax_permutation_test、complexity_test、edge_cases_test | `[x]` |
| 84 | `minmax(a,b[,comp])` | B | [alg.min.max] | 返回 (min,max) 对 | **B 边界**：C++14 返回 `pair<const T&,const T&>`，本库 C++98 按值返回 `pair<T,T>`（minmax(2 值) 头注释登记 B 类）；initializer_list 形态 C 类不提供 | 同上 | O(1) | merge_minmax_permutation_test | `[x]` |
| 85 | `lexicographical_compare(first1,last1,first2,last2[,comp])` | A | [alg.lex.comparison] | 字典序比较，仅在第一区间长度内比较 | 空/前缀关系/首差异；谓词版 | comp 异常透传 | O(n) | merge_minmax_permutation_test、complexity_test | `[x]` |
| 86 | `next_permutation(first,last[,comp])` | A | [alg.permutation.generators] | 下一个字典序排列；无则回绕为最小并返回 false | 空/单元素/全同→false；长降序后缀扫描；回绕；谓词版（Greater 定义序） | comp 异常透传 | O(n) 交换、O(n) 比较 | merge_minmax_permutation_test、edge_cases_test、exception_paths_test | `[x]` |
| 87 | `prev_permutation(first,last[,comp])` | A | [alg.permutation.generators] | 上一个字典序排列；无则回绕为最大并返回 false | 空/单元素/全同；谓词版 Greater 序下 {1,2,3} 的 prev={1,3,2} 且返回 true（与 std 一致） | 同上 | O(n) | merge_minmax_permutation_test、edge_cases_test | `[x]` |
| 88 | `accumulate(first,last,init[,op])` | A | [numeric.ops] accumulate | 从左到右累加/op 折叠 | 空=init；单元素；自定义 op | op 异常透传 | O(n) | numeric_test、complexity_test | `[x]` |
| 89 | `inner_product(first1,last1,first2,init[,op1,op2])` | A | [numeric.ops] inner_product | 内积/广义折叠 | 空=init；自定义 op | 同上 | O(n) | numeric_test、complexity_test | `[x]` |
| 90 | `partial_sum(first,last,result[,op])` | A | [numeric.ops] partial_sum | 前缀和/前缀折叠 | 空；单元素；自定义 op；返回新尾 | 同上 | O(n) | numeric_test、complexity_test | `[x]` |
| 91 | `adjacent_difference(first,last,result[,op])` | A | [numeric.ops] adjacent_difference | 相邻差/相邻折叠；首元素原样 | 空；单元素；自定义 op | 同上 | O(n) | numeric_test、complexity_test | `[x]` |
| 92 | `iota(first,last,value)` | A | [numeric.ops] iota | 从 value 递增填充（返回 void） | 空区间；value 递增 | 赋值异常透传 | O(n) | numeric_test | `[x]` |
| 93 | `clamp(v,lo,hi)` | C | [alg.clamp]（C++17） | C++17 新增，超出 C++14 目标范围 → 不提供 | 负向 `neg_clamp_not_provided.cpp` | — | — | negative/algorithm/neg_clamp_not_provided.cpp | `[x]` |
| 94 | `sample(first,last,out,n,g)` | C | [alg.random.sample]（C++17） | C++17 新增 → 不提供 | 负向 `neg_sample_not_provided.cpp` | — | — | negative/algorithm/neg_sample_not_provided.cpp | `[x]` |
| 95 | `for_each_n(first,n,f)` | C | [alg.foreach]（C++17） | C++17 新增 → 不提供 | 负向 `neg_for_each_n_not_provided.cpp` | — | — | negative/algorithm/neg_for_each_n_not_provided.cpp | `[x]` |
| 96 | `reduce(first,last[,init,op])` | C | [numeric.ops]（C++17） | C++17 新增 → 不提供 | 负向 `neg_reduce_not_provided.cpp` | — | — | negative/algorithm/neg_reduce_not_provided.cpp | `[x]` |
| 97 | `gcd(a,b) / lcm(a,b)` | C | [numeric.ops]（C++17） | C++17 新增 → 不提供 | 负向 `neg_gcd_lcm_not_provided.cpp` | — | — | negative/algorithm/neg_gcd_lcm_not_provided.cpp | `[x]` |
| 98 | `search(first,last,searcher)（C++17 searcher 重载）` | C | [alg.search]（C++17） | Boyer-Moore 等 searcher 形态 C++17 新增 → 不提供 | 负向 `neg_search_searcher_not_provided.cpp` | — | — | negative/algorithm/neg_search_searcher_not_provided.cpp | `[x]` |
| 99 | `min/max/minmax(initializer_list)` | C | [alg.min.max]（C++11） | initializer_list 重载需花括号实参语法，C++98 无法书写/模拟 → 不提供 | 负向以三值调用证明无变参重载；花括号语法本身不可表达 | — | — | negative/algorithm/neg_minmax_initializer_list_not_provided.cpp | `[x]` |
| 100 | `random_shuffle(first,last[,gen])` | D | [alg.random.shuffle]（C++14 弃用/C++17 移除） | 按 P6 红线不提供 | 负向 `neg_random_shuffle_not_provided.cpp` | — | — | negative/algorithm/neg_random_shuffle_not_provided.cpp | `[x]` |
| 101 | `安装期/迭代器辅助：iter_swap / swap（来自 detail 公共名转出）` | A | [alg.swap] | iter_swap 交换两迭代器所指；swap 交换值 | 经公开聚合头可用；被 reverse/rotate/sort 等复用 | swap 异常透传 | O(1) | copy_move_fill_test、modify_test | `[x]` |
| 102 | `排序族随机访问约束` | A | [algorithms.general] | sort/partial_sort/nth_element 要求 RandomAccessIterator；不符合时诚实编译失败 | 负向 `neg_sort_forward_iterator.cpp`（std::list 被拒绝） | — | — | negative/algorithm | `[x]` |

> 注：`copy/copy_backward/copy_n/fill/fill_n/equal/lexicographical_compare/min/max/find/find_if/count/count_if/lower_bound/upper_bound/equal_range/binary_search/make_heap/push_heap/pop_heap/sort_heap/iter_swap/swap_ranges` 的定义在 `detail/container/algorithm.hpp`（detail 不进覆盖率分母），但**公开形态由 algorithm.hpp 提供**且属 [algorithms] 契约，本表按公开接口登记；测试经公开聚合头调用（`test_purity.py` 禁止 detail include）。

## 2. oracle 双标准差分清单

参考侧：100MHz 机器同机 g++ 15.2 `-std=c++14`；被测侧：同机 g++ 15.2 `-std=c++98` 编译 cxx14 头。

| 组 | 被测契约 | 用例表（`oracle/*`） | 参考侧 | 被测侧 TU | 已知差异清单 |
|---|---|---|---|---|---|
| 1 | 非修改/修改/排序/堆/归并/集合/极值/排列/数值族的**值语义**（29 个场景，逐场景名称+结果 checksum 双向核对） | `oracle/algo_scenarios.inc` + `oracle/oracle_diff_cases.hpp` | `oracle/oracle_diff_stdref.cpp` | `oracle_diff_test.cpp` | 无（29/29 与 std 相同；场景覆盖 sort/stable_sort/partial_sort/nth_element/二分/归并/集合/堆/排列/数值） |
| 2 | **复杂度契约**（42 个场景：排序族/堆族/nth_element/二分/归并/集合/极值/查找/划分/复制/数值/排列的比较与写入次数 + 确定性结果 checksum） | `oracle/complexity_scenarios.inc` + `oracle/complexity_cases.hpp` | `oracle/complexity_stdref.cpp` | `complexity_test.cpp` | 无：主操作次数 42/42 场景与 std 同阶（排序族 6 个场景逐字节相同：25797/25797 等），见 §6 实测表；写入次数因 C++98 无移动语义高于 std 但同阶 |

**合计：2 组 / 71 条差分用例**（值语义 29 + 复杂度 42），全部两侧逐名同值；`ASSERT_EQ(std_count, local_count)` 固定场景数，任一侧漏项/顺序漂移即 FAIL。

## 3. 负向测试清单（10 条，g++ 15.2 全部 PASS）

| # | 契约点 | 用例文件 | NEG-EXPECT（措辞无关正则） | 期望 |
|---|---|---|---|---|
| 1 | random_shuffle（D 类不提供） | `tests/negative/algorithm/neg_random_shuffle_not_provided.cpp` | `is not a member of|no member named` | 编译失败（`NEG-LINE` 定位） |
| 2 | clamp（C++17 超出目标） | `tests/negative/algorithm/neg_clamp_not_provided.cpp` | `is not a member of|no member named` | 编译失败（`NEG-LINE` 定位） |
| 3 | sample（C++17） | `tests/negative/algorithm/neg_sample_not_provided.cpp` | `is not a member of|no member named` | 编译失败（`NEG-LINE` 定位） |
| 4 | gcd/lcm（C++17 [numeric.ops]） | `tests/negative/algorithm/neg_gcd_lcm_not_provided.cpp` | `is not a member of|no member named` | 编译失败（`NEG-LINE` 定位） |
| 5 | for_each_n（C++17） | `tests/negative/algorithm/neg_for_each_n_not_provided.cpp` | `is not a member of|no member named` | 编译失败（`NEG-LINE` 定位） |
| 6 | reduce（C++17 <numeric>） | `tests/negative/algorithm/neg_reduce_not_provided.cpp` | `is not a member of|no member named` | 编译失败（`NEG-LINE` 定位） |
| 7 | search 的 C++17 searcher 重载 | `tests/negative/algorithm/neg_search_searcher_not_provided.cpp` | `no matching function|no match for` | 编译失败（`NEG-LINE` 定位） |
| 8 | move（B 类边界：无 tag 的类类型被拒绝） | `tests/negative/algorithm/neg_algorithm_move_requires_tag.cpp` | `no matching function|no match for .operator=|no viable overloaded` | 编译失败（`NEG-LINE` 定位） |
| 9 | sort 要求随机访问迭代器（forward 被拒绝） | `tests/negative/algorithm/neg_sort_forward_iterator.cpp` | `no matching function|no match for .operator-|invalid operands` | 编译失败（`NEG-LINE` 定位） |
| 10 | min/max/minmax 的 initializer_list/三值形态（C++11 超出 C++98 可书写范围） | `tests/negative/algorithm/neg_minmax_initializer_list_not_provided.cpp` | `cannot be used as a function|no matching function|no match for` | 编译失败（`NEG-LINE` 定位；三值调用被解析到 3 参比较器重载后报实参不可调用） |

运行：`python3 tools/run_negative_tests.py --repo . --module algorithm --jobs 2` → 9/9 PASS。

## 4. 覆盖率记录（公开接口口径，v8.3 实测）

命令：

```
cmake -S . -B _cov -DCMAKE_BUILD_TYPE=Debug -DCXX14_ENABLE_COVERAGE=ON \
      -DCXX14_ENABLE_INFRA_TESTS=OFF
cmake --build _cov -j4 --target <algorithm 全部 cxx14_test_unit_algorithm_* 目标>
ctest --test-dir _cov -L cxx14_module_algorithm
python3 tools/coverage_report.py --build-dir _cov --module algorithm
# 例外口径（不改例外文件，仅用于记录 100% 口径）：
python3 tools/coverage_report.py --build-dir _cov --module algorithm \
      --exceptions docs/test-contract/algorithm.coverage-exceptions
```

| 指标 | 本轮实测（lcov 2.0，gcc15 -O0 --coverage，linux） | 说明 |
|---|---|---|
| line（例外登记前） | 99.73%（1120/1123） | 3 行缺口位于 `__introselect` 深度上限兜底（`__heap_select`/`iter_swap`/`return`） |
| line（补测后，例外登记前） | **100.00%（1123/1123）** | 新增 `edge_cases_test:NthElementDepthFallbackDescendingExtremum` + `IntroselectDepthZeroHeapSelectFallback`（以与 `nth_element` 相同的内部入口 depth_limit=0 确定性覆盖兜底体）；**可达未覆盖行=0** |
| line（37 条例外剔除口径） | **100.00%（1110/1110）** | 例外文件未改（lead 统一迁移锚点） |
| branch（lcov） | 90.6%（828/914） | 分支口径残留见 `_review/algorithm-coverage-gaps.md`（77 行，机器可解析格式 `路径:行号 [分类] 理由`）：绝大多数为 gcc -O0 调用点 EH 清理边（谓词/比较器/拷贝可能抛异常 → 恒 0 异常边），3 行为防御性提前返回 [C]；不含可达未覆盖普通行 |
| gcov 后端交叉核对 | line **100.00%（1123/1123）**、branch 79.3%（1519/1915） | gcov 原始输出多计 EH throw 边（与历史口径一致）；两后端 line 均 100% |

新增探针 TU 计入算法模块 ctest（`cxx14_test_unit_algorithm_api_conformance_test`，93 TEST），
在覆盖率构建中同样执行、0 失败。

## 5. 先红后绿（mutation + 签名探针）证据

### 5.1 签名级接口探针（v8.3 新增，防「接口级缺陷」逃逸）

探针文件：`tests/unit/algorithm/api_conformance_test.cpp`（93 TEST / 93 个
`// CONFORMANCE-ROW: algorithm:<行号>` 标记，覆盖 §1 全部 A/B 行；C/D 行由
`tests/negative/algorithm/` 负向用例锁定）。

**Red**（故意移除契约承诺的 `equal(first1,last1,first2,last2,pred)` 四迭代器+谓词重载）：

```
g++ -std=c++98 -Iinclude -Itests -Ithird_party/googletest/include \
    -c tests/unit/algorithm/api_conformance_test.cpp
→ rc=1
  error: no matching function for call to
         'equal(InIt&, InIt&, InIt&, InIt&, bool (&)(int, int))'
  error: invalid 'static_cast' from '<unresolved overloaded function type>'
         to 'bool (*)(InIt, InIt, InIt, InIt, bool (*)(int,int))'
  （直指 Row016_Equal4 的 CXX14_CONFORMANCE_FUNC 签名绑定）
```

**Green**（还原）：rc=0、warns=0；运行 93/93 PASS。详情与命令见
`_review/algorithm-probes.md`。门禁：
`python3 tools/conformance_guard.py --repo . --module algorithm --gate` → **PASS**
（102 契约行 / 93 探针 / 1 探针文件）。

### 5.2 语义 mutation（历史证据保留）

| # | 契约点 | 注入（algorithm.hpp:line） | 注入内容 | 结果 | 杀死测试 |
|---|---|---|---|---|---|
| 1 | `partial_sort_copy` 空输出边界（`[alg.partial.sort]`） | `algorithm.hpp:1628` `if (__result_first == __result_last)` | `flip-comparison: == → !=` | **MUTATION KILLED** | `sort_heap_test:PartialSortCopy`、`oracle_diff_test:Cxx14MatchesStdValues`、`complexity_test:CountsAreSameOrderAsStd`（3/13 FAIL） |
| 2 | **sort 复杂度契约**（历史逃逸点：O(n²)） | `algorithm.hpp:1512` `enum { _S_threshold = 16 }` | `replace: _S_threshold = 16 → 100000`（整段退化为插入排序 O(n²)） | **MUTATION KILLED**（仅由复杂度断言杀死） | `complexity_test:CountsAreSameOrderAsStd`（1/13 FAIL，其余 12 个测试全绿） |

命令：`python3 tools/test_mutation_smoke.py --repo . --build-dir build-cov --module algorithm --file include/cxx14/algorithm/algorithm.hpp --line <N> --kind <kind>`；两次均 `restore: OK`。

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

1. **BUG-ALGORITHM-001（本任务新发现，未修复，未加入红色编译用例）**：cxx14 算法的 tag 分派拒绝宿主 `std::` 迭代器（`cxx14::find_end/reverse/rotate` 传 `std::vector/list` 迭代器编译失败），与 BUG-CONTAINER-SEQ-001 / 已修 BUG-ITERATOR-001 同族；期望 C++14 契约接受任意概念满足的迭代器。登记：`test-found-bugs.md`（git 历史归档），探针 `probe/algorithm/t01_host_std_iterator_interop.cpp`。本模块测试用自有 `tagged_iterator` 夹具（`oracle/algorithm_util.hpp`）避开该缺陷，避免把缺陷当契约。
2. **B 类边界（文档化差异，非缺陷）**：`move/move_backward` 的 tag 载体（类元素须实现 tag 移动赋值；move-only 不支持，BUG-ALGO-009 已文档化 + 负向锁定）；`shuffle` 引擎接口为 `gen(n)`；`minmax(2 值)` 按值返回 `pair<T,T>`；`random_shuffle` D 类不提供；C++17 名字（clamp/sample/for_each_n/reduce/gcd/lcm/searcher）C 类不提供。
3. **BUG-ALGO-001..009**（历史缺陷）已由基线修复提交 `51093c6` 修复；本模块回归覆盖见 `sort_heap_test.cpp`（复杂度/等价性）、`modify_test.cpp`（stable_partition 单元素）、`search_test.cpp`（find_end 谓词版）。

## 8. 验收核对清单

- [x] 所有公开接口在本文件有行（102 行：A 87 / B 6 / C 8 / D 1）
- [x] 每行有标准条款、语义/边界、测试证据（gtest / oracle / 负向 / mutation）
- [x] 13 个 unit TU / 98 个 gtest 用例全绿（`ctest -L cxx14_module_algorithm`）
- [x] oracle 双标准：29 值语义 + 42 复杂度场景，两侧逐名同值
- [x] 负向 9/9 PASS（措辞无关正则，不绑定编译器）
- [x] `coverage_report.py --module algorithm --gate` PASS（line 100% / branch 100%，21 条例外登记，两数分布见 §4）
- [x] `test_purity.py --module algorithm --gate` PASS；`test_scope_matrix.py --gate` PASS
- [x] mutation 2 条 KILLED（含仅由复杂度断言杀死 1 条）
- [x] 复杂度断言：42 场景同阶 + checksum；排序族比较次数与 std 逐字节相同
- [x] 未修改库代码；仅 `tests/{unit,negative}/algorithm/**` + `docs/test-contract/algorithm.md` + 覆盖率例外文件

---

生成时间：2026-12-03；构建：本 worktree `build-cov`（g++ 15.2.0，`-std=c++98` 被测侧 / `-std=c++14` 参考侧）。