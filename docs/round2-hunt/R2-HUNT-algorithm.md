# Round-2 缺陷狩猎报告 — algorithm 模块（blind hunt）

- 任务：task-4（hunter-algorithm），Round-2 盲猎
- 判定口径：`docs/round2-hunting-spec.md` §0（只记 B1/B2/B3 运行期缺陷；语言限制/纯编译期差异不记）
- 仓库基线：`~/桌面/tmp/cxx14-local/on_cxx98`（HEAD `2727940`，代码基线 `8ed1021` 之后已含 R2 容器修复）
- 时间：2026-12-07 11:04–11:40（硬截止 90 min 内完成）
- 实验代码：`~/桌面/tmp/cxx14-local/hunt-reports/algorithm/`（probe1..8、hostsort、inplace、contract_claim，
  共 11 个可独立编译的探针；临时构建目录 `/tmp/algo-hunt`）
- 盲猎纪律：未读取 `第五轮bug审查.md`、`reports/` 历史结论；只读契约 `docs/test-contract/algorithm.md` / `algorithm.coverage-exceptions`
  与公开头；未改产品源码、未改既有测试。

## 0. 结论摘要

| 项 | 计数 |
|---|---|
| B1（背离 std，运行期） | **0** |
| B2（应提供接口缺失，运行期/可用性口径） | **0** |
| B3（接口行为有误，运行期） | **0** |
| 文档问题（单列，非产品 bug） | 7 条（含契约 §7.1 已过期结论、行号/计数漂移、契约间口径冲突） |
| 编译期互操作缺口（按口径**不计** B，待裁决） | 1 类（proxy 引用迭代器 + 需要 iter_swap/搬移的算法不可用） |

在 11 个“同一语义探针 × `-std=c++98`(cxx14 头) vs `-std=c++14`(std)”差分（本机/centos6/ubuntu16 四套编译器版本
+ 本机 `-m32`）、
ASan+UBSan 下，**逐值输出全部一致**；非修改序列算法/copy/move/fill/equal/lexicographical_compare/返回迭代器语义/
谓词异常/迭代器类别分派/宿主 std 迭代器互操作均未发现运行期缺陷。

唯一与 std 输出不同的场景是 `partition` 的元素排列顺序（72 行差分，全部出自 `partition`，划分点与
`is_partitioned` 均一致）——不稳定划分的元素序是标准未指定的，**不是缺陷**。

## 1. 覆盖的面（做了什么）

### 1.1 差分探针矩阵（逐值比对，输出 diff 为空即一致）

| # | 探针 | 覆盖内容 | 差分输出行数 | 结果 |
|---|---|---|---|---|
| 1 | `probe1.cpp` | 非修改序列算法全族；copy/copy_backward/copy_if/copy_n/move/move_backward/swap_ranges/transform/fill/fill_n/generate(_n)；lexicographical_compare；空区间/首尾相同/单元素/find_end 空 needle/needle 比 haystack 长/count=0/n=0；forward/bidi/RA 分派；istream/back_insert 迭代器；谓词抛异常 6 例 | 166 | 一致 |
| 2 | `probe2.cpp` | **穷举小序列**（长度 0..5、值域 {0,1,2}，共 364 个序列）：find/find_if/find_if_not/count/count_if/adjacent_find/search/search_n/find_end/find_first_of/mismatch(3/4 迭代器,±pred)/equal(3/4,±pred)/is_permutation(3/4,±pred)/lexicographical_compare(±comp)/copy/copy_backward/copy_n/copy_if/fill_n/transform(1/2 元)/move/move_backward/rotate/rotate_copy/reverse/reverse_copy；含 `std::vector<bool>` 宿主互操作 | 159,532 | 一致 |
| 3 | `probe3.cpp` | 迭代器类别三分派矩阵：同一自定义 `W<Tag>` 迭代器分别用**宿主 std tag**（归一化路径）与**cxx14 tag**（原生路径）在 forward/bidi/random 下跑全部顺序算法与二分/极值算法，含中间/末尾返回迭代器偏移、空/端点 rotate 返回值；H 通道=std，H=C（各 104 行） | 208（H 104 + C 104） | 一致（H=std=C） |
| 4 | `probe4.cpp` | move/move_backward 的 tag 载体语义（vs C++14 真移动类型：目标值、源是否被搬空）、copy 不改源、重叠 move_backward 右移、swap_ranges/iter_swap 自交换、copy_if、拷贝赋值抛异常（传播+部分效果）、`std::string`/list/deque 宿主互操作、const 源 move 退化为拷贝 | 31 | 一致 |
| 5 | `probe5.cpp` | **cxx14 原生容器**（`cxx14::vector/list/forward_list/deque`）× cxx14 算法；输入迭代器**消费量**（find/mismatch/copy_n/equal 之后流剩余元素）；异构默认比较（`vector<double>` 查 int 键、`string` 查 `const char*`）；min/max 返回引用身份；iter_swap/swap_ranges/copy/equal 混合迭代器类型 | 60 | 一致 |
| 6 | `probe6.cpp` | **全模块小序列穷举**：remove/replace/unique 全族、partition/stable_partition/partition_copy/is_partitioned/partition_point、min/max/minmax_element、next/prev_permutation（含 comp、回绕）、sort/stable_sort/partial_sort/partial_sort_copy/nth_element/is_sorted(_until)、堆五算法、lower/upper/equal_range/binary_search、merge/inplace_merge/set_union/intersection/difference/symmetric_difference/includes、numeric 全族（accumulate/inner_product/partial_sum/adjacent_difference/iota） | 292,780 | 一致（仅 partition 元素序未指定差异） |
| 7 | `probe7.cpp` | 宿主容器/迭代器广度：`std::string` 区间（char 全序算法）、`const_iterator`、`std::map`/`std::set`（`pair<const K,V>`）、back/front/insert/ostream 迭代器、reverse_iterator、函数指针谓词/比较器 | 33 | 一致 |
| 8 | `probe8.cpp` | `vector<bool>` 位代理运行期语义（可编译子集）：find/count/equal/mismatch/lex/min/max/minmax_element/copy/copy_backward/copy_if/copy_n/fill(_n)/transform/replace(_copy)/generate_n/back_insert/for_each；cxx14 原生 `vector<bool>` 与宿主 `std::vector<bool>` 两形态 | 19 | 一致 |
| 9 | `hostsort.cpp` | 宿主 `std::vector` 迭代器上的 sort/stable_sort/partial_sort/nth_element/堆族/merge/inplace_merge/set_union/二分/partition/partial_sort_copy | 15 | 一致 |
| 10 | `inplace.cpp` | `partial_sum`/`adjacent_difference` 的**原地**（result==first）形态、`copy_backward`/`move_backward` 的 result==last 恒等形态、空区间 numeric、accumulate/inner_product | 11 | 一致 |
| 11 | `contract_claim.cpp` | 复现/反证契约 §7.1（BUG-ALGORITHM-001）声明的 `find_end/reverse/rotate` × `std::vector/list` 迭代器 | — | **契约声明不再成立**（见 §4 D-1） |

差分总样本：11 个探针、约 **45.2 万行**结果输出（452,824 行），本地 cxx14 vs std 全部一致。

### 1.2 工具与平台矩阵

- 编译命令（示例）：
  - 被测：`g++ -std=c++98 -Wall -Wextra -pedantic -DALGO_LOCAL -I on_cxx98/src/include probeN.cpp -o pN_local`
  - 参考：`g++ -std=c++14 -Wall -Wextra -pedantic probeN.cpp -o pN_std`（同一源文件，分别 `namespace A = cxx14` / `std`）
  - 差分：`./pN_local > out_local.txt; ./pN_std > out_std.txt; diff out_local.txt out_std.txt`（空即一致）
- 编译器/机器：
  | 环境 | 版本 | 探针集 | 结果 |
  |---|---|---|---|
  | 本机 gcc | 15.2.0 | probe1..10 差分 + contract_claim 反证 | 全一致；库头在 `-Wall -Wextra -pedantic` 下 **0 警告** |
  | 本机 clang | 22.1.2 (Ubuntu) | probe1/2/6 | 全一致 |
  | centos6 gcc | 4.4.7 | 1..8、hostsort、inplace、contract_claim | 全一致（修掉 2 个探针自身 UB 后） |
  | centos6 clang | 3.4.2 | 1..8 | 全一致 |
  | ubuntu16 gcc | 5.4.0 | 1..8、hostsort、inplace、contract_claim | 全一致 |
  | ubuntu16 clang | 3.8.0 | 1..8 | 全一致 |
  | 本机 `-m32` | gcc 15.2 `-m32` | 1、2、3、6、7 | 与 64 位输出全一致（diff 均为 0） |
- 动态工具：ASan+UBSan 构建并运行 11 个探针（probe1..8 + hostsort + inplace + contract_claim，其中 probe8 覆盖
  cxx14 原生/宿主 `std::vector<bool>` 两形态）→ **0 报错、0 泄漏**；
  `ASAN_OPTIONS=verify_asan_link_order=0`（本机容器环境所需），退出码 0、stderr 空。
- 异常路径：谓词/比较器/拷贝赋值抛出（int 异常）在 find_if/all_of/copy_if/lex/find_end/for_each/copy 上传播与
  部分效果均与 std 一致（`probe1` §exceptions、`probe4` §throw copy）。

### 1.3 未覆盖/局限（诚实声明）

- `shuffle`（契约 B 类：引擎接口 `gen(n)` 而非 URBG）不做 std 逐值差分——接口形态不同，应有专门分布/确定性测试。
- 复杂度计数不再重测（`complexity_test.cpp`/oracle 已有 42 场景断言）；本报告只做值语义与返回语义。
- Windows/MSVC 与 win11 平台未在本任务验证（本任务只在本机 + centos6 + ubuntu16 Linux 工具链）。
- 负向 9 例（random_shuffle/clamp/sample/gcd/for_each_n/reduce/searcher/无 tag move/forward 迭代器 sort）未重跑，
  依赖现有负向套件；盲猎未发现新增缺失名。
- `-D_GLIBCXX_DEBUG` 宿主调试迭代器互操作未作为必需项验证（非 C++14 标准要求）。

## 2. 缺陷清单

**无。** B1=0、B2=0、B3=0。以下为逐项判定的“未发现”依据（对应 §1 探针）：

1. 非修改序列算法（find* / all_of / any_of / none_of / count* / adjacent_find / find_first_of / search / search_n /
   find_end / mismatch / equal / is_permutation / lexicographical_compare）：穷举小序列 + 空区间/端点/长度不等/重复值 +
   谓词异常 + forward/bidi/RA 三分派 + 宿主 std 迭代器，全部与 std 逐值一致。
2. copy / copy_backward / copy_if / copy_n / move / move_backward / fill / fill_n / transform / generate(_n) /
   swap_ranges：返回值（result+距离、first+n、new-tail）与输出内容、空区间、n=0、重叠搬移（合法形态）、
   异常传播均一致；tag 移动载体与 C++14 移动语义可观察效果一致（目标=源值、源被搬空）。
3. 返回迭代器语义：mismatch/equal_range/minmax_element 返回对、rotate 返回 `first+(last-middle)`、
   partition 返回划分点、copy_backward/move_backward 返回 `result-(last-first)`，穷举一致。
4. 宿主 std 迭代器互操作（**契约 §7.1 声明的旧缺陷已不可复现**）：std::vector/list/deque/string/map/set/
   vector<bool>、const_iterator、reverse_iterator、流迭代器、插入/ostream 迭代器、函数指针，全部可用且行为与 std 一致
   （`probe1/3/5/7/8`、`hostsort`；含 centos6 gcc4.4.7 与 ubuntu16 gcc5.4）。
5. 与契约声明的 B/C/D 边界核对（非缺陷，属于“声明即口径”）：
   - `move/move_backward` tag 载体（无 tag 的类类型诚实编译失败）→ 与头注释一致，实测 `std::string` 场景按文档拒绝，
     tag 类型场景与 std 等价；
   - `minmax(a,b)` 按值返回 `pair<T,T>`（C++14 为 `pair<const T&,const T&>`）→ 与契约 §1 行 84 一致；
   - `swap` 标量/指针 C 类不提供（move 契约行 27，用 `std::swap`）→ 实测 `cxx14::swap(int&,int&)` 确实不存在。

## 3. 非缺陷观察（按本轮口径不计 B，供 lead 裁决）

### O-1（编译期）proxy 引用迭代器使“需要 iter_swap/元素搬移”的算法不可用

- 现象：`cxx14::vector<bool>`（即库自身容器）与宿主 `std::vector<bool>` 的位迭代器（`reference` 为代理类
  `_Bit_reference`，非真引用）传给 `iter_swap` 及其复用者时**编译失败**；而 C++98 的 `std::vector<bool>` 用
  `std::reverse/sort/partition/unique/rotate/swap_ranges/remove/next_permutation/iter_swap` 在 `-std=c++98` 下**全部可编译并正确运行**。
- 最小复现（文件：`hunt-reports/algorithm/vectorbool_proxy_compile.cpp`，可一键编译对比）：
  ```cpp
  // cxx14_side.cpp: g++ -std=c++98 -I on_cxx98/src/include cxx14_side.cpp
  #include <cxx14/container/container.hpp>
  #include <cxx14/algorithm/algorithm.hpp>
  int main() { cxx14::vector<bool> v; v.push_back(true); cxx14::reverse(v.begin(), v.end()); }
  ```
- 实际输出（g++ 15.2 / centos6 gcc4.4.7 同）：
  `cxx14/detail/container/algorithm.hpp:150: cannot bind non-const lvalue reference of type 'cxx14::_Bit_reference&' to an rvalue of type 'cxx14::_Bit_iterator::reference'`
  （`iter_swap` 内 `_ValueType __tmp(...)` / `__move_assign(*__a, *__b)` 要求真引用；`unique/remove` 的 `__move_assign` 同理）。
- std 对照：`g++ -std=c++98` + `std::vector<bool>`：编译通过，输出正确（`010101`）。
- 编译矩阵（`cxx14::vector<bool>` 侧；std C++98 侧同场景全部 OK）：
  `reverse/sort/stable_sort/partition/unique/rotate/swap_ranges/remove/next_permutation/iter_swap` = **FAIL（10 项）**；
  `copy/copy_backward/fill/find/equal/transform` = OK（6 项，运行期与 std 逐值一致，见 `probe8`）。
- 分类判定：这是**编译期可用性缺口**（契约 algorithm 行 101 `iter_swap`、行 42/44/55 `reverse/rotate/sort` 标 A；
  container-sequences 行 48/49 `vector<bool>` 位迭代器标 A，但两者组合未在任何契约中登记为边界）。
  按 lead 口径“只记 B1/B2/B3 运行期缺陷、纯编译期差异不记”，**本报告不计 B 计数**；
  但严格按 spec §5“契约声明 A → 应有该行为，实现不符即 bug”，它属于候选 B2（可用性）。**提请 lead 裁决**
  （若按可用性口径计入，则本模块为 B2=1）。
- 已确认**不是**语言限制：C++98 的 `std::vector<bool>` + `std::swap` 代理重载即可支持，std 侧可表达。

## 4. 文档问题（单列，不算产品 bug；线索“契约 §7 BUG-ALGORITHM-001 可能与实现不一致”已核实）

> 判定依据：契约 `docs/test-contract/algorithm.md`（2026-12-03 生成，末次内容修订 `e46d2b1`/2026-12-04，
> 12-06 随工程资产恢复 `6abcceb` 复原）vs 当前 HEAD 代码与后续提交。

### D-1【主要】契约 §7.1 BUG-ALGORITHM-001 结论已过期（实现已修，契约仍写“未修复”）

- 契约原文（`docs/test-contract/algorithm.md:243`）：“BUG-ALGORITHM-001（本任务新发现，**未修复**，未加入红色编译用例）：
  cxx14 算法的 tag 分派拒绝宿主 `std::` 迭代器（`cxx14::find_end/reverse/rotate` 传 `std::vector/list` 迭代器编译失败）……
  探针 `probe/algorithm/t01_host_std_iterator_interop.cpp`。本模块测试用自有 `tagged_iterator` 夹具避开该缺陷”。
- 实际：修复提交 **`6a128cc`（2026-12-03）`fix(iterator/container): 宿主 std 迭代器正向互操作（BUG-CONTAINER-SEQ-001 + BUG-ALGORITHM-001）`**
  已在 `src/include/cxx14/iterator/iterator.hpp` 增加 `iterator_detail::__host_iterator_tag` + `__iterator_category_of`，
  在“取类别”处把宿主 `std::*_iterator_tag` 归一到 `cxx14::*_iterator_tag`；且已有回归测试
  `src/tests/unit/algorithm/interop_host_std_algorithm_test.cpp`（注释即写“BUG-ALGORITHM-001 修复面”），
  契约原文提到的探针路径 `probe/algorithm/` 也已不存在（当前 `probe/` 只有 `round5/`）。
- 复现（`hunt-reports/algorithm/contract_claim.cpp`）：
  `g++ -std=c++98 -I on_cxx98/src/include contract_claim.cpp && ./a.out` →
  `find_end(vector) idx=2 / reverse(vector) ok=1 / rotate(vector) retoff=2 / reverse(list) ok=1 / rotate(list) ret=end 1`，
  **编译与运行全部通过**（本机 gcc15.2、centos6 gcc4.4.7、ubuntu16 gcc5.4 三处一致）。
- 建议：§7.1 第 1 条改写为“已修复（`6a128cc`），回归测试 `interop_host_std_algorithm_test.cpp`”，并移除失效探针路径。

### D-2 §0 公开头行数过期
- 契约 `algorithm.md:8`：“`algorithm.hpp`（**2605 行**）”；实际 `wc -l` = **2727 行**（`numeric.hpp` 158 行仍准确）。

### D-3 §1 测试 TU 计数过期
- 契约 `algorithm.md:10`：“`src/tests/unit/algorithm/`（**13 个 gtest TU** + 2 组 oracle 资产）”；
  实际目录 **18 个 `.cpp` TU**（新增 `branch_round2_test`、`copy_n_input_iterator_test`、`interop_host_std_algorithm_test`、
  `legacy_gap_test`、`moveonly_sort_test`、`moveonly_stable_modify_test` 等 R2 用例）。

### D-4 §4 覆盖率例外条数与行号过期
- 契约 `algorithm.md:162/166`：“**21 条例外行**”、表中旧行号（347/639/709/…）与 1074 行分母；
  当前权威文件 `docs/test-contract/algorithm.coverage-exceptions` 已重基线为 **37 条**（提交 `2eb3e1f`/2026-12-04
  “v8.0.0 例外行号重基线”，文件头注明“统一基线 577216a / task-139，F1 move-only 改造后行号已核对”），
  行号形如 406/420/668/730/738/…。契约 §4 整节（含 line/branch 百分比表）应以其为准重写或标注“已被例外文件取代”。

### D-5 §5 mutation 注入行号过期（照契约行号注入会打错位置）
- 契约 `algorithm.md:178-179`：`partial_sort_copy` 空输出边界在 `algorithm.hpp:1628`、`_S_threshold = 16` 在 `algorithm.hpp:1512`；
  实际当前文件：`__result_first == __result_last` 在 **1690 行**、`enum { _S_threshold = 16 }` 在 **1573 行**。
  若照契约行号跑 `test_mutation_smoke.py`，注入点会错位。

### D-6 §1 行 8 `find_end` 分派表述不精确（小）
- 契约：“forward/bidi/random **三分派**”。实现只有 forward 与 bidirectional 两个 `__find_end` 重载，
  random_access tag 经派生类到基类的转换命中 bidirectional 重载（与 libstdc++ 6.4 完全一致）；
  `rotate`（行 44）确实是三分派。建议改为“forward/bidi 两分派（RA 归入 bidi）”。

### D-7 契约间口径冲突：algorithm 行 101 把 `swap` 记为 A
- algorithm 契约行 101：“`iter_swap / swap（来自 detail 公共名转出）` A …… 经公开聚合头可用”；
  但 move 契约（`docs/test-contract/move.md` 行 27）明确 `swap` 标量/指针为 **C 类不提供**（请用 `std::swap`，负向
  `neg_swap_scalar_rejected.cpp` 锁定），实测 `cxx14::swap(int&,int&)` 确实编译失败。建议 algorithm 行 101 标注
  “swap 仅类/联合类型（标量/指针 C 类，见 move 契约行 27）”，避免两份契约互相矛盾。

## 5. 复核指引（他人如何复现本报告）

一键复现脚本：`bash ~/桌面/tmp/cxx14-local/hunt-reports/algorithm/run_all.sh [工作目录]`。实测输出摘要：

```
== 1) differential probes (cxx14 -std=c++98 vs std -std=c++14) ==
  probe1: IDENTICAL (166 lines)      probe2: IDENTICAL (159532 lines)
  probe3: IDENTICAL (H channel)      probe4: IDENTICAL (31 lines)
  probe5: IDENTICAL (60 lines)       probe6: DIFF 72 lines (partition 元素序，标准未指定)
  probe7: IDENTICAL (33 lines)       probe8: IDENTICAL (19 lines)
  hostsort: IDENTICAL (15 lines)     inplace: IDENTICAL (11 lines)
== 2) ASan/UBSan ==  10/10 exit=0, stderr=0 bytes
== 3) contract §7.1 refutation ==  find_end(vector) idx=2 / reverse ok=1 / rotate retoff=2 /
                                     reverse(list) ok=1 / rotate(list) ret=end 1
== 4) O-1 proxy compile gap ==  cxx14: COMPILE-FAIL (4 errors) ；std98: COMPILED / 010101
```

手工步骤（与脚本等价）：

```bash
R=~/桌面/tmp/cxx14-local/on_cxx98/src/include
D=~/桌面/tmp/cxx14-local/hunt-reports/algorithm
cd /tmp && mkdir -p algo-verify && cd algo-verify
# 1) 差分：每个 probe 编译两份（cxx14 / std），跑完 diff
for p in probe1 probe2 probe3 probe4 probe5 probe6 probe7 probe8 hostsort inplace; do
  g++ -std=c++98 -O1 -DALGO_LOCAL -I "$R" "$D/$p.cpp" -o ${p}_local
  g++ -std=c++14 -O1              "$D/$p.cpp" -o ${p}_std
  ./${p}_local > ${p}_local.txt; ./${p}_std > ${p}_std.txt
  if [ "$p" = probe3 ]; then   # probe3 本地输出含 H(宿主 tag)/C(cxx14 tag) 双通道，与 std 比对 H 通道
    diff <(grep '^H' ${p}_local.txt) ${p}_std.txt && echo "$p: DIFF-EMPTY (H channel)"
  else
    diff ${p}_local.txt ${p}_std.txt && echo "$p: DIFF-EMPTY"
  fi
done
# 2) ASan/UBSan（probe1..8 + hostsort + inplace）
for p in probe1 probe2 probe3 probe4 probe5 probe6 probe7 probe8 hostsort inplace; do
  g++ -std=c++98 -O1 -g -DALGO_LOCAL -fsanitize=address,undefined -I "$R" "$D/$p.cpp" -o ${p}_san
  ASAN_OPTIONS=verify_asan_link_order=0 ./${p}_san >/dev/null 2>${p}.err; echo "$p: $? $(wc -c < ${p}.err)"
done
# 3) 契约 §7.1 反证
g++ -std=c++98 -I "$R" "$D/contract_claim.cpp" -o cc && ./cc
# 4) O-1 proxy 编译缺口
g++ -std=c++98 -DUSE_CXX14 -I "$R" "$D/vectorbool_proxy_compile.cpp" -o vb_cxx   # 预期编译失败
g++ -std=c++98 "$D/vectorbool_proxy_compile.cpp" -o vb_std && ./vb_std            # 预期输出 010101
```

预期：1) 除 `probe6` 的 `partition` 元素序（标准未指定，均满足划分性质）外所有 diff 为空；
2) ASan/UBSan 无输出；3) 契约声明场景编译运行成功（与契约 §7.1 结论相反）；4) cxx14 编译失败、std C++98 通过。

## 6. 附：与既有测试的关系

本报告未修改任何产品源码与既有测试；探针只依赖公开聚合头（`<cxx14/algorithm/algorithm.hpp>`、
`<cxx14/algorithm/numeric.hpp>`、`<cxx14/container/container.hpp>`），与模块测试口径一致（经公开入口调用）。
盲猎新发现仅为文档过期（§4）与编译期 proxy 缺口（§3 O-1），均未触碰既有测试断言。
