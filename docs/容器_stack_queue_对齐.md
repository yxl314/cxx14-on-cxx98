# 容器适配器 stack / queue / priority_queue 对齐（task-29）

> 定位：六个容器任务之⑥。按「直接拷贝 GCC 6.4 libstdc++ 源码改造」要求实现
> `cxx14/container/{stack,queue,priority_queue}.hpp`（namespace `std` → `cxx14`），
> 复用 task-22 容器支撑层（allocator/memory/iterator/algorithm/pair/functional/
> functional_hash）与已合入的 `cxx14::deque` / `cxx14::vector`。
>
> **2026-11-27 task-5（C++14 分支口径复核）更新**：三个头已按 `__cplusplus == 201402L`
> 逐 `#if` 复核（源条件项 8+13+2=23，含 `__cplusplus` 7+12+1=20），结论：
> `stack.hpp` / `queue.hpp` 现版即 C++14 选中分支语义（代码零改动）；`priority_queue.hpp`
> 删除 GCC/C++14 均不提供的六个比较运算符（唯一语义改动）。矩阵与差异说明见
> [`容器_stack_queue_C++14分支矩阵.md`](容器_stack_queue_C++14分支矩阵.md)；本文件 §7 为复核摘要。

> **状态更新（最终 main `d273387`）**：本文是分支时点记录。文中列出的「他人基线/已知问题」
> （5 个 move 测试 TU 的 23 条 `-Wmismatched-new-delete`、Windows `sys/socket.h` 缺失与
> `functional_hash.hpp` 的 17 条 `-Wlong-long`、list.hpp C++14 分支差分阻塞、`container_set_test`
> 空引用 UB 等）均已由 platform / vector / set 任务修复并合入 main；最终三端 0 警告、ctest（当时快照）57/57、
> asan-test/ubsan-test 全过，以 `README.md` 与 `docs/el6_gcc44验证.md` 为准。

## 0. 交付清单

| 文件 | 行数 | 内容 |
|---|---|---|
| `src/include/cxx14/container/stack.hpp` | 279 | `cxx14::stack<T, Container = cxx14::deque<T>>` |
| `src/include/cxx14/container/queue.hpp` | 279 | `cxx14::queue<T, Container = cxx14::deque<T>>` |
| `src/include/cxx14/container/priority_queue.hpp` | 253 | `cxx14::priority_queue<T, Container = cxx14::vector<T>, Compare = detail::container::less<value_type>>` |
| `src/include/cxx14/container/container.hpp` | +3 行 | 聚合头追加 stack/queue/priority_queue 三个 include（仅追加自己的） |
| `src/tests/container_stack_queue_test.cpp` | 608 | stack + queue 公开面自测（2292 checks） |
| `src/tests/container_priority_queue_test.cpp` | 490 | priority_queue 公开面自测（1150 checks；含“不提供比较运算符”SFINAE 探针） |
| `src/tests/negative/neg_container_adaptor_*.cpp` | 4 个 | 负向：缺 back/缺 front/非随机访问容器/emplace 9 元 |
| `docs/容器_stack_queue_对齐.md` | 本文件 | 对齐清单与验证数据 |
| `docs/容器_stack_queue_C++14分支矩阵.md` | 新文档 | task-5：23 个源条件项逐条矩阵 + 差异说明 + 三端/probe 证据 |

## 1. 设计约定（C++98 改造）

### 1.1 移动语义

| C++11/14 写法 | 本库约定 |
|---|---|
| `push(T&&)` | `push(const cxx14::tag<T>&)`；栈/队列委派底层容器 `push_back(tag)`，`priority_queue` 在容器 tag 移动后再 `push_heap` |
| `emplace(args...)` | 0~8 元定长重载（与 variadic 支撑层契约一致），委派底层容器 `emplace_back(args...)`；`priority_queue::emplace` 之后再 `cxx14::push_heap` |
| 适配器移动构造/赋值 | `stack(const cxx14::tag<stack>&)` / `queue(...)` / `priority_queue(...)` 载体形态；`priority_queue` 的比较器按值复制（C++98 无移动语义） |
| `swap` | 成员 `swap` 按 GCC 原文 `using std::swap; swap(...)` 走 ADL；另提供同命名空间非成员 `swap` 重载 |

### 1.2 与 GCC 原文的语义等价改写

1. **比较运算符**：GCC 6.4 用底层容器的 `operator==` / `operator<`（`x.c == y.c`）。
   本库容器（deque/vector）只提供迭代器比较、未提供容器级比较运算符，故改为
   `cxx14::equal` / `cxx14::lexicographical_compare` 对 `[begin,end)` 逐元素比较，
   可观察语义与字典序完全一致；要求自定义底层容器提供 `begin()/end()`。
   **适用范围仅 stack / queue**：GCC 6.4 `stl_queue.h:613`（GCC 4.4.7 同文）明确
   “No equality/comparison operators are provided for priority_queue”，C++14 标准亦
   不提供；故 `priority_queue` **不提供**任何比较运算符（task-5 已删除历史误加项，
   见矩阵文档 §2.1）。
2. **默认比较器**：GCC 为 `std::less<value_type>`；本库顶层 `cxx14::less` 由
   smart_ptr 兼容层 `ext_shim.hpp` 提供（含伞头时可见），容器聚合头单独使用时
   不可见，因此 `priority_queue` 的默认参数显式写
   `cxx14::detail::container::less<value_type>`（不依赖 include 顺序）。
3. **比较器按值传递**：堆算法按 GCC 6.4 语义接收 `_Compare` 值/引用；有状态比较器
   随容器复制、`swap` 时随容器交换（测试固化）。
4. **C++14 allocator 扩展构造**（`uses_allocator` 转发、`priority_queue(const Alloc&)`
   等）不实现：C++98 无分配器传播约定，容器任务也不使用；文档记录为已知跳过项。
5. `constexpr` / `noexcept` / `= delete` / `using` 别名 / `auto` / `decltype` /
   `initializer_list` 按库既有约定改写或不实现；C++17 废弃接口不实现。

### 1.3 边界（已写入实现注释与测试注释）

- `stack`/`queue` 的默认容器 `cxx14::deque` 的 `push_back(tag)` 是**拷贝语义**
  （deque 文档写明）；因此「仅 tag 可移动、不可拷贝」元素必须用 `cxx14::vector`
  作 stack 底层（queue 需要 `pop_front`，deque 无移动 push → 不可拷贝元素不能
  直接用于 queue）。
- `priority_queue` 元素必须**可拷贝**：GCC 6.4 `stl_heap.h` 共享主体在 C++14 下用
  `_GLIBCXX_MOVE`（= `std::move`）搬运元素，而现版 `detail/container/algorithm.hpp`
  的堆算法按值拷贝移植（支撑层缺口，矩阵文档 §2.2；`algorithm.hpp` 不在 task-5 写范围），
  tag 移动只发生在 push 入容器阶段。测试用「可拷贝 + 支持 tag 移动」的元素覆盖该路径。
- `priority_queue` 要求底层容器随机访问（本库 `vector` / `deque` 均满足）；
  非随机访问容器必须编译失败（负向用例固化）。

## 2. GCC 6.4 源文件映射与保留 / 改写 / 跳过

参考源：`src/third_party/gcc-6.4/include/c++/6/bits/stl_stack.h`（335 行）、
`bits/stl_queue.h`（632 行，含 queue 与 priority_queue）。

| 本文件 | GCC 源 | 参考行数 | 保留 | 改写 | 跳过 |
|---|---|---|---|---|---|
| stack.hpp | stl_stack.h | 335 | 类名 `stack`、模板参数形式、`value_type/container_type/size_type/reference/const_reference`、`empty/size/top/push/pop`、六个比较运算符、`swap` 与接口顺序 | 右值 push→tag；变参 emplace→0~8；比较运算改 equal/lexicographical_compare；C++11 移动构造→tag 载体；`__glibcxx_class_requires` 概念宏删除；注释/文档结构保留并补 C++98 说明 | C++14 allocator 扩展构造、`uses_allocator` 转发、`initializer_list` 构造、`_GLIBCXX_*` 宏/visibility |
| queue.hpp | stl_queue.h（queue 段） | 632（queue 段） | 类名、接口顺序、`front/back/push/pop/emplace/swap`、六个比较运算符 | 同 stack：tag/0~8 emplace/比较改写/移动构造 tag 载体 | allocator 扩展构造、initializer_list |
| priority_queue.hpp | stl_queue.h（priority_queue 段） | 632（priority_queue 段） | 类名、`top/push/pop/emplace/swap`、迭代器区间构造、堆调用顺序（构造 `make_heap`、push `push_heap`、pop `pop_heap`+`pop_back`）、非成员 `swap`、`value_compare` typedef（**比较运算符按 GCC 原文不提供**：`stl_queue.h:613`；task-5 已删历史误加项） | 默认比较器 `std::less`→`detail::container::less`；右值 push→tag；变参 emplace→0~8；移动构造 tag 载体（比较器按值复制）；比较运算改 equal/lexicographical_compare；`__is_nothrow_swappable` 等 C++11 表达式删除 | C++14 allocator 扩展构造/`uses_allocator`、`piecewise`/`initializer_list` 构造、并行/诊断宏 |

行数统计：参考源 967 行（stack 335 + queue 632）→ 本任务三个头 811 行
（stack 279 + queue 279 + priority_queue 253，含 task-5 复核注释；priority_queue
另删 6 个运算符约 -58 行）；删减面为 C++11/14 专属设施、概念宏、诊断/allocator
扩展构造与注释压缩。

## 3. 接口覆盖矩阵（测试逐项断言）

| 接口 | stack | queue | priority_queue |
|---|---|---|---|
| 类型别名 value_type/container_type/size_type/reference/const_reference | ✔ | ✔ | ✔（另 `value_compare`） |
| 默认构造 / 显式容器构造 / 拷贝构造 / 拷贝赋值 | ✔ | ✔ | ✔ |
| tag 移动构造 / tag 移动赋值 | ✔ | ✔ | ✔ |
| 比较器构造 / 比较器+容器 / 迭代器区间 / 区间+比较器 | — | — | ✔ |
| empty / size | ✔ | ✔ | ✔ |
| top（const 两套） | ✔ | — | ✔ |
| front / back（const 两套） | — | ✔ | — |
| push(const T&) / push(tag) | ✔ | ✔ | ✔ |
| pop | ✔ | ✔ | ✔ |
| emplace 0~8 元 | ✔ | ✔ | ✔ |
| swap（成员 + 自由函数） | ✔ | ✔ | ✔ |
| 六个比较运算符 | ✔ | ✔ | —（GCC/C++14 不提供；编译期 SFINAE 探针固化） |
| 自定义底层容器 | ✔（MyStackContainer） | ✔（MyQueueContainer） | ✔（cxx14::deque / 自定义区间容器） |
| 仅 tag 可移动元素 | ✔（vector 底层） | 边界（deque 拷贝语义） | 元素需可拷贝（堆算法按值拷贝，矩阵文档 §2.2） |
| 有状态比较器 | — | — | ✔（比较次数 + swap 随容器交换） |
| 异常安全 | ✔（push 拷贝抛异常 size 不变、计数配平） | ✔ | ✔ |
| 分配计数配平 | ✔（vector+CountAlloc） | ✔（deque+CountAlloc） | ✔（vector+CountAlloc） |
| 随机序列与 std 适配器差分 | ✔ std::stack | ✔ std::queue | ✔ std::priority_queue（大/小顶） |

复杂度（与 C++14 标准一致）：stack push/pop/top O(1)；queue push/pop/front/back O(1)
（deque 均摊）；priority_queue top O(1)、push O(log n)、pop O(log n)、emplace O(log n)、
迭代器区间构造 O(n)（插入 + `make_heap`）。

## 4. 测试覆盖

- `container_stack_queue_test.cpp`（608 行，2292 checks）：类型别名、构造/赋值
  （默认/容器/拷贝/tag 移动）、stack 与 queue 全部公开成员、自定义底层容器、
  仅 tag 可移动不可拷贝元素（vector 底层）、异常安全（抛异常元素 + 存活计数）、
  计数分配器配平、与 `std::stack`/`std::queue` 的 400 步随机序列差分。
- `container_priority_queue_test.cpp`（490 行，1150 checks）：类型别名、全部构造
  （默认/比较器/容器/比较器+容器/区间/区间+比较器/拷贝/tag 移动）、全部公开成员、
  有状态比较器（比较次数 + swap 交换）、tag 移动元素、异常安全、计数分配器、
  与 `std::priority_queue` 的随机差分（大顶/小顶）、pop 序列有序性；
  另含 C++98 SFINAE 探针固化「不提供比较运算符」口径（自查 std::queue 有 ==、
  cxx14::priority_queue 与 std::priority_queue 均无 ==）。
- 负向 4 例（`neg_container_adaptor_*.cpp`，`NEG-EXPECT`+`NEG-LINE`）：
  底层容器缺 `back()`（stack::top 必须失败）、缺 `front()`（queue::front 必须失败）、
  非随机访问容器（priority_queue::push 必须失败）、`stack::emplace` 9 元实参
  （0~8 定长上限，必须失败）。

## 5. el6 双编译器验证数据（task-29 历史数据；本轮三端口径见 §7 与矩阵文档 §3）

命令（历史：当时 pad/开发机不编译不运行；现为三端）：

```bash
cd /tmp/container-adaptor
python3.11 src/tools/el6_ci.py --repo . --cxx g++ --jobs 2
python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 2
```

| 项目 | el6 GCC 4.4.7 | el6 GCC 9.1.1 |
|---|---|---|
| 自测 TU（rebase 后基线 46 + 新增 2 = 48） | **48/48 PASS** | **48/48 PASS** |
| 构建告警（0 警告硬门禁） | **0** | **0** |
| 负向测试（含本任务 4 例） | **73/73 PASS** | **73/73 PASS** |
| 布局守卫 check_layout | 通过（6 模块聚合头；容器模块内细头互包含） | 同左 |
| port_audit | 通过 | 同左 |
| GCC 6.4 原生测试重放 | 全部 PASS | 全部 PASS |
| valgrind-3.8.1 memcheck（两个新测试，-g -O0） | **0 error / 0 leak** | 同二进制可复用 |

基线对照：本分支基于 main `0d1ca66` 开发（当时 44 自测 / 0 警告）；提交前
main 前进到 `cb8cd50`（list / forward_list 合入），已 `git rebase main` 后再
复验：基线 46 自测（新增 list/forward_list 2 个 TU）+ 本任务 2 个自测 = 48/48、
负向 73/73（基线 69 + 本任务 4），其余门禁不变。

## 6. 复现与后续

```bash
# 单项
cd /tmp/container-adaptor/src
g++ -std=c++98 -O2 -pthread -Wall -Wextra -pedantic -I include \
    tests/container_stack_queue_test.cpp src/libs.cpp -o /tmp/sq && /tmp/sq
g++ -std=c++98 -O2 -pthread -Wall -Wextra -pedantic -I include \
    tests/container_priority_queue_test.cpp src/libs.cpp -o /tmp/pq && /tmp/pq
python3.11 tools/run_negative_tests.py --repo . --cxx g++ --cxxflags "-Wall -Wextra" --jobs 2
python3.11 tools/check_layout.py --repo .
python3.11 tools/port_audit.py
```

后续（非本任务）：deque 的 tag push 若能改为移动语义，queue 即可承载不可拷贝
元素；`priority_queue` 若希望支持不可拷贝元素，需要支撑层 `algorithm.hpp` 的堆算法
改为 tag 移动版（GCC 6.4 共享体在 C++14 下即 `_GLIBCXX_MOVE`=std::move；现版按值
拷贝，矩阵文档 §2.2）；另需补 `is_heap` / `is_heap_until`（矩阵文档 §2.3）。

## 7. task-5：C++14 分支口径复核（2026-11-27）

矩阵与逐条依据见 [`容器_stack_queue_C++14分支矩阵.md`](容器_stack_queue_C++14分支矩阵.md)。摘要：

### 7.1 复核方法与统计

- 口径：GCC 6.4 源每个 `#if/#elif` 按 `__cplusplus == 201402L` 求值，取 C++14 编译器实际
  编译的分支；C++98-only 回退与 C++17+ 跳过（方法论：`docs/待办事项.md` §2.1）。
- 源条件项：`stl_stack.h` 8（含 `__cplusplus` 7）、`stl_queue.h` 13（12）、`stl_heap.h` 2（1），
  合计 **23 项 / 20 处 `__cplusplus` / 0 处 `#elif`**；矩阵 35 行全部覆盖。
- 现版三个头已无 `__cplusplus` 条件分支（`grep -cE '^#\s*(if|elif).*__cplusplus'` = 0）。

### 7.2 结论

| 文件 | 复核结论 | 本轮改动 |
|---|---|---|
| `stack.hpp` | 现版 = C++14 选中分支的 C++98 落地（含 tag 移动、0~8 emplace、成员/非成员 swap、六个比较运算符；默认构造/容器构造等价、allocator 扩展构造按全库约定跳过） | 仅补注释 |
| `queue.hpp` | 同 stack（另 front/back、pop→pop_front） | 仅补注释 |
| `priority_queue.hpp` | 现版基本对应 C++14 选中分支；**发现实质差异**：多提供 6 个比较运算符（GCC 6.4 / GCC 4.4.7 均明写不提供，C++14 标准不提供，堆内部序列不唯一 → 语义不可靠） | **删除 6 个运算符** + 测试/文档同步 |
| `detail/container/algorithm.hpp`（只读评估） | 适配器所需 make/push/pop/sort_heap 已就位；两项支撑层 C++14 口径缺口：① 堆算法按值拷贝而非 `_GLIBCXX_MOVE`/std::move；② `is_heap`/`is_heap_until` 未实现 | 不改（不在本任务写范围），记矩阵文档 §2.2/§2.3 |

### 7.3 三端验证证据（本分支 `feat/cxx14-adaptor`，HEAD 见交付消息）

| 端 | 命令 | 结果 |
|---|---|---|
| 本机 g++ 15.2.0 | `bash scripts/gate-linux.sh --repo wt/adaptor --cxx g++ --out logs/adaptor/gate-local-final3 --jobs 4 --mode all --layout` | 自测 54 TU 0 编译/0 运行失败；负向（当时快照）84/84 PASS；**C++14 差分 4/4 PASS**；布局 PASS；两个适配器 TU 2292/1150 checks 全过、0 警告。门禁仅余 1 项 FAIL：23 警告 / 5 个 move 测试（platform 任务范围） |
| el6 g++ 4.4.7（bash 门禁） | 同上（`--mode self` / `--mode neg`，仓库 rsync 到 `/tmp/cxx14-work-adaptor`） | **self = PASS**（54/54、0 警告；适配器 TU 2292/1150 checks 0 failures）；**neg = PASS**（84/84） |
| el6 双编译器 `el6_ci.py` | `ssh el6 'cd /tmp/cxx14-work-adaptor && /usr/local/bin/python3.11 src/tools/el6_ci.py --repo . --cxx <cxx> --jobs 4'` | **g++ 4.4.7 = PASS**；**g++-9 9.1.1 = PASS**（均自测 54/54、0 警告、负向（当时快照）84/84、布局/port_audit 全过） |
| windows g++ 16.2.0 | `win-sync.sh` + `win-build.sh` | `errors 1 / warnings 17`，与 main 基线完全一致且均非适配器文件（`diamond_resource_test.cpp` 的 `sys/socket.h` + `functional_hash.hpp` LLP64 常量，platform 任务范围）；platform 修复后复跑 |
| cxx_tools | `cxx-ci` / `cxx-standardize --check` / `cxx-audit all`（配置 `config/`，main `4dd47ea`） | **cxx-ci PASS（ctest 57/57）**；standardize --check：本任务文件 2 processed / 2 changed / 0 failed（全局排版+tidy 报告，按 lead 指示不 apply；头文件按 main `e65f84b` 新范围不在 standardize 内）；audit：asan/ubsan/debug **BUILT ✓**、**asan-test PASS ✓**、ubsan-test 56/57（仅 `container_set_test:219`，platform 待修）、tidy OK（0 error/8066 report-only warns）、compat 219/cpd 145 全仓基线（**适配器头 0 compat 命中**）。详见矩阵文档 §3.6 |

probe 家族自验（lead 要求）：`probe_headers` 88/FAIL 5、`probe_include_order` 3919/FAIL 52、
`probe_modes`（clang++）220/FAIL 105，计数与 main 基线一致，**无一失败源自三个适配器头或本次
改动**（明细溯源：`deque.hpp:2338`、`vector.hpp:72/1743/1760`、`list.hpp:1084`）。

### 7.4 历史接口变化提示（对使用者的唯一影响）

`cxx14::priority_queue` 不再支持 `==` / `!=` / `<` / `>` / `<=` / `>=`（此前 task-29 误加）。
这与 `std::priority_queue`（C++98/11/14）一致；需要比较两个优先队列时请比较 `top()`、`size()`
或依次 `pop` 得到的序列。全仓 grep 无其它模块使用这 6 个运算符。
