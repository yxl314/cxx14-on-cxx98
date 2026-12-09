# cxx14 与 std 的能力对照表

> **文档定位**：按 **17 个公开模块**（+ 2 个容器半区 + 伞头）逐模块给出
> `cxx14`（纯 C++98 实现）与 `std`（C++14 参考语义）的 A/B/C/D 能力对照、
> std 对应设施与关键差异，供下游选型、迁移评估与验收对账使用。
>
> **数据截止**：2026-12-07 13:30 CST；代码冻结 `ac0080c`（`feat/r2-integration`
> = `caa4e39` + 门禁修复 + 4 个 P1/P2 修复 + 矩阵阻断项修复），最终主线 `r2-final-main`。
> 六机最终矩阵（92 组 + win11 phase2）已全部实测完成。
>
> **事实来源**：`docs/test-contract/` 19 份契约（A/B/C/D 逐行分类）、
> `docs/cxx14兼容说明.md`（写法对照与平台边界）、`docs/round2-baseline.md`（冻结基线，已归档删除，`git log` 可追溯）、
> `R2-BUG-LEDGER.md`（git 历史归档；R2 裁决台账）、`ENV-REPORT.md`（git 历史归档）/
> `LOCAL-VALIDATION.md`（git 历史归档）/ `MATRIX-SMOKE-REPORT.md`（git 历史归档）、`honor-all/MATRIX-*-REPORT.md`。
>
> **R4 结果**：六机最终矩阵已完成（`MATRIX-FINAL-R4-REPORT.md`（git 历史归档））；R3 矩阵证据基于 `8ed1021` 仅作演进参考。

---

## 0. 阅读前必读

### 0.1 判定口径（与契约完全一致）

| 判定 | 含义 | 本库做法 |
|---|---|---|
| **A** | 可等价实现 | 提供同名/近名接口，**语义与 C++14 std 一致**（oracle 双标准差分逐值/逐行对拍） |
| **B** | 有边界实现 | 提供，但带边界（元数 / 类型 / 平台 / 性能 / C++98 载体差异），契约逐条写明并用测试锁定 |
| **C** | 不可诚实模拟 | **不提供**；负向测试固化「不存在」，不以假实现冒充 |
| **D** | 废弃/移除 / 超出目标版本 | **不提供**（不实现、不转发、不 `using`） |

契约来源：`docs/test-contract/_TEMPLATE.md`、`docs/cxx14兼容说明.md` §1。

### 0.2 五条不可跨越的边界（阅读本表的前提）

1. **语言边界**：本库用纯 C++98 表达 C++14 语义。没有 `nullptr`、`constexpr` 求值、
   `auto`/`decltype`、lambda、range-for、右值引用、可变参数模板、`initializer_list`、
   `thread_local`、`alignas`、枚举类、别名模板/变量模板。
2. **载体约定**：C++14 的 `std::move` → `cxx14::move`（返回 `tag<T>` 载体）；
   `std::pair`/`std::tuple` 元素移动用 `tag` 构造；变参展开为 **0~8 元固定重载**
   （第 9 元起编译失败，负向固化）。
3. **只依赖 C++98 标准库 + 编译器内建**：禁止 `<bits/*>`、`<ext/*>`、`<tr1/*>`、
   `<cxxabi.h>`、`<unwind.h>`、`_GLIBCXX_*`、`__gthread*`、`__gnu_cxx::*`、`std::__*`。
4. **单一内存序**：atomic 全族只有 `seq_cst` 语义，不模拟 `memory_order` 弱序族。
5. **模块口径**：公开面 = 伞头 `<cxx14/cxx14.hpp>` + 17 个模块聚合头
   `<cxx14/<域>/<域>.hpp>`；细头（如 `<cxx14/container/vector.hpp>`）与 `detail/`
   不承诺稳定。

### 0.3 本表与契约的关系

- 本表的 A/B/C/D 概览是从 19 份契约**汇总**而来；**逐接口明细以契约文件为准**。
- 契约内部如有个别口径不一致（见 §6.3），本表按"行级统计/末核对清单"标注，不掩盖差异。
- 本表新增了契约中没有的两类信息：**R2 裁决状态**（§5，已按冻结 `ac0080c` 定稿）与
  **R4 定稿点**（§7.1，六机最终矩阵完成后已更新）。

---

## 1. 17 模块总览（A/B/C/D 与 std 对应设施）

> 行数口径见 §7：标注「§0 明示」= 契约文件自己写了 A/B/C/D 汇总；
> 标注「行级统计」= 契约未汇总，按接口表逐行计数（脚本统计，见 §6.2）。

| # | 模块 | 公开聚合头 | std 对应设施（C++14） | A | B | C | D | 契约规模 | 一句话差异 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | **algorithm** | `<cxx14/algorithm/algorithm.hpp>`、`numeric.hpp` | `<algorithm>` + `<numeric>` | 87 | 6 | 8 | 1 | 102（§0 明示） | 算法名/语义等价；排序族支持 tag 移动（move-only）；`initializer_list`/C++17 searcher 等 C 类不提供 |
| 2 | **atomic** | `<cxx14/atomic/atomic.hpp>` | `<atomic>`、`atomic_flag` | 28 | 8 | 9 | 5 | 50（§0 明示） | 仅 `seq_cst`；泛型 `atomic<T>`/`memory_order`/fence 不提供；后端 `__atomic`>`__sync`>MSVC>锁池 |
| 3 | **bitset** | `<cxx14/bitset/bitset.hpp>` | `<bitset>` | 50 | 5 | 0 | 0 | 55（§0 与末核对清单口径不一，见 §6.3） | C++14 `bitset` 全接口提供；64 位值载体/`to_ullong`/SGI `_Find_*` 为 B 类载体边界 |
| 4 | **chrono** | `<cxx14/chrono/chrono.hpp>`、`ratio.hpp` | `<chrono>` + `<ratio>` | 40 | 6 | 9 | 1 | 56（§0 明示） | 时长/比率/时间点等价；无 `chrono_literals`（C）；`steady_clock` 受 `CXX14_CHRONO_HAS_STEADY_CLOCK` 守卫 |
| 5 | **concurrency** | `<cxx14/concurrency/concurrency.hpp>` | `<thread>`/`<mutex>`/`<condition_variable>`/`<future>` | 13 | 11 | 2 | 0 | 26（行级统计） | 线程/互斥/条件变量/future 全族可用；`*_at_thread_exit`、`thread::id` 流输出为 C；`call_once`/`bind` 有 R2 待修项 |
| 6 | **container–sequences** | `<cxx14/container/container.hpp>` | `vector/deque/list/forward_list/array` | 104 | 13 | 7 | 0 | 124（行级统计） | 常用操作等价；`emplace` 0~8 元；32 位超 `max_size` 走 `length_error`；`initializer_list` C 类；deque ADL 缺陷已在 R2 修复 |
| 6' | **container–associative** | 同上 | `map/set/multimap/multiset/unordered_*` + 容器适配器 | 62 | 31 | 6 | 4 | 103（§0 明示） | 有序/无序容器等价；透明查找仅有序（B）；C++17 node handle/`insert_or_assign`/`try_emplace`/C++20 `contains` 为 D |
| 7 | **error** | `<cxx14/error/error.hpp>` | `<exception>`/`<system_error>`/`<stdexcept>` | 23 | 5 | 2 | 3 | 33（行级统计） | `exception_ptr` 单壳 + 平台 ABI 分派；`system_category().message()` 文本实现定义；跨 DSO/DLL 单例身份为 R2 已确认未修项 |
| 8 | **functional** | `<cxx14/functional/functional.hpp>` | `<functional>`（`function`/`bind`/`mem_fn`/`ref`/`hash`） | 38 | 14 | 2 | 2 | 56（§1 行级统计） | `function` 无 SBO（堆分配）、`bind`/`mem_fn` 0~8 元；`bind<R>` const `operator()` 缺失为 R2 已确认未修项 |
| 9 | **iterator** | `<cxx14/iterator/iterator.hpp>` | `<iterator>` | 32 | 3 | 2 | 1 | 38（§0 明示） | traits/工具/预定义迭代器等价；`move_iterator` reference 载体、宿主 std 设施互操作为 B 边界 |
| 10 | **memory** | `<cxx14/memory/memory.hpp>`、`allocator.hpp` | `<memory>`（allocator/traits/pointer_traits/uninitialized/addressof/pointer_safety） | 29 | 10 | 1 | 5 | 45（§0 明示） | 分配器/指针 traits 全族；`rebind_alloc` alias 为 C；over-aligned 分配为 C++98 扩展路径；C++17 设施 D |
| 11 | **move** | `<cxx14/move/move.hpp>` | 无直接 std（`std::move`/`forward`/`swap`/`exchange` 的 C++98 等价） | 18 | 12 | 5 | 0 | 35（§0 明示） | `tag<T>`/`rvalue<T>` 载体复刻移动调用点；无引用折叠/完美转发；`has_tag_ctor` 老编译器有 P5 边界 |
| 12 | **smart_ptr** | `<cxx14/smart_ptr/smart_ptr.hpp>` | `<memory>`（`unique_ptr`/`shared_ptr`/`weak_ptr`） | 7 | 39 | 0 | 0 | 46（行级统计） | 自实现 + tag 移动；`make_shared` 0~8；R2-SP-001（隐式转换 UAF）已修复；`unique()`/`auto_ptr` 等 D 类不提供 |
| 13 | **tuple** | `<cxx14/tuple/tuple.hpp>` | `<tuple>` | 27 | 11 | 1 | 3 | 42（§0 明示） | 0~8 元 + EBO；R2-TUPLE-001（嵌套引用 swap 丢值）已修复；`tuple_cat` pair/array 源、cv 空元素 EBO 等 P3 待修 |
| 14 | **typeindex** | `<cxx14/typeindex/typeindex.hpp>` | `<typeindex>` | 16 | 3 | 2 | 2 | 23（§0 明示） | 薄封装宿主 `type_info`；`hash_code`=name() 字节哈希；内部链接类型跨 TU 身份由宿主 ABI 决定（P2） |
| 15 | **type_traits** | `<cxx14/type_traits/type_traits.hpp>` | `<type_traits>` | 53 | 36 | 28 | 6 | 123（§0 明示） | 精确内建可用则与 std 逐值一致；老编译器（GCC4.4–4.12）为近似档（P1）；`_t`/`_v`/`is_final` 等 C |
| 16 | **utility** | `<cxx14/utility/utility.hpp>`、`index_sequence.hpp` | `<utility>`（`pair`/`exchange`/`declval`/`rel_ops`） | 15 | 20 | 2 | 1 | 38（§0 明示） | `pair` 全族 + tag 构造；`piecewise_construct` 入口 C；`swap` 标量避免二义（B）；`rel_ops` D |
| 17 | **variadic** | `<cxx14/variadic/variadic.hpp>`、`typelist.hpp` | 无可直接对应（`<temp.variadic>` 的 scoped 模拟） | 11 | 20 | 3 | 0 | 34（§0 明示） | `typelist` + `variadic::construct` + `CXX14_TYPELIST` 宏族；0~8 元、C99 变参宏边界；裸逗号实参需 typedef 中转 |
| — | **伞头 cxx14** | `<cxx14/cxx14.hpp>` + `version.hpp` | 无（组织契约） | 11 | 1 | 1 | 4 | 17（行级统计） | 17 聚合头任意顺序可用；F7/F8 宏纪律与 detail 防护；`windows.h` min/max 宏共存（WIN-F5） |

> **17 个公开模块** = algorithm / atomic / bitset / chrono / concurrency / container /
> error / functional / iterator / memory / move / smart_ptr / tuple / typeindex /
> type_traits / utility / variadic。其中 container 契约拆两个半区（sequences / associative），
> 加上伞头 `cxx14`，共 **19 份契约文件**（`docs/test-contract/README.md`）。

---

## 2. 逐模块对照

> 每节结构：**std 对应设施** → **A（等价）** → **B（边界）** → **C/D（不提供）** →
> **关键差异 / 平台关联**。接口明细请跳转对应契约文件（路径均为 `docs/test-contract/<name>.md`）。

### 2.1 algorithm

- **std**：`<algorithm>`（25.x）、`<numeric>`（26.7）。
- **A（87 行）**：非修改序列算法、修改序列算法、排序/堆/二分/排列/合并/最值、
  数值算法（`accumulate`/`inner_product`/`partial_sum`/`adjacent_difference`/`iota`）语义等价；
  oracle 差分约 **45.2 万行输出**逐值一致（`R2-BUG-LEDGER.md` §17）。
- **B（6 行）**：`move/move_backward`（tag 载体；move-only 元素需 tag 移动赋值，
  负向 `neg_algorithm_move_requires_tag.cpp` 锁定）、`shuffle`（引擎接口为 `gen(n)` 的
  C++98 载体，非 URBG）、`min/max/minmax` 两值版本（`initializer_list` 形态为 C）。
- **C（8 行）**：C++17 新增算法（`clamp`/`sample`/`for_each_n`/`reduce`/`gcd`/`lcm`/searcher 重载等）、
  `min/max/minmax(initializer_list)` 重载、无引擎版 `shuffle` 等（花括号语法/超出 C++14 目标）。
- **D（1 行）**：`random_shuffle`（C++14 已废弃）→ 用 `cxx14::shuffle`。
- **关键差异**：排序/堆/`remove`/`unique` 等经 `cxx14::move` 搬移，支持 move-only 元素
  （R4 A-R4-ALGO-001/002/003 修复后与 C++14 `[alg.sorting]` 的 MoveConstructible 要求对齐）；
  已知边界候选：`vector<bool>` 位代理迭代器使 10 个算法（`reverse`/`sort`/`partition`/`unique`/…）
  编译失败（C++98 std 同场景可编译），契约组合未登记。

### 2.2 atomic

- **std**：`<atomic>`（[atomics.types.generic] / [atomics.flag] / [atomics.fences] 等）。
- **A（28 行）**：`atomic<bool>`/整型特化（12 个）/指针特化/`atomic_flag`/自由函数
  （`store/load/exchange/CAS/fetch_*`/前后缀/复合赋值）语义等价；`ATOMIC_*_LOCK_FREE` 宏与
  `is_lock_free()` 一致性（BUG-atomic-002 回归）。
- **B（8 行）**：默认构造零初始化（比 C++14 更确定，文档化差异）；`_LOCK_FREE` 取值与后端相关
  （LOCK 后端=0）；`-m32 + FORCE_SYNC + 8 字节` 的 `is_lock_free()=false` vs
  `ATOMIC_LLONG_LOCK_FREE=2`（P3 边界，契约已声明）；`atomic_contract` 等非标准兼容设施。
- **C（9 行）**：泛型 `atomic<T>` 主模板（只声明不定义）、`memory_order`/`*_explicit`/
  `atomic_thread_fence`/`kill_dependency`、`atomic_char16_t`/`char32_t` 等。
- **D（5 行）**：`atomic_init`/`ATOMIC_VAR_INIT`/`ATOMIC_FLAG_INIT`、volatile 原子等。
- **关键差异**：**单一 `seq_cst` 政策**；后端选择规则
  `__atomic_*` > `__sync_*` > MSVC `_Interlocked*` > 锁池（`-DCXX14_FORCE_*_BACKEND` 可覆盖）；
  R2 狩猎结论 **B1=0/B2=0/B3=0**（`R2-BUG-LEDGER.md` §6）。

### 2.3 bitset

- **std**：`<bitset>`（[template.bitset]）。
- **A（50 行）**：`bitset<N>` 构造/成员/运算符/`to_string`/`to_ulong`/`all`/`hash` 全提供。
- **B（5 行）**：`bitset(unsigned long long)` 与 `to_ullong` 的 64 位载体为
  `cxx14::detail::uint64_t`（C++98 无 `unsigned long long` 词法）；SGI 扩展 `_Find_first`/`_Find_next`
  （GCC 源保留，非 C++14 标准）；`hash` 只承诺"相等→相同"不承诺数值。
- **C/D（0/0）**：C++14 `bitset` 接口全部提供（不含 C++17/20 新增）。
- **关键差异**：32 位 ILP32 下 64 位值构造不得丢高半字（BUG-BITSET-001 回归）；
  流提取在无 putback streambuf 时本库按标准文本、libstdc++ 偏离（观察项，不计缺陷）；
  `_Find_next((size_t)-1)` 与契约 #54 文字表述有出入（建议改契约文字，不计产品缺陷）。
- **口径提示**：契约 §0 写「A43/B12」、末尾核对清单写「A50/B5」，**两处不一致**（见 §6.3）。

### 2.4 chrono

- **std**：`<chrono>`（20.11）+ `<ratio>`（20.4）。
- **A（40 行）**：`ratio` 四则/比较（任意精度中间量）、`duration` 算术/`duration_cast`
  （向零截断）、`time_point`/`time_point_cast`、`system_clock`/`high_resolution_clock`、
  多实参 `common_type`（3~8 元逐级展开、不截断）。
- **B（6 行）**：墙钟精度（POSIX `gettimeofday` µs；MSVC `FILETIME` ~1ms；MSVC `system_clock`
  duration 100ns vs 本库 nanoseconds）；`steady_clock` 的平台可用性（受
  `CXX14_CHRONO_HAS_STEADY_CLOCK` 守卫，无单调源时**类型不存在**，不拿墙钟冒充）。
- **C（9 行）**：`chrono_literals`（`3s`/`500ms`）、有损隐式 duration 转换/跨 clock time_point
  转换（标准要求显式 `duration_cast`/`time_point_cast`，本库以无重载方式拒绝）、非法
  `ratio`（0 分母/溢出）、无公共 rep 或 9 元以上 `common_type`、无单调时钟平台的 `steady_clock`
  （类型不存在，不拿墙钟冒充）。
- **D（1 行）**：C++17 及以后设施（`floor/ceil/round`、calendar、`tzdb`、`duration::rep`
  转换、`time_of_day` 等）不实现。
- **关键差异**：**6 机 11 配置编译+运行全绿**（契约 §9）；R2 狩猎 164 手工差分 + 490 随机
  duration + 220 ratio 大数 + 54 边界全部与 std 逐值一致，仅 3 处契约 #56 已声明 B 类精度边界。

### 2.5 concurrency

- **std**：`<thread>`/`<mutex>`/`<condition_variable>`/`<future>`。
- **A（13 行）**：`thread` 基础成员、`thread::id` 比较/哈希、mutex 四族、锁卫兵/锁标签、
  `lock`/`try_lock` 2~8 元、`condition_variable` 族、`shared_lock`、`swap` 自由函数等。
- **B（11 行）**：`this_thread` 睡眠/让出（平台时钟）、`call_once` 0~8 元（INVOKE 语义已实测
  PMF/PMD 合法）、`condition_variable_any`、`cv_status`（struct+enum 模拟 scoped enum）、
  `future/promise/packaged_task/async`（tag 移动、0~7 元）、`launch` 位运算、`shared_timed_mutex`
  （单线程退化为无竞争即刻成功、不伪造超时）。
- **C（2 行）**：`operator<<(ostream&, thread::id)`（避免引入 iostream）、
  `set_value_at_thread_exit`/`make_ready_at_thread_exit`（C++98 无线程退出钩子）。
- **D（0 行）**。
- **关键差异 / 已知未修项（R2 CONFIRMED，fix-deferred）**：
  - **R2-CONCURRENCY-001**（P2，B1）：`call_once` 可调用对象按值保存并执行副本（DR2442 未应用）→
    对 functor 自身状态的修改对调用方不可见、多一次拷贝；
  - **R2-CONCURRENCY-002**（P3，B2）：`call_once(flag, &T::m, obj_lvalue, 42)` 混合形态编译失败；
  - 平台边界：`exception_ptr` 走 Itanium/MSVC ABI 分派（见 2.7）；TLS/线程退出钩子受限。

### 2.6 container（sequences 半区）

- **std**：`vector`/`deque`/`list`/`forward_list`/`array` + 容器适配器。
- **A（104 行）**：构造/`assign`/`emplace` 0~8/`insert`/`erase`/`resize`/`shrink_to_fit`/
  `data`/`cbegin/cend`/比较/`swap`/`max_size`/allocator 传播全族。
- **B（13 行）**：`emplace` 族 0~8 元（第 9 元编译失败）；`array` 聚合双括号初始化
  （B：`{{...}}`）；有状态 allocator 的 tag 移动赋值按运行期 allocator 相等性分派
  （相等 O(1) 窃取 / 不等逐元素 move）；`vector<bool>` 位代理边界。
- **C（7 行）**：`initializer_list` 构造/插入/赋值、非成员 `size/empty/data`（C++17）、
  `const_iterator`→`iterator` 反向转换、`deque::reserve/data`、`list::operator[]`、
  `forward_list::size/rbegin/push_back` 等标准本就不提供的形态。
- **D（0 行）**。
- **关键差异 / R2 修复**：
  - **R2-CONTAINER-SEQ-001（P2，B2）已修复**：`deque<std::string>` 等 std 元素类型的
    `_Destroy`/`__uninitialized_*` ADL 歧义（8 个常用操作不可用）→ `deque.hpp` 内 13 处
    非限定调用改为 `__deque_detail::` 限定；新增回归 TU `container_deque_std_element_adl_test.cpp`。
  - **R2-CONTAINER-SEQ-002（WONTFIX/登记）**：POC-CA=true 且实例不等时拷贝赋值不传播分配器
    （既有设计，B 类边界）。
  - **R2-CONTAINER-SEQ-003（WONTFIX/登记）**：`select_on_container_copy_construction` 固定兜底
    返回原分配器（P3，罕见用法）。
  - 32 位超 `max_size` 用例在 R2 改为**分配前 `length_error`**（C4 修复，避免 4GiB 真实分配 OOM）；
    64 位仍走标准 `bad_alloc` 路径。
  - 契约状态：**该半区契约标注「进行中」**（覆盖率未达 100%，剩余行/分支已逐条列明）。

### 2.7 container（associative 半区）

- **std**：`map`/`set`/`multimap`/`multiset`/`unordered_map`/`unordered_set`/`unordered_multimap`/
  `unordered_multiset` + `stack`/`queue`/`priority_queue`。
- **A（62 行）**：构造/赋值/迭代器/插入/删除/查找/`operator[]`/`at`/`bucket` 接口/哈希策略/
  `emplace` 0~8/`equal_range`/比较/`swap` 全族；无序容器 `load_factor`/`rehash`/`reserve`。
- **B（31 行）**：透明比较器查找（**仅有序容器** `map/set/multimap/multiset`；unordered 异构查找
  是 C++20 不提供）、tag/hint 载体、比较器口径、allocator 近似、`max_size`/`max_bucket_count`
  实现定义差异。
- **C（6 行）**：`initializer_list` 构造/插入、无序容器异构查找、`set::operator[]`（标准本就无）、
  `priority_queue` 底层比较运算等。
- **D（4 行）**：`insert_or_assign`/`try_emplace`/`node handle`（C++17）、`contains`（C++20）。
- **关键差异**：R2 狩猎 B1=B2=B3=0；self-move 赋值安全 no-op（std 为 valid-but-unspecified，
  契约已声明）；随机操作序列 14,006 条观测与 std 一致。

### 2.8 error

- **std**：`<exception>`/`<system_error>`/`<stdexcept>`（18.8/19.5）。
- **A（23 行）**：`nested_exception`/`throw_with_nested`/`rethrow_if_nested`、
  `generic_category`/`system_category` 对象、`error_code`/`error_condition` 比较族、
  `system_error` 构造/`what`、`__throw_*` 助手。
- **B（5 行）**：`exception_ptr`（ABI 委托壳，Itanium 走宿主 libstdc++ CXXABI_1.3.3 入口、
  MSVC 走 vcruntime `__ExceptionPtr*`）、tag 移动载体、安全 bool、`errc`（struct+enum 模拟
  scoped enum）、`system_category().message()` 文本取宿主 `strerror`（libstdc++ 用 switch 表，
  越界/非 errno 值属实现定义差异，不影响 `name()`/比较）。
- **C（2 行）**：`get_terminate()`（C++11 新增，无 C++98 宿主等价物）、
  `hash<error_code>` 特化（C++11 承诺，本库不提供）。契约口径：`set_terminate` 返回值已覆盖常规用例。
- **D（3 行）**：`unexpected`/`unexpected_handler`/`set_unexpected` 等 C++11 废弃项、
  `uncaught_exception`（C++17 废弃）等。
- **关键差异 / 已知未修项**：
  - **R2-error-001（P2，B1）CONFIRMED / fix-deferred**：`generic_category()`/`system_category()`
    的 inline+函数局部 static 单例在跨 DSO/DLL 边界（`-fvisibility=hidden`、`-Wl,-Bsymbolic`、
    MSVC /MT 或 /MD 的 DLL+EXE）不保证唯一，而 `error_category::operator==` 按地址比较 →
    `error_code` 与 `errc` 等价判定可能静默变 false；契约声明 A 类单例身份、未声明该 B 边界。
  - `-fno-exceptions`：error 模块可编译，`__throw_*` 退化为 `abort()`；
    `exception_ptr`/`nested_exception`/`future` 不提供（B/C 边界）。
  - **DOC-002 已关闭（2026-12-07）**：BUG-ERROR-009 源码已修且复核转绿，契约 §7 与回归用例注释已同步（本表不再有悬空描述）。

### 2.9 functional

- **std**：`<functional>`（`function`/`bind`/`mem_fn`/`reference_wrapper`/`hash`/`plus` 等）。
- **A（38 行）**：`ref/cref`、`hash`（整型/字符串/指针）、算术/比较函数对象、`placeholders`、
  `bad_function_call`、`owner_less` 等。
- **B（14 行）**：`function`（无 SBO、可调用体堆分配、值语义；无 `operator==(nullptr_t)`）、
  `bind` 0~8 元（类函数对象需 `result_type`）、`mem_fn`（对象+实参合计 0~8 元）、
  `bind<R>` 的 `_Bind_result`、PMD/PMF INVOKE 形态、`bind` 数组 decay 细节等。
- **C（2 行）**：`detail::functional::__invoke` 的公开别名（本移植不对外暴露 `cxx14::__invoke`）、
  `function(nullptr_t)` 构造（C++98 无 `nullptr_t` 类型，`nullptr` 宏映射为 0 形态）。
- **D（2 行）**：`function` 的 allocator 扩展构造（C++14 已弃用、C++17 移除）、
  `not_fn`/`default_searcher` 等 C++17 设施；另有 `bind1st`/`bind2nd`/`ptr_fun`/`mem_fun` 等
  C++11 废弃适配器族由负向用例固化（不提供，用 `bind`/`function`/`ref`）。
- **关键差异 / 已知未修项**：
  - **R2-FUNCTIONAL-002（P2，B2）CONFIRMED / fix-deferred**：`bind<R>` 的 `_Bind_result` 缺
    const `operator()`（0~8 元全缺），与契约 §1 #29/#30 "const operator() 同基类"不符 → 编译失败；
  - **R2-FUNCTIONAL-001（P3，B3）CONFIRMED / fix-deferred**：`bind` 绑定非 const 数组左值时
    decay 为 `const T*`（cxx14 输出 200）vs std `int*`（输出 100）；
  - **DOC-001**：契约 §1 #51/#53 与 §2/§8 对 PMD 弱结果类型自相矛盾（实测与 §1 及 std 一致），
    待文档批次修订。

### 2.10 iterator

- **std**：`<iterator>`（24.2/24.4/24.5/24.6/24.7）。
- **A（32 行）**：迭代器标签/`iterator_traits`/`distance`/`advance`/`next`/`prev`/
  `reverse_iterator`/`insert_iterator`/流迭代器/`begin/end` 族/`make_move_iterator` 类型。
- **B（3 行）**：`move_iterator<const 类*>::reference` 边界（文档化，未伪装成负向）；
  宿主 `std` 设施（`std::distance` 等）作用于 cxx14 迭代器的互操作边界（两套 tag 不可同一 typedef）；
  `valarray` 范围访问（宿主互操作）。
- **C（2 行）**：C++98 不可诚实模拟的形态。
- **D（1 行）**：已废弃/移除项。
- **关键差异**：`reverse_iterator::operator->`/`addressof` 必须绕过用户重载 `operator&`
  （BUG-ITERATOR-002 回归）；R2 狩猎 397 条差分断言行逐行与 std 相同；`vector<bool>` 位代理
  迭代器与算法的组合是已知边界候选（契约组合未登记）。

### 2.11 memory

- **std**：`<memory>`（allocator/allocator_traits/pointer_traits/uses_allocator/align/addressof/
  `uninitialized_*`/`pointer_safety`）。
- **A（29 行）**：`allocator<T>` 类型/构造/`allocate/deallocate`/`address`/`construct/destroy`/
  比较、`allocator_traits` 全表（含 `rebind_traits`、Note A 兜底、hint 转发、`max_size` 回退、
  `select_on_container_copy_construction`）、`pointer_traits<P>`/`<T*>`、`addressof`、
  `uninitialized_copy/copy_n/fill/fill_n`（异常安全实测）、`align`、`uses_allocator`、
  `allocator_arg`、`pointer_safety` 6 名字（A-R4-MEMORY-001 修复）。
- **B（10 行）**：`allocator::max_size` 口径（SIZE_MAX/sizeof，GCC 6.4 口径 vs LWG3190）、
  over-aligned 分配（`> alignof(long double)` 走 `__aligned_alloc` 手工对齐 + 头部扣减）、
  `is_always_equal`（C++17 名字，按 GCC 6.4 C++14 分支提供）、`pointer_traits` 无
  `element_type` 的类模板指针（K3 边界）、`__alloc_rebind`/`__alloc_traits` GNU 兼容名、
  `uninitialized_default_n`/`destroy_n`（C++17 等价物提前提供）。
- **C（1 行）**：`allocator_traits::rebind_alloc<U>`（C++14 alias template，C++98 不可诚实模拟；
  替代 `rebind_traits<U>` / `__alloc_rebind<A,U>::type`）。
- **D（5 行）**：`destroy_at`/`uninitialized_move`/`uninitialized_default_construct`/`launder`/
  `align_val_t`/`to_address`/`uses_allocator_construction_args`/`allocate_bytes` 等 C++17+ 设施。
- **关键差异 / 已知未修项**：
  - **R2-memory-001（P2，B1/B2）CONFIRMED / fix-deferred**：只提供 `construct(T*, T&)` 非 const
    钩子的合法 C++14 分配器，`allocator_traits<A>::construct(a,p,x)` 硬编译错误（钩子探测用非 const
    左值、分派却折叠成 `const _A1&`）；同时存在 const/non-const 重载时命中错误重载。
  - **R2-memory-002（P3，B2）CONFIRMED / fix-deferred**：`pointer_traits<P>::rebind` 对"类模板指针、
    有 element_type、无嵌套 rebind"缺 std 的 `__replace_first_arg` 回退 → 硬编译错误。
  - K1/K2/K3 三条已知差异在 oracle 中**双向锁定**（差异消失/扩散都会 FAIL）。

### 2.12 move

- **std**：无直接对应（C++11 移动语义 / `std::move`/`forward`/`swap`/`exchange` 的可观察语义）。
- **A（18 行）**：`swap`（类/联合三交换）、`exchange`、`declval`、`rvalue<T>` 载体、
  `move_traits`/`has_tag_ctor` 语义、源对象置空/可析构可赋值约定。
- **B（12 行）**：`tag<T>` 载体移动构造/赋值、`move<T>`（平凡类型返回副本、类返回 tag）、
  `move_if_noexcept`（公开 `nothrow_move` 定制点）、`fwd/forward`（单跳、无引用折叠）、
  派生类移动写法；`has_tag_ctor` 在 g++4.4.7/clang3.4/3.8 对私有 tag 探针的硬错误（P5，
  测试侧已用能力宏条件编译收口）。
- **C（5 行）**：右值引用/引用折叠/完美转发/`noexcept(expr)` 等语言形态。
- **D（0 行）**。
- **关键差异**：C++14 的 `T&&` 在调用点形状上由 `const tag<T>&` 复刻；
  4 条历史缺陷（`8977cff`）全部有回归覆盖，R2 狩猎 0 缺陷。

### 2.13 smart_ptr

- **std**：`<memory>`（`unique_ptr`/`shared_ptr`/`weak_ptr`/`enable_shared_from_this`/`make_shared`）。
- **A（7 行）**：`allocator_traits`/`pointer_traits`/`uses_allocator`/`allocator_arg`/
  `static|dynamic|const_pointer_cast`/`get_deleter`/`owner_less`/`hash`/`less` 特化/`swap` 等。
- **B（39 行）**：`unique_ptr`（含数组/自定义删除器）、`shared_ptr`/`weak_ptr`/`bad_weak_ptr`/
  `enable_shared_from_this` 全部为 C++98 自实现；C++14 右值移动 → `cxx14::move`；
  `make_shared`/`allocate_shared`/`make_unique` 0~8 元（9 元起负向）；无 `noexcept`（文档化
  异常保证替代）；shared_ptr 原子自由函数仅 `seq_cst` 非 `_explicit` 形态。
- **C（0 行）**、**D（0 行）**（契约表未为 C/D 设行；`unique()`/`auto_ptr`/`get_temporary_buffer`
  等 D 类由负向用例固化）。
- **关键差异 / R2 修复**：
  - **R2-SP-001（P1，B1/B3）已修复（`57cbbe6`）**：`make_shared<T>(x)` 单实参隐式转换路径曾
    经 allocator C++98 `construct(pointer, const T&)` 先造临时再拷贝、临时析构释放资源 →
    控制块内悬空（ASan heap-use-after-free）。修复 = 默认 `new_allocator` 增加 1 元模板
    `construct`（就地构造，C++14 `std::allocator` 语义），回归 TU
    `shared_ptr_bug_makeshared_implicit_conv_test.cpp`。
  - 已知环境边界（只登记不修）：`shared_ptr<void>` 的 `-m32`/GCC 5.4 行为差异；
    fancy pointer 支持有界。

### 2.14 tuple

- **std**：`<tuple>`（[tuple] 20.4）。
- **A（27 行）**：构造/赋值/`get`/`tuple_size`/`tuple_element`/`make_tuple`/`tie`/
  `forward_as_tuple`/比较六件套/`swap` 语义。
- **B（11 行）**：0~8 元定长特化 + EBO；tag 移动载体；`tuple_cat` 45 个重载（C++98 展开）；
  const/volatile 空元素不做 EBO（`sizeof(tuple<const E,int>)` 差异）；转换拷贝构造的
  explicit 性；`tuple<pair<int,int>>` 元素 swap ADL 二义等。
- **C（1 行）**：C++98 不可诚实模拟形态（如 allocator-extended 构造）。
- **D（3 行）**：`apply`（C++17）、结构化绑定相关等。
- **关键差异 / R2 修复与待修**：
  - **R2-TUPLE-001（P1，B1）已修复（`fix/r2-tuple`）**：`tuple<tuple<int&>> t(a),u(b); t.swap(u);`
    曾丢值（cxx14 `a=2 b=2` vs std `a=2 b=1`）。修复 = `tuple_swap_impl` 增加"有成员 swap"
    探测并优先于 tag 三交换；回归 TU `tuple_bug_nested_ref_swap_test.cpp`。
  - **待修（fix-deferred，P3）**：R2-TUPLE-002（cv 空元素 EBO：`sizeof(tuple<const E,int>)`
    cxx14=8 vs std=4）、R2-TUPLE-003（`tuple<pair<int,int>>` swap 二义）、R2-TUPLE-004
    （`tuple_cat` 不支持 pair/array 源）、R2-TUPLE-005（`tuple<>` 缺 tag 移动构造）、
    R2-TUPLE-006（转换拷贝构造恒 explicit）。

### 2.15 typeindex

- **std**：`<typeindex>`（[type.index]/[type.index.hash]）。
- **A（16 行）**：`type_index` 构造/比较六件套/`name`/`hash_code`/`hash<type_index>`、
  容器键可用性（与 std 逐值对拍 28 用例、同进程 std vs cxx14 552 项全等，hash 数值除外）。
- **B（3 行）**：内部链接类型跨 TU 身份由宿主 ABI 决定（P2；GCC<4.5/Clang+libstdc++/MSVC
  各不相同，cxx14 与宿主 `std::type_info` 完全一致，库无法修复）；`hash_code()` 数值不跨实现
  承诺（cxx14 统一为 `name()` FNV-1a 字节哈希，与 `__cplusplus` 无关）；`-fno-rtti` 下构造
  明确报错（跨 TU 接收/比较/hash 正常）。
- **C（2 行）**：C++98 不可诚实模拟的形态（不提供，负向固化）。
- **D（2 行）**：`raw_name()`（libstdc++ 私有扩展，不转售）、`type_index()` 默认构造
  （标准本就无，避免"空 type_index"状态）。
- **关键差异**：薄封装，不复制 `type_info` 身份信息；跨 TU 键要求用外部链接类型。

### 2.16 type_traits

- **std**：`<type_traits>`（[meta]）。
- **A（53 行）**：类别判定 30 名、变换 19 名、`integral_constant`/`true_type`/`false_type`/
  `declval`/`rank`/`extent`/`alignment_of`/`aligned_storage`/`aligned_union` 等；精确内建
  （`__is_constructible` 等）可用时与 std **逐值一致**（oracle 396 项等值）。
- **B（36 行）**：构造/赋值/析构/nothrow/trivial 族、`is_convertible`、`common_type`（1~8 元）、
  `aligned_union`（1~8 元）、`underlying_type`（GCC4.4 无内建 → 诚实不提供 `type`）等；
  **P1 老编译器近似档**：无内建时表达式 SFINAE 假阳性优先（GCC 4.4–4.12；clang3.4/3.8 落旧档）。
- **C（28 行）**：`_v`/`_t`（C++17）、`is_final`/`is_null_pointer`（C++14 但 C++98 无法诚实模拟）等。
- **D（6 行）**：`is_pod`/`is_literal_type`/`result_of`/`has_trivial_*` 等废弃项。
- **关键差异 / 注意**：`alignment_of` 口径是 **ABI 布局对齐**（C++11 `alignof`），
  i386 SysV 上 `alignment_of<double>=4`（P4；与旧 libstdc++ 的首选对齐 8 不同）；
  六机八配置（g++4.4.7/g++5.4/g++9.1/g++15.2/clang22/Apple clang17/MSVC19.51/MinGW g++16.2）
  编译+运行全绿（契约 §9）。

### 2.17 utility

- **std**：`<utility>`（`pair`/`make_pair`/`swap`/`exchange`/`declval`/`rel_ops`）。
- **A（15 行）**：`pair` 基础构造/`get`/比较、`make_pair`（decay 规则）、`swap`、`exchange`、
  `declval`、`integer_sequence`/`index_sequence`。
- **B（20 行）**：`pair` 的 tag 转发构造/tag+值/值+tag/`std::pair` 互操作、`piecewise_construct_t`
  类型与常量对象（但 pair 分段构造入口为 C）、`make_pair` 按值形参（move-only 实参不可用）、
  `move/move_if_noexcept/forward` 载体、`swap` 标量/指针不参与重载（避免与宿主 `std::swap` 二义）。
- **C（2 行）**：`pair` 分段构造入口、C++98 不可诚实模拟形态。
- **D（1 行）**：`rel_ops`（C++20 移除）。
- **关键差异 / 注意**：`pair_test::TraitsConstraints` 按能力宏**四分档**（精确档 / GCC5+ /
  GCC4.8/4.9 / 旧近似档）锁定 `is_default_constructible<pair>` 语义（C3 修复）；
  ubuntu16 clang 的参考侧宿主限制分支见 C3。

### 2.18 variadic

- **std**：无可直接对应（`[temp.variadic]` 的 scoped 模拟）。
- **A（11 行）**：`typelist` 类型表运算（`tuple_size`/`tuple_element`/`contains`/`index_of`/
  `concat`）、`CXX14_TYPELIST(...)` 定长形参表宏（1~8 元统一入口，0 元用 `null_type`）、
  `variadic::construct` 的转发语义。
- **B（20 行）**：0~8 元定长重载（第 9 元起编译失败）、`const A&` 转发、tag/函数/数组/volatile/
  成员指针元素转发载体、宏展开依赖 C99 变参宏。
- **C（3 行）**：可变参模板语法/参数包/引用折叠/完美转发；**实参含裸模板逗号**
  （如 `CXX14_TYPELIST(std::pair<int,int>)`）受预处理固有限制，必须先 typedef 中转
  （VARIADIC-001，P2/B1 文档契约不一致，已修正）。
- **D（0 行）**。
- **关键差异**：C++98 下用 typelist + 宏生成 0~8 元；9~16 元显式诊断报错（`CXX14_TYPELIST`）。

### 2.19 伞头 cxx14

- **std**：无（组织契约）。
- **A（11 行，含 2 行 A/D 分档）**：`<cxx14/cxx14.hpp>` 聚合导出 17 模块代表性公开名；
  17 个模块聚合头单头自足；任意 include 顺序（309/309 PASS）；用户关键字宏/`ext_shim` 宏
  include 后恢复（GNU/Clang）；宿主宏不改写（BUG-CXX14-001 回归）；公开面不含 detail；
  顶层不 alias `_Rb_tree` 等内部名；多 TU 一致性；`version.hpp` 版本宏。
- **B（1 行）**：库宏残留面（`-dM` 分类白名单：`CXX14_DETAIL_*` 48 / `_CXX14_*` 128 / 公开能力宏等）。
- **C（1 行）**：`initializer_list` 不导出（C++98 无该语义）。
- **D（4 行）**：C++17 名字不导出（`optional/any/variant/...`）、GNU 专有 `__gnu_cxx` 名字不导出、
  F8 ext_shim 双重包含防护（错误用法明确 `#error`）、MSVC 平台边界（`<xkeycheck.h>` 禁止关键字宏化）。

---

## 3. 横向机制对照（跨模块共性）

| 机制 | C++14 std | cxx14（C++98） | 判定 | 影响模块 |
|---|---|---|---|---|
| 移动 | `T&&` + `std::move` | `tag<T>` 载体 + `cxx14::move` | **B** | 全部 |
| 完美转发 | 转发引用 + 引用折叠 | `fwd/forward` 单跳（tag→tag、左值→`const T&`） | **B** | 全部 |
| 变参 | 参数包 | 0~8 元定长重载；9 元起编译失败 | **B** | 全部工厂/`emplace`/`bind`/`async` |
| 枚举类 | `enum class` | `struct X { enum _enum {...}; }` + 隐式转换 | **B** | `errc`/`cv_status`/`launch`/`pointer_safety` |
| `noexcept` | `noexcept` 运算符/规格 | `throw()` 或删除；异常保证文档化 | **B** | 全部 |
| 安全 bool | `explicit operator bool` | `__safe_bool` 惯用法 | **B** | 智能指针/锁/`future` |
| `initializer_list` | 花括号构造/插入 | 数组 + 迭代器范围 | **C** | 容器/算法/`pair` |
| `constexpr` 求值 | 编译期求值 | `enum`/`static const` 常量，无求值语义 | **C** | 全部 |
| 别名/变量模板 `_t`/`_v` | `typename X<T>::type` 的别名 | 不提供，手写 `typename ...::type` | **C** | 全部 |
| 内存序 | `memory_order` 弱序族 | 单一 `seq_cst` | **C** | atomic/智能指针原子操作 |
| `exception_ptr` | 标准 ABI | 单壳 + `exception_ptr_ops<platform_id>` ABI 分派 | **B** | error/concurrency |
| allocator 语义 | C++11 allocator_traits | 全表模拟 + Note A 兜底；`rebind<U>::other` 载体 | **B/C** | memory/container/smart_ptr |
| 平台平台层 | 编译器原生 | `detail/platform/**` 选择：原子 `__atomic`>`__sync`>MSVC>锁池；线程 POSIX/Win32/winpthreads/SINGLE；时钟 POSIX/Win32；EH Itanium/MSVC | **B/D** | 全库 |

### 3.1 已知缺陷/边界与模块映射（摘要）

| 边界 | 模块 | 等级 | 现状 |
|---|---|---|---|
| `make_shared` 隐式转换 UAF（R2-SP-001） | smart_ptr | P1 | **已修复**（`57cbbe6`，分支集成） |
| `deque<std 类型>` ADL 歧义（R2-CONTAINER-SEQ-001） | container-seq | P2 | **已修复**（`fix/r2-container-seq`） |
| 嵌套 `tuple<int&>` swap 丢值（R2-TUPLE-001） | tuple | P1 | **已修复**（`fix/r2-tuple`） |
| `call_once` 副本语义（R2-CONCURRENCY-001） | concurrency | P2 | 已确认 / 待修 |
| `bind<R>` 缺 const `operator()`（R2-FUNCTIONAL-002） | functional | P2 | 已确认 / 待修 |
| allocator `construct` 钩子 cv 折叠（R2-memory-001） | memory | P2 | 已确认 / 待修 |
| 跨 DSO/DLL 分类单例身份（R2-error-001） | error | P2 | 已确认 / 待修 |
| POC-CA 不传播 / `select_on_copy` 兜底 | container | P2/P3 | WONTFIX（契约登记） |
| `tuple` P3 五项（EBO、swap、tuple_cat、空 tuple 移动、explicit） | tuple | P3 | 待修 |
| `pointer_traits::rebind` 缺回退（R2-memory-002） | memory | P3 | 待修 |
| `bind` 数组 decay（R2-FUNCTIONAL-001） | functional | P3 | 待修 |

---

## 4. 平台差异与模块映射（P1–P8）

> 完整差异清单见 `docs/平台能力矩阵.md` §5；此处只列对**模块能力对照**的影响。

| ID | 差异 | 主要影响模块 | 表现 | 状态 |
|---|---|---|---|---|
| **P1** | 老编译器 `type_traits` 近似档（GCC4.4–4.12；clang3.4/3.8 落旧档） | `type_traits`、`utility`（pair 分档）、`move`（`has_tag_ctor`） | `is_constructible`/`is_convertible` 假阳性优先；测试按能力宏四分档 | B 类近似，已登记 |
| **P2** | `type_index` 内部链接类型跨 TU 身份由宿主 ABI 决定 | `typeindex` | GCC<4.5/Clang+libstdc++/MSVC 判等行为不同；Apple libc++ 可区分 | B 类边界，库无法修复 |
| **P3** | atomic `__sync` 后端 / i386 8 字节锁降级 | `atomic`、`smart_ptr`（控制块计数） | `-m32 + FORCE_SYNC + 8 字节` 时 `is_lock_free()=false` 而宏=2（契约 B4） | 契约已声明 |
| **P4** | i386 `alignment_of<double>` = 4 vs 旧 libstdc++ 参考侧 8 | `type_traits`、`memory`（over-aligned 分配） | 参考侧旧库偏差，cxx14 按 ABI 正确取值 | 测试/参考侧分档 |
| **P5** | `has_tag_ctor` 探针在 g++4.4.7/clang3.4/3.8 对私有 tag 硬错误 | `move` | 相关测试 TU BUILD-FAIL；已用能力宏条件编译收口 | 测试侧已修 |
| **P6** | MinGW winpthreads（线程/时钟走 POSIX 路径） | `concurrency`、`chrono` | win11 gcc/clang 组与 MSVC 后端不同源；`win32-emulation` 单列不计公开矩阵 | 已登记 |
| **P7** | LLP64（Windows 64 位 `long`=32、指针=64） | `atomic`（指针 CAS 测试）、全部含 `long` 转换的代码 | `reinterpret_cast<long>(void*)` 丢精度；测试改用 `cxx14::intptr_t` | 测试已修（WIN-F1） |
| **P8** | MSVC 无 `__sync_*`/`__atomic_*` | `atomic` | 后端为 `_Interlocked*`；`FORCE_SYNC_BACKEND` 4 用例 × 8 MSVC 组 = 32 条 SKIP-ENV | 平台明确排除（D 类） |

---

## 5. R2 裁决与修复状态（与模块对照的关系）

> 来源：`R2-BUG-LEDGER.md`（git 历史归档；lead 维护）。状态口径：
> `CONFIRMED`（lead 独立复现）→ `FIXED`（修复 + 回归，待集成复核）/ `WONTFIX`（契约/语言/环境）。
> 代码冻结 `ac0080c`（feat/r2-integration）已合入 **4 个 P1/P2 修复 + 1 个矩阵阻断项修复**
> （R2-SP-001 / R2-TUPLE-001 / R2-UTILITY-001+002 / R2-CONTAINER-SEQ-001 / R2-WIN-001）；
> 其余 CONFIRMED 项按"已确认 / 待修（v8.2 候选）"登记，**不影响 A/B/C/D 的既有分类**
> （它们落在已声明的 B 类边界或待后续版本修复）。

| ID | 模块 | 级别/分类 | 摘要 | 状态 |
|---|---|---|---|---|
| R2-SP-001 | smart_ptr | P1 / B1+B3 | `make_shared` 单实参隐式转换路径 UAF/double-free | **FIXED**（`57cbbe6`，已集成） |
| R2-CONTAINER-SEQ-001 | container | P2 / B2 | `deque<std 类型>` ADL 歧义（8 操作不可用） | **FIXED**（`fix/r2-container-seq`，已集成） |
| R2-TUPLE-001 | tuple | P1 / B1 | 嵌套 `tuple<int&>` swap 丢值 | **FIXED**（`f4ef972`，已集成） |
| R2-UTILITY-001 | utility/pair | P1 / B1 | 嵌套含引用 `pair` swap 丢值 | **FIXED**（`39bdefa`，已集成） |
| R2-UTILITY-002 | utility/pair | P2 / B1 | `pair::swap` 不感知 tag 移动（move-only/拷贝抛异常） | **FIXED**（同上） |
| R2-WIN-001 | atomic/win11 | 阻断 / B1+B3 | MSVC FORCE_LOCK 下 `ATOMIC_*_LOCK_FREE` 与 `is_lock_free()` 不一致（MSVC 8 组 FAIL） | **FIXED**（`0cb8805`，已集成） |
| R2-CONCURRENCY-001 | concurrency | P2 / B1 | `call_once` 执行副本、状态不可见 | CONFIRMED / 待修 |
| R2-CONCURRENCY-002 | concurrency | P3 / B2 | `call_once` 对象左值+右值实参混合形态编译失败 | CONFIRMED / 待修 |
| R2-FUNCTIONAL-001 | functional | P3 / B3 | `bind` 数组 decay 为 `const T*`（std 为 `T*`） | CONFIRMED / 待修 |
| R2-FUNCTIONAL-002 | functional | P2 / B2 | `bind<R>` 缺 const `operator()`（0~8 元全缺） | CONFIRMED / 待修 |
| R2-memory-001 | memory | P2 / B1+B2 | allocator `construct` 钩子 cv 折叠 / 命中错误重载 | CONFIRMED / 待修 |
| R2-memory-002 | memory | P3 / B2 | `pointer_traits<P>::rebind` 缺 `__replace_first_arg` 回退 | CONFIRMED / 待修 |
| R2-error-001 | error | P2 / B1 | 跨 DSO/DLL 分类单例身份不唯一 → `error_code` 等价判定失真 | CONFIRMED / 待修 |
| R2-CONTAINER-SEQ-002 | container | P2 / B3 | POC-CA=true 且实例不等时拷贝赋值不传播分配器 | WONTFIX（已登记） |
| R2-CONTAINER-SEQ-003 | container | P3 / B3 | `select_on_container_copy_construction` 固定兜底 | WONTFIX（已登记） |
| R2-TUPLE-002…006 | tuple | P3 | cv 空元素 EBO、`tuple<pair>` swap 二义、`tuple_cat` pair/array、空 tuple 移动、explicit 转换 | CONFIRMED / 待修 |
| R2-TYPE_TRAITS-001 | type_traits | P2 / B3 | i386 `alignment_of<抽象类>` 硬编译错误（std 正常） | CONFIRMED / 待修 |
| R2-UMBRELLA-001 | algorithm+container | P2 / B2 | `iter_swap` 族作用于 `vector<bool>` 位迭代器硬编译失败 | CONFIRMED / 待修 |
| R2-UTILITY-DOC-001 / ERROR-DOC-002 | 文档 | - | 契约过期文案/口径不一致（4 处） | 文档批次待更新 |

**其它狩猎终评（B1/B2/B3 均为 0）**：atomic、bitset、chrono、container-associative、iterator、
algorithm（运行期口径）、typeindex；memory/error/functional 除上表外无新增。
证据：`R2-BUG-LEDGER.md`（git 历史归档）§5–§17。

---

## 6. 契约规模统计（口径说明）

### 6.1 明示汇总（契约文件自己写了 A/B/C/D 总数）

| 模块 | A | B | C | D | 合计 | 来源 |
|---|---|---|---|---|---|---|
| algorithm | 87 | 6 | 8 | 1 | 102 | 契约 §0 |
| atomic | 28 | 8 | 9 | 5 | 50 | 契约 §0 |
| bitset | 43 | 12 | 0 | 0 | 55 | 契约 §0（与末核对清单不一，见 §6.3） |
| chrono | 40 | 6 | 9 | 1 | 56 | 契约 §0 |
| container-associative | 62 | 31 | 6 | 4 | 103 | 契约 §0 |
| iterator | 32 | 3 | 2 | 1 | 38 | 契约 §0 |
| memory | 29 | 10 | 1 | 5 | 45 | 契约 §0 |
| move | 18 | 12 | 5 | 0 | 35 | 契约 §0 |
| tuple | 27 | 11 | 1 | 3 | 42 | 契约 §0 |
| typeindex | 16 | 3 | 2 | 2 | 23 | 契约 §0 |
| type_traits | 53 | 36 | 28 | 6 | 123 | 契约 §0 |
| utility | 15 | 20 | 2 | 1 | 38 | 契约 §0 |
| variadic | 11 | 20 | 3 | 0 | 34 | 契约 §0 |

### 6.2 行级统计（契约无汇总行，按接口表逐行计数）

| 模块 | A | B | C | D | 合计 | 说明 |
|---|---|---|---|---|---|---|
| concurrency | 13 | 11 | 2 | 0 | 26 | 26 条接口行 |
| container-sequences | 104 | 13 | 7 | 0 | 124 | 契约标注"进行中" |
| cxx14（伞头） | 11 | 1 | 1 | 4 | 17 | 契约末核对清单写"契约 17 行" |
| error | 23 | 5 | 2 | 3 | 33 | 契约末核对清单写"共 33 行" |
| functional | 38 | 14 | 2 | 2 | 56 | 契约末核对清单写"§1 共 56 行" |
| smart_ptr | 7 | 39 | 0 | 0 | 46 | 契约 §0 只给分类原则，C/D 由负向用例固化 |

### 6.3 已知口径不一致（**不掩盖**）

1. **bitset**：契约 §0 写「A 类 43 行、B 类 12 行」；同一契约末尾核对清单写
   「55 行，A50/B5/C0/D0」。两处总数一致（55），A/B 拆分不一致。
   本表 §1 采「A50/B5」（与行级统计一致），并在此登记该契约内部矛盾，待契约维护者统一。
2. **container-associative**：契约 §0 写 A62/B31/C6/D4（103 行），但当前接口表按行只有约 41 行；
   §0 的 62/31 可能是按"重载族/模板实例"计数。本表采契约 §0 明示值并在此标注口径差异。
3. **chrono**：§0 写 A40/B6/C9/D1（56），正文 §1 末写"A 类 41 行 / B 类 5 行（……合并计为 B 行）"，
   总数同为 56，仅 A/B 边界行的合并方式不同。
4. **variadic**：§0 写 A11/B20/C3（34），末核对清单写"A10/B22/C2"；总数同为 34，拆分不一致。

> 交付建议：以上 4 处属**契约文档内部口径**问题，不影响功能结论；建议由 lead 在文档批次
> 统一（或明确"以接口表逐行统计为准"），本对照表在统一前保留双口径标注。

---

## 7. 未验证 / 未确认清单与 R4 更新点

### 7.1 R4 定稿结果（2026-12-07，已按冻结 `ac0080c` 更新）

1. ✅ **§0 数据截止与分支**：数据截止 2026-12-07，分支/冻结 commit = `ac0080c`（feat/r2-integration）；
   最终主线 `r2-final-main`（src 与 ac0080c 相同）。
2. ✅ **§1 总览计数**：单组 TU = **279**（275 基线 + 4 个 R2 回归测试）；A/B/C/D 计数按各契约原文汇总。
3. ✅ **§5 R2 裁决状态**：4 个 P1/P2 修复 + 1 个矩阵阻断项修复已由六机矩阵复核通过（见 §5 表）。
4. ✅ **§4 P1–P8 平台映射**：与 `docs/平台能力矩阵.md` R4 定稿同步。
5. ✅ **§2 各模块"六机/矩阵"表述**：R4 在冻结 `ac0080c` 上 92 组主矩阵 + win11 phase2 全部实测，
   `MATRIX-FINAL-R4-REPORT.md`（git 历史归档）为最终矩阵证据。

### 7.2 未验证/未确认项（禁止编造）

| # | 项 | 现状（R4 后） |
|---|---|---|
| U1 | win11 R3 剩余 18 组 + phase2 11×24 | ✅ R4 已补齐（24/24 + phase2 264/264 PASS） |
| U2 | macos 全部矩阵组 | ✅ R4 4/4 组 279/0/0 |
| U3 | ubuntu22 其余 15 组 | ✅ R4 16/16 组全绿 |
| U4 | 逐机宏探测（后端/宽度实测） | 本地不存在；文档中后端/宽度取值仍标「推导（未验证实测）」 |
| U5 | `feat/r2-integration` 三配置全量 ctest | ✅ R4 冻结树 335/335 PASS、0 warning |
| U6 | R4 矩阵单组 TU 数 | ✅ 固定为 **279**（275 + 4 R2 回归） |
| U7 | 契约 §6.3 四处口径不一致 | 已登记，待契约维护者统一（不影响本表结论） |

### 7.3 维护约定

1. 本表任何 A/B/C/D 变更必须以**契约文件**为准；不得只改本汇总表。
2. 新增/修改模块契约时同步本表 §1 与 §2 对应小节，并在 §6 更新计数。
3. R4 完成后按 §7.1 逐项定稿，并更新文首数据截止与分支。

---

### 7.1 真实项目（cpp-sort / ConcurrentQueue）验证边界（v8.3.1）

来源：`example/port/reports/findings.md`（提交 `54e9431`；worktree
`_wt/example-port/example/port/`，最小复现 `scripts/findings/p*.cpp`）。
实际结果：cpp-sort 1.17.3 **1356/1356 PASS / 0 warning**；ConcurrentQueue v1.0.5
**6 组合矩阵 45/45 PASS**（TSan 仅测试脚手架竞态；hook closure=0）。
下表把移植暴露的 **B1–B9** 与**明确不吸收的 C4/C6/C7** 登记为边界；A1/A2 由
v8.3.1 修复中（不是已修），C1/C3/C5 仅补证据引用。

| 编号 | 设施 | 与 std 的差异 | 分类 | 最小复现要点 | 消费方适配 |
|---|---|---|---|---|---|
| B1 | `move/forward` | 返回 `tag<T>` 载体而非 `T&&`；无引用折叠 | B | `p16_move_type.cpp` | 移动点用 `tag<T>`/`cxx14::move`；转发用 `fwd/forward` 单跳 |
| B2 | `begin/end` | 需嵌套 iterator typedef；成员-only range 不匹配（A2 同根因） | B/C++98 边界 | `p3_begin.cpp` | C++98：补五件套 typedef；C++11+ 消费方言由 v8.3.1 修复中 |
| B3 | 迭代器 tag | `cxx14::*_iterator_tag` ≠ `std::*_iterator_tag`（两套类型） | B | `p4_tags.cpp` | 走 `iterator_traits`/算法分派，勿 `is_base_of<std::...>` 硬分派 |
| B4 | `swap` | 标量/指针无 `cxx14::swap` 重载（仅类/数组） | B | `p20_swap.cpp` | 标量用宿主 `std::swap` |
| B5 | `exchange` | 按值返回要求可拷贝；move-only 失败 | B | `p9_exchange.cpp` | move-only 用 tag 入口（返回 `rvalue<T>`） |
| B6 | `declval` | `declval<T>()` 返回 `T&`（std 为 `T&&`） | B | `p24_declval.cpp` | 仅未求值上下文；右值语义处改显式类型计算 |
| B7 | `unique_ptr`/`make_unique` | 移动入口为 `tag<unique_ptr>`；`make_unique` 返回工厂载体 | B | `p14_uptr.cpp`、`p19` | 调用点改 `cxx14::move(uptr)`；结果显示接收载体 |
| B8 | `reverse/move_iterator` | 与 `std::reverse_iterator/std::move_iterator` 不同类（特化歧义） | B | `p23_rev_identity.cpp` | 定制点按 cxx14 类型偏特化，或经 `iter_swap/iter_move` 通用函数 |
| B9 | `pair/tuple` | 与宿主 std 类型不同；无 `get`/`tuple_element` 互操作 | B | `p10_pair.cpp` | 边界显式转换；`get/tuple_element` 用于 cxx14 类型 |
| C4 | `make_unique` 返回 `unique_ptr<T>` | 返回工厂载体，非 `unique_ptr<T>` | C（不吸收） | `p19_make_unique.cpp` | 显式接收载体再构造目标 |
| C6 | 宿主 `std::pair/std::tuple` 的 `get/tuple_element` 互操作 | `cxx14::get<0>(std::pair<...>&)` 无匹配 | C（不吸收） | `p10_pair.cpp` | 在 cxx14 类型上使用，边界处转换 |
| C7 | `wait_*_timed` 的 `std::chrono` 形参 | 形参为 `cxx14::chrono::duration`，无隐式转换 | C（不吸收） | CQ 移植 4 处调用点 | 边界换算为 cxx14::chrono |
| C1 | alias template `*_t/*_v` | 语法级不可提供（已有 C 登记） | C | `p5_alias.cpp` | 改写 `typename ...::type` |
| C3 | `integral_constant` constexpr `operator()` | C++98 无 constexpr（已有 C 登记） | C | `p6_integral_constant.cpp` | 用 `::value` |
| C5 | `memory_order` 弱序/fence | 有意只提供单一强序（已有 C 登记） | C | `p18_missing.cpp` | 保留宿主强序或接受 seq_cst |
| A1/A2 | `char16_t/char32_t` trait / 成员-only range | C++11+ 消费方言可见的缺陷 | A（**v8.3.1 修复中**，非已修） | `p1_char_traits.cpp`、`p3_begin.cpp` | 等待修复；临时可定向回退宿主 std 实现 |

> 证据索引：`example/port/logs/`（cpp-sort build/ctest、CQ 矩阵/TSan/closure），
> 复现命令见 findings.md §6。本表不改变 A/B/C/D 契约统计口径（§6），也不新增契约行。

## 8. 数据来源与证据索引

| 内容 | 路径（相对 `~/桌面/tmp/cxx14-local/` 或仓库根） |
|---|---|
| 19 份模块契约（A/B/C/D 逐行） | `on_cxx98/docs/test-contract/` |
| 兼容性写法对照与 C/D 总表 | `on_cxx98/docs/cxx14兼容说明.md` §1–§11 |
| Round-2 冻结基线（计数/矩阵口径） | `on_cxx98/docs/round2-baseline.md`（已归档删除） |
| 测试规范（oracle/负向/覆盖率/门禁） | `on_cxx98/docs/test-spec.md` |
| R2 裁决台账 | `R2-BUG-LEDGER.md`（git 历史归档）|
| 六机环境核验 | `ENV-REPORT.md`（git 历史归档）|
| 本地三配置全量验收 | `LOCAL-VALIDATION.md`（git 历史归档）|
| 四机冒烟实测 | `MATRIX-SMOKE-REPORT.md`（git 历史归档）|
| Linux R3 矩阵（PART C） | `honor-all/MATRIX-LINUX-REPORT.md` |
| win11 矩阵（R1/R2 完整 + R3 部分） | `honor-all/MATRIX-WIN11-REPORT.md` |
| 平台矩阵与 P1–P8 落表 | `on_cxx98/docs/平台能力矩阵.md` |
| 产品/测试源码（模块实现） | `on_cxx98/include/cxx14/<模块>/`、`on_cxx98/tests/` |
