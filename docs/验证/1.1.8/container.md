# container 模块 1.1.8 审查报告（标准属性 / 对齐 / TLS）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.8（标准属性 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`；对齐 `alignas`/`alignof`/`CXX14_ALIGNAS`/`CXX14_ALIGNOF*`/`aligned_storage`/`max_align_t`/over-aligned/`operator new`/allocator/节点/容器；TLS `thread_local`） |
| 模块 | container（公开头 17 个 + 支撑层 `include/cxx14/detail/container/` 13 个；**本轮库文件 0 改动**；仅新增 C++14 测试 TU 1 个、`NEG-STD: c++14` 负向 4 条、更新契约 2 份、新增本报告） |
| 任务 | `task-191`（1.1.8 审查线程池；原 owner worker-1 失败后由 lead 重派 w118b-1 接续完成） |
| 分支 / 基线提交 | `ver118/integration` @ `069fe61a`（起点；共享工作区 `/home/wpx/桌面/tmp/cxx14-111-base` 含 lead 与其它 worker 未提交改动；只读基线，未 commit / 未切分支 / 未 push） |
| 审查日期 | 2026-12-22 |
| 结论 | **P0 = 0**：三族（标准属性 / 对齐 / TLS）在 container 公开面与支撑层均无应修而未修项，库修复 0 行；**P1 = 0**；**P2 = 2**（①新增 C++14 正向证据 TU 11 TEST + 4 条 C++14 负向；②契约计数/边界/负向清单/§12 与本报告同步）；**B 类边界登记 7 项**：sequences §1.7 #130–#134（新增 5，B 18→23、总行 129→134）、associative §1.5 #40–#41（新增 2，B 1→3、总行 39→41）；C/D 行不变（sequences C7/D0、assoc C4/D4） |
| 测试 | 新增 `tests/cxx14/container/container_cxx14_align_attr_tls_test.cpp`（811 行 / 11 TEST / 46 `static_assert` / 82 处 `EXPECT_*/ASSERT_*` / 16 个 `// CONTRACT:` 标记）；新增负向 `neg_sequence_list_over_256_align.cpp`、`neg_sequence_forward_list_over_256_align.cpp`、`neg_sequence_vector_move_insert_over_256_align.cpp`、`neg_assoc_unordered_set_over_256_align.cpp`（均 `NEG-STD: c++14`）；`tests/cxx14/container/` 3→4 TU / 15→26 TEST；`tests/negative/container/` 42→46 条；`tests/unit/container/` 36 TU / 405 TEST 未改 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64 / Linux 7.0.0-31-generic）：新 TU 11/11 PASS；`tests/cxx14/container/` 4 TU 26/26 PASS（每编译器）；负向 46/46 PASS（两编译器）；独立 Ninja 构建 + `ctest`：cxx14 container 4/4 + unit container 36/36 = 40/40 PASS；i386（`-m32`）对齐 ABI 探针 16/32/64/128/256 全 OK（两编译器）；purity 16/16、contract refs 6/6、includes PASS、license bad=0、layer PASS、platform 10 项 FAIL 0；`git diff --check` rc=0；container 库头 `git diff` 为空 |
| 文件清单 | 新增 1 个 C++14 测试 TU + 4 条 C++14 负向 + 本报告；修改 `docs/test-contract/container-sequences.md`（+42/−4：§0 计数、§1.7 #130–#134、§3 #16–#18、§12）、`docs/test-contract/container-associative.md`（+45/−7：§0 计数、§1.5 #40–#41、§3 #12、§12）；**未改** `include/cxx14/container/**`、`include/cxx14/detail/container/**`、`detail/platform/**`、既有测试/负向、`tests/cxx14/README.md`、`container-adaptors.md`（仍不存在）、根文档、CMake、tools、version |
| 独立构建/验证目录 | `/tmp/cxx14-118b-1/`（`gt/` 自建两编译器 `libgtest.a`/`libgtest_main.a`；`bin/` 4 个 cxx14 TU 的 `.o` 与可执行；`abi32.cpp` i386 探针；`probe_noreturn_diag.cpp`；`build/` 独立 CMake/Ninja 构建目录；未使用共享 `build-1.1.6*`，未并发全量构建） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 结构性 N/A：公开头 17 个 + `detail/container/` 13 个中 0 处 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`/`CXX14_NORETURN`/`alignas`/`alignof`/`CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`thread_local`/`__thread`；`at()` 越界抛 `std::out_of_range` 实测符合、`noexcept` 规格与 `::std` 一致；over-aligned 元素（≤256 对齐）地址对齐实测全 OK（x86-64 与 i386）；无 TLS 公开 API 缺口；修复 0 行 |
| **P1 / P1-B** | **0** | 无 C++98 可近似未做项；三族不适用/边界均登记为 B（#130–#134、#40–#41），不新增/不伪造公开属性、TLS 或对齐设施 |
| **P2** | **2** | ①新增 C++14 正/负向证据（1 TU / 11 TEST + 4 负向）；②契约计数、B 边界行、负向清单、§12 与本报告同步（`docs/test-contract/container-{sequences,associative}.md`、`docs/验证/1.1.8/container.md`，本任务写域内） |
| **B 类边界** | 7 项新增（sequences 5 + assoc 2） | #130 `list`/`forward_list` >256 对齐；#131 `vector` tag 移动插入富余容量路径 >256 对齐；#132 over-aligned 元素对齐与容器对象自然对齐；#133 标准属性零消费点；#134 TLS 无公开 API/无内部载体；#40 `unordered_*` >256 对齐；#41 关联/适配器 over-aligned 元素对齐与对象自然对齐 |
| **C 类（明确不提供）** | 不变 | sequences C7 / assoc C4；本轮无新增 C 项 |
| **D 类（内部/名义）** | 不变 | sequences D0 / assoc D4；本轮无新增 D 项 |

- **P0 = 0 判定依据**（范围 §5）：① 标准属性：容器公开面唯一可观察的“不返回”语义是 `at()` 越界抛异常；其失败路径调用的 `detail::error::__throw_out_of_range[_fmt]` 已在 error 模块标 `CXX14_NORETURN`（C++14→`[[noreturn]]`），容器侧只 `using` 转发，不新增公开属性声明；标准 [container.requirements] 对容器公开接口无 `[[deprecated]]`/`[[carries_dependency]]` 强制消费点，容器亦无此类声明点；`-Werror -Wall -Wextra -pedantic-errors` 严格档全 TU 零告警。② 对齐：C++17 前无对齐 `operator new`，本库 `detail/container/allocator.hpp` 已对 `alignof(T) > alignof(long double)` 走 `__aligned_alloc` 手工对齐路径（`allocator.hpp:98-126,206-225`）；`vector`/`deque`/`list`/`forward_list`/`array`/有序/无序/适配器在 16/32/64/128/256 五档与 `sizeof > 512` 大元素下元素地址实测全部按 `alignof(T)` 对齐；容器对象只取指针自然对齐且与 `::std` 同名容器一致；`array` 布局/对齐与 `::std::array` 一致。唯一缺口是 `aligned_storage` 1..256 对齐桶上限（`type-traits` #43 / `move` #33 既有 B 边界），容器入口处按 B 登记并负向锁定。③ TLS：C++14 [container.requirements] 无 TLS 接口，公开头 0 处 `thread_local`/`__thread` 载体，无缺口可补；用户侧 `thread_local` 容器双线程实测按线程独立。
- **1.1.7 不回退**：`include/cxx14/detail/container/hashtable_policy.hpp` 的 `!CXX14_DETAIL_IS_FINAL(_Tp) && is_empty<_Tp>` EBO 修复未动（container 库头 `git diff` 为空）；`container_cxx14_final_test` 6/6 PASS（两编译器）；tree/序列 final 分配器 5 条负向 PASS；1.1.6 语义未见变化（既有 `constexpr` 5/5、`noexcept` 4/4 PASS）。
- **未改 `tests/cxx14/README.md`**：该 README 不含按模块的 TU/TEST 计数，新增 TU 由 tests/CMakeLists.txt GLOB 自动注册，无需改（不在本任务写域）。

## 1. 范围、口径与基线

- **依据**：`接口属性审查范围.md` §5（1.1.8 标准属性/对齐/TLS 专章）；`docs/1.1.8计划书.md`；`docs/铁面测试规范.md`；`tests/cxx14/README.md`；`docs/test-contract/container-sequences.md`、`container-associative.md`；`docs/验证/1.1.7/container.md`、`docs/验证/1.1.6/container.md`。
- **写域**：`include/cxx14/container/**`、`include/cxx14/detail/container/**`、`tests/cxx14/container/**`、`tests/unit/container/**`、`tests/negative/container/**`、`docs/test-contract/container-{sequences,associative,adaptors}.md`、`docs/验证/1.1.8/container.md`。本轮实际改动只落在 `tests/cxx14/container/`、`tests/negative/container/`、两份契约、本报告。
- **口径**：**P0** = 标准属性误用或伪消费、对齐错误/over-aligned 假承诺、TLS 语义错误/未登记缺口、破坏 C++98/严格档兼容；**P1** = C++98 可近似但本轮未做；**B** = 标准/编译器/平台/实现继承边界或本模块无适用项（不写成 A、不伪造）；**P2** = 测试/契约/文档；**C/D** = 明确不提供/内部名义项。
- **环境**：Ubuntu 26.04.1 LTS x86_64（`Linux 7.0.0-31-generic`）；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`；`Ubuntu clang version 22.1.2 (1ubuntu1)`（默认 libstdc++ 15）；`cmake 4.2.3`、`ninja 1.13.2`；严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`（C++14 TU）/ `-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors`（unit TU）。GCC 6.4 仅作仓库内源码参照（`third_party/gcc-6.4/`），未实机编译；MSVC/三机不在本轮 worker 范围，1.1.8 尚未发布，未做三机严格验证。
- **参考基线**：
  - **GCC 6.4**：`bits/stl_list.h:112` `__gnu_cxx::__aligned_membuf<_Tp> _M_storage;`；`bits/stl_tree.h:153` `__aligned_membuf<_Val> _M_storage;`；`bits/forward_list.h:103` `__aligned_buffer<_Tp>`；`bits/hashtable_policy.h:246/1387` `__aligned_buffer`；`include/c++/6/type_traits:2031-2052` `aligned_storage` 经 `__attribute__((__aligned__(_Align)))` 支持任意对齐；`ext/new_allocator.h` 无 over-aligned 手工对齐分支（C++17 前无对齐 `operator new`）。
  - **宿主 libstdc++ 15**：同名容器布局/对齐（`vector`/`deque`/`list`/`forward_list`/`set`/`map`/`unordered_*`/适配器对齐 = 8 == 指针）；`at()` 非 `noexcept`。
  - **T0（只读引用）**：`include/cxx14/detail/platform/compiler/attributes.hpp` 由 lead/T0 维护；C++14 `-E -dM` 实测 `CXX14_ALIGNAS(n)→alignas(n)`、`CXX14_ALIGNOF(T)`/`CXX14_ALIGNOF_DIRECT(T)→alignof(T)`、`CXX14_NORETURN→[[noreturn]]`、`CXX14_ALIGNED_TYPE(T,n)→T __attribute__((aligned(n)))`；C++98 则 `__attribute__((aligned(n)))`/`__alignof__(T)`/`__attribute__((noreturn))`（§2.1 探针 5）。container 公开头与 `detail/container/**` **0 处**直接使用 `CXX14_ALIGN*`/`CXX14_NORETURN`（`CXX14_ALIGNOF` 仅经 `allocator.hpp:103,206,209,219,233,234` 间接消费，属 memory 写域、未改）。
  - **前序基线事实**（未改，摘录）：公开头 17 个 + `detail/container/` 13 个；1.1.7 后 `tests/cxx14/container/` 3 TU / 15 TEST（constexpr 5 + final 6 + noexcept 4）；`tests/unit/container/` 36 TU / 405 TEST；`tests/negative/container/` 42 条；`docs/test-contract/` 无 `container-adaptors.md`（适配器契约在 `container-associative.md` §1.3）。

## 2. 审计：标准属性 / 对齐 / TLS

### 2.1 方法与原始证据（全部本机真实执行）

1. **仓库/库头状态**：`git branch --show-current` → `ver118/integration`；`git rev-parse --short HEAD` → `069fe61a`；`git diff --stat -- include/cxx14/container include/cxx14/detail/container` → **空**（container 库头 0 改动）；`git status --short` 中本模块改动仅 2 份契约（M）+ 1 TU + 4 负向（??）。
2. **标准属性 grep（公开头 17 + `detail/container/` 13）**：
   ```
   grep -rnE "\[\[noreturn\]\]|\[\[deprecated\]\]|\[\[carries_dependency\]\]|CXX14_NORETURN|CXX14_DEPRECATED|__attribute__\(\(noreturn|__attribute__\(\(deprecated" include/cxx14/container/ include/cxx14/detail/container/
   → (no match)
   ```
   即公开面 **0 消费点/0 声明点**；`deprecated` 仅出现在 `vector.hpp:2547/2589`、`deque.hpp:103/788` 注释（编译器告警说明），非属性声明。
3. **T0 属性实现核对（只读，模块外）**：`include/cxx14/detail/error/throw_helpers.hpp:45-76` 的 8 个 `__throw_*` 助手全部标 `CXX14_NORETURN`（C++14 展开 `[[noreturn]]`）；`detail/container/throw_helpers.hpp:48,57-64` 只 `#include` 并 `using ::cxx14::detail::error::__throw_out_of_range` 等转发，容器侧不重复声明属性。`at()` 调用点：`array.hpp:268-284`（`array::at: __n >= _Nm`）、`vector.hpp:1955-1960`（`_M_range_check` → `vector range check`，`at` 1974/1992 及 C++98 分支 3314/3318）、`deque.hpp:719-724`（`deque::_M_range_check: index out of range`）、`map.hpp:521-539`（`map::at`）、`unordered_map.hpp:926-942`（`unordered_map::at`）。
4. **`[[noreturn]]` 诊断探针**（`/tmp/cxx14-118b-1/probe_noreturn_diag.cpp`：`CXX14_NORETURN void bad_noreturn() { return; }`）：g++ 严格档 `error: function declared ‘noreturn’ has a ‘return’ statement [-Werror]` + `error: ‘noreturn’ function does return [-Werror]`；clang++ `error: function 'bad_noreturn' declared 'noreturn' should not return [-Werror,-Winvalid-noreturn]`（2/2 rc=1）→ 属性诊断生效；container 公开头无此类声明点，不存在“误标 noreturn”。
5. **T0 宏 `-E -dM` 探针**（`printf '#include <cxx14/detail/platform/compiler/attributes.hpp>\n' | {g++,clang++} -std=c++{14,98} -Iinclude -E -dM -x c++ -`）：C++14 `CXX14_ALIGNAS(n) alignas(n)`、`CXX14_ALIGNOF(T) alignof(T)`、`CXX14_ALIGNOF_DIRECT(T) alignof(T)`、`CXX14_NORETURN [[noreturn]]`；C++98 `__attribute__((aligned(n)))`、`__alignof__(T)`、`__attribute__((noreturn))`。container 模块不直接消费这些宏（只读引用）。
6. **对齐 grep（公开头 + 支撑层）**：
   ```
   grep -rnE "alignas\(|alignof\(|CXX14_ALIGNAS|CXX14_ALIGNOF|ALIGNED_TYPE|aligned_storage|alignment_of|aligned_buffer" include/cxx14/container/ include/cxx14/detail/container/
   ```
   命中：`vector.hpp:4500`（`move_detail::aligned_buffer<_Tp> __buf;`，tag 移动插入富余容量临时槽）；`list.hpp:331-335`、`forward_list.hpp:281-283`（`typedef ... aligned_storage<sizeof(_Tp), alignment_of<_Tp>::value>::type _Storage;`）；`detail/container/hashtable_policy.hpp:55,232,924`（include 平台 `aligned_buffer.hpp`；`_M_storage` 为 `aligned_buffer<_Value>`/`aligned_buffer<_Tp>`）；`tree.hpp:499`（注释：直接内嵌 `_Val` 成员，节点内存由分配器对齐）；`allocator.hpp:98-103,206-234`（`__aligned_default_align()=CXX14_ALIGNOF(long double)`、over-aligned 走 `__aligned_alloc`/`__aligned_free`、`max_size` 扣减 `align+sizeof(void*)`）。**公开容器头无 `alignas`/`alignof` 直接声明**；`aligned_storage`/`alignment_of`/`aligned_buffer` 均归 `type-traits`/`detail/platform` 维护。
7. **TLS grep**：
   ```
   grep -rnE "thread_local|__thread|TLS|tls_" include/cxx14/container/ include/cxx14/detail/container/
   → (no match)
   ```
   公开面与支撑层 **0 载体**；全仓 `include/cxx14` 亦仅 `concurrency/thread.hpp` 注释出现 `thread_local`（模块外）。
8. **over-aligned 对齐矩阵（C++14 严格档，两编译器）**：
   - 新 TU `container_cxx14_align_attr_tls_test.cpp` 11 TEST 对 16/32/64/128/256 五档逐容器实测元素地址 `% alignof(T) == 0`：`vector`（push_back/insert/emplace/resize/erase/shrink_to_fit/拷贝/tag 移动赋值）、`deque`（push_back/push_front/emplace/insert/resize/erase/shrink_to_fit/拷贝/tag 移动）、`list`（push/emplace/sort/splice/erase/拷贝/tag 移动）、`forward_list`（push/emplace/insert_after/sort/erase_after/拷贝/tag 移动）、`array`（对齐/大小与 `::std::array` 对拍、`at`）、`set`/`multiset`/`map`（键与 mapped）、`multimap`、`unordered_set`/`unordered_multiset`/`unordered_map`（键与 mapped）/`unordered_multimap`（含 `rehash`/`reserve`）、`stack`/`queue`/`priority_queue`（`top`/`front`/`back`）；另加 `LargeOverAligned<64>`/`<256>`（`sizeof` 576 / 2304 > 512，deque 单节点 1 元素）在 vector/deque/list/map/unordered_set/priority_queue 实测对齐；容器对象对齐 `alignof(container)==alignof(void*)==alignof(::std 同名容器)` 由 `static_assert` 锁定。
   - 对照探针（scratch，既有）：`/tmp/cxx14-118b-1/ops` 中 `vector/deque/array` A512 地址 `mod 512 == 0`；`set/map` A512 可编译插入；`list/forward_list/unordered_*` A512 编译失败（§2.2、§5）。
9. **i386 ABI 探针**（`/tmp/cxx14-118b-1/abi32.cpp`，`g++/clang++ -m32 -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude`）：
   ```
   g++   : ptr=4 alignof(long double)=4 alignof(double)=4 alignof(long long)=4 alignof(std::max_align_t)=16
           alignof(vector<int>)=4 deque=4 list=4 set=4 map=4 unordered_set=4 pq=4 array<A64,1>=64
           i386 align 16/32/64/128/256: OK (rc=0)
   clang++: ptr=4 alignof(long double)=4 ... alignof(std::max_align_t)=8
           alignof(vector<int>)=4 ... array<A64,1>=64
           i386 align 16/32/64/128/256: OK (rc=0)
   ```
   即 i386 上 `__aligned_default_align()=alignof(long double)=4`，`alignas(16..256)` 元素经手工对齐路径在 array/vector/deque/list/set/unordered_set/priority_queue 全部对齐；容器对象对齐 = 4 = 指针；`std::max_align_t` 的 16/8 差异属宿主库定义（不影响容器元素对齐；容器不消费 `max_align_t`）。
10. **负向边界实测（4 条 C++14）**：`neg_sequence_list_over_256_align.cpp`（`NEG-LINE: 31`）、`neg_sequence_forward_list_over_256_align.cpp`（`:30`）、`neg_sequence_vector_move_insert_over_256_align.cpp`（`:35`）、`neg_assoc_unordered_set_over_256_align.cpp`（`:38`）。两编译器代表诊断：g++ `invalid use of incomplete type ‘struct cxx14::detail::aligned_storage_impl<512, 512>’` / `no type named ‘type’ in ‘struct cxx14::aligned_storage<512, 512>’`；clang++ `implicit instantiation of undefined template 'cxx14::detail::aligned_storage_impl<512, 512>'`。`NEG-EXPECT: incomplete type|no type named .type.|implicit instantiation of undefined template|undefined template` 命中，46/46 PASS。
11. **回归**：container 库头 0 改动；`tests/cxx14/container/` 4 TU（26 TEST）两编译器严格档全 PASS（§7）；unit container 36 目标 ctest 36/36 PASS；既有 42 条负向 + 新增 4 条 = 46/46 PASS。

### 2.2 逐项结论

- **标准属性（#133）**：公开头 0 消费点；`at()` 的越界动作由 error 模块 `CXX14_NORETURN` 助手承担（容器侧 `using` 转发，不改 error 模块）；实测 `vector/deque/array/map/unordered_map` 的 const/非 const `at` 越界均抛 `std::out_of_range`、有效下标返回/可写，`noexcept(at)==false` 与 `::std` 一致；`-Werror` 严格档完整调用公开面无告警。不新增 `[[deprecated]]`/`[[noreturn]]`/`[[carries_dependency]]` 声明，不伪造消费点（T0 `attributes.hpp` 的映射在平台层供其它模块使用，container 不直接引用）。**B 登记**：#133。
- **对齐（#130/#131/#132/#40/#41）**：`alignof(T) ≤ alignof(long double)` 走 `::operator new`/`malloc` 自然对齐；`alignof(T) > alignof(long double)` 走 `allocator.hpp` 手工对齐分配（分配时多取 `align + sizeof(void*)`，返回地址前存原始指针以释放；`max_size` 扣减该开销防回绕；`PTRDIFF_MAX` 上界检查防溢出）。实测 16/32/64/128/256 档 + 大 `sizeof` 元素在全部容器/适配器入口保持元素对齐；`deque` 的 512 字节节点容量在 `sizeof > 512` 时退化为 1 元素仍对齐；有序 `tree` 节点直接内嵌 `_Val`（`tree.hpp:499`）→ 任意 over-aligned 键/值可用；`array` 对齐/大小 = 元素对齐/大小（与 `::std::array` 相等）。**边界**：`aligned_storage` 只提供 1..256 对齐桶（`type_traits.hpp:5559` 主模板未定义；`type-traits` #43 / `move` #33 已登记）→ ① `list`/`forward_list` 节点存储（`list.hpp:334-335`、`forward_list.hpp:282-283`）与 ② `unordered_*` 节点 `aligned_buffer`（`hashtable_policy.hpp:232/924`）在 `alignof > 256` 时硬错误；③ `vector` 的 `insert(pos, tag)` 在容量富余时经 `_M_insert_aux_arg_spare` 的 `aligned_buffer<_Tp>`（`vector.hpp:4500`）临时槽，`alignof > 256` 硬错误，而无富余容量时走重分配路径可工作。三者均与 `type-traits` #43 / `move` #33 同一桶上限，非 GCC 6.4 基线（GCC 6.4 `aligned_storage`/`__aligned_buffer` 无上限），按 B 登记、负向锁定（#130/#131/#40）；≤256 对齐为完整正向承诺（#132/#41）。容器对象对齐 = 指针自然对齐、不因元素类型变 over-aligned（`alignof(container)==alignof(void*)==alignof(::std 同名容器)`；`stack/queue` 继承底层 deque、`priority_queue` 继承 vector）；`max_align_t` 仅由分配器自然对齐路径间接受益（≤基础对齐时），容器不直接消费。
- **TLS（#134）**：公开头 0 处 `thread_local`/`__thread`，支撑层 0 载体；[container.requirements] 无 TLS 接口 → 无公开 API 缺口，不新增公开 TLS API。用户侧 `thread_local cxx14::vector<int>` / `map<int,int>` / `array<int,3>` 双线程实测：每线程实例独立（vec 大小/和、map 键值、array 和各自正确），主线程哨兵值（vec={7,11}、map={1:100}）不被工作线程清空/污染，工作线程键（10/30）不出现在主线程；`thread_local` 的懒构造/线程退出析构由语言保证。C++98 无 `thread_local` 语言关键字 → 该档不可用（B，C++14 模式才有该语义面）。
- **废弃/依赖属性**：公开头 0 处 `[[deprecated]]`/`[[carries_dependency]]`；不伪造。
- **负向边界**：4 条 `NEG-STD: c++14` 负向锁定 >256 对齐桶；`NEG-LINE` 定位到容器声明/插入行。

## 3. P0 判定与修复

- **P0 = 0，库修复 0 行**：三族在 container 公开面与支撑层均无应修而未修项。
- **为何不是 P0**：
  1. 标准属性：无错误标注/伪消费；`at()` 的可观察契约（抛 `std::out_of_range`）与 `noexcept` 规格实测符合，`[[noreturn]]` 只存在于模块外 error 助手（`throw_helpers.hpp:45-76`）且经 `using` 正常转发；严格档零告警。
  2. 对齐：`CXX14_ALIGNOF` 只在 `allocator.hpp` 的 over-aligned 判定/分配/释放/`max_size` 处使用（memory 写域、未改），逻辑经 16..256 五档 + 大 `sizeof` 元素 + i386 实测正确；`vector`/`deque`/`list`/`forward_list`/`array`/有序/无序/适配器均保持元素对齐；`tree` 直接成员、`list`/`forward_list`/`hashtable` 经 `aligned_storage` 的对齐语义在 ≤256 档正确。>256 对齐是 `aligned_storage` 桶上限导致的编译期拒绝（不会静默降级/错对齐），且已由 `type-traits` #43 / `move` #33 登记为 B；容器按 B 登记并负向锁定，不冒充 A。
  3. TLS：无公开 API 缺口、无内部载体，用户侧 `thread_local` 容器按线程独立；不新增公开 TLS API。
- **1.1.7 不回退**：`hashtable_policy.hpp` 的 final EBO 修复未改（容器头 `git diff` 为空）；`tests/cxx14/container/container_cxx14_final_test.cpp` 6/6 PASS（两编译器）；tree/序列 final 分配器 5 条负向 PASS；`container-sequences.md` §1.7 #126–#129、`container-associative.md` §3 #11 保留。

## 4. 测试变更

- **新增正向 TU**：`tests/cxx14/container/container_cxx14_align_attr_tls_test.cpp`（811 行，1 TU / 11 TEST / 46 `static_assert` / 82 处 `EXPECT_*/ASSERT_*` / 16 个 `// CONTRACT:` 标记；仅 include `<cxx14/container/container.hpp>`、gtest、标准头；无条件编译/平台宏/detail 引用）：
  1. `VectorKeepsOverAlignedElementAlignment`
  2. `DequeKeepsOverAlignedElementAlignment`
  3. `NodeSequenceContainersKeepOverAlignedElementAlignment`（list + forward_list）
  4. `ArrayKeepsOverAlignedElementAlignmentAndLayout`
  5. `OrderedAssociativeContainersKeepOverAlignedElementAlignment`（set/multiset/map/multimap）
  6. `UnorderedContainersKeepOverAlignedElementAlignment`（4 类 + rehash/reserve）
  7. `AdaptorsKeepOverAlignedElementAlignment`（stack/queue/priority_queue）
  8. `LargeOverAlignedElementsKeepAlignment`（`LargeOverAligned<64>/<256>`，`sizeof > 512`）
  9. `ContainerObjectAlignmentIsNatural`（对齐与 `::std` 对拍）
  10. `AtOutOfRangeThrowsAndPublicSurfaceIsAttributeClean`（`at` 越界抛 `std::out_of_range`、`noexcept` 规格对拍）
  11. `UserThreadLocalContainersArePerThread`（双线程 TLS 独立性）
  - helper 为无条件断言函数（`expect_aligned` 与 `check_*` 模板，所有机器执行同一断言集）；前 9 个 TEST 对 16/32/64/128/256 各执行一轮；`// CONTRACT:` 指向 `container-sequences:132/133/134`、`container-associative:41`。
- **新增负向 4 条**（`tests/negative/container/`，均含 SPDX 头、1.1.8 B 类边界说明、`// NEG-STD: c++14`、`// NEG-EXPECT: incomplete type|no type named .type.|implicit instantiation of undefined template|undefined template`、`// NEG-LINE`）：
  - `neg_sequence_list_over_256_align.cpp`（34 行，`NEG-LINE: 31`）
  - `neg_sequence_forward_list_over_256_align.cpp`（33 行，`:30`）
  - `neg_sequence_vector_move_insert_over_256_align.cpp`（37 行，`:35`；`reserve(4)` 后 `insert(begin, cxx14::move(x))`）
  - `neg_assoc_unordered_set_over_256_align.cpp`（41 行，`:38`）
- **既有测试**：`tests/cxx14/container/` 既有 3 TU 未改（5+6+4 TEST 全 PASS）；`tests/unit/container/` 36 TU 未改（36 目标 PASS）；旧 42 条负向未改（全 PASS）。
- **契约更新**（两文件，均在写域内）：
  - `docs/test-contract/container-sequences.md`（+42/−4）：§0 测试目录与完成状态、A/B/C/D 计数（A104/B23/C7/D0=134，cxx14 4 TU/26 TEST，负向 46）；§1.7 新增 #130–#134；§3 新增 #16–#18（`NEG-STD: c++14`）并把运行结果改为 46 项 / 序列半区 18 条；新增 §12 1.1.8 补记。
  - `docs/test-contract/container-associative.md`（+45/−7）：§0 计数（A30/B3/C4/D4=41，cxx14 4 TU/26 TEST，负向 46）；新增 §1.5 B 类边界登记（#40–#41；表头位于含“非标准语义承诺”的小节，按 boundary 行计）；§3 标题改为 12 条 / 全模块 46 条，新增 #12；新增 §12 1.1.8 补记。
  - `container-adaptors.md` 仍不存在（1.1.7 同；适配器归 `container-associative.md` §1.3），未创建。
- **未改**：库头（`include/cxx14/container/**`、`detail/container/**`、`detail/error/**`、`detail/platform/**`）、`tests/unit/container/**`、`tests/cxx14/README.md`、`tests/CMakeLists.txt`、tools、version、根文档。

## 5. B 类边界登记（P1/B；本轮不修、负向/正向锁定）

- **#130 `list`/`forward_list` + `alignof > 256` over-aligned 元素**：节点元素存于 `aligned_storage<sizeof(_Tp), alignof(_Tp)>` → 1..256 桶上限 → `alignas(512)` 硬错误；非 GCC 6.4 基线（GCC 6.4 `__aligned_membuf`/`__aligned_buffer` 无上限），与 `type-traits` #43 / `move` #33 同源。负向 2 条（`NEG-STD: c++14`）。
- **#131 `vector` tag 移动插入容量富余路径 + `alignof > 256`**：`_M_insert_aux_arg_spare` 的 `aligned_buffer<_Tp>` 临时槽（`vector.hpp:4482/4500`）触发同桶边界；无富余容量时走重分配路径正常（该实现细节不承诺）。负向 1 条。
- **#132 over-aligned 元素对齐（16/32/64/128/256）与容器对象自然对齐**：由 `allocator.hpp` 手工对齐路径保证（C++17 前无对齐 `operator new`，与 GCC 6.4 `new_allocator` 设计一致）；容器对象对齐 == 指针 == `::std` 同名容器；`array` 布局/对齐 == `::std::array`。正向 9 TEST + i386 探针。
- **#133 标准属性零消费点**：0 处 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`；`at()` 越界经 error 模块 `CXX14_NORETURN` 助手；`-Werror` 严格档零告警。正向 `AtOutOfRangeThrowsAndPublicSurfaceIsAttributeClean`。
- **#134 TLS**：无公开 TLS API、无内部载体；用户侧 `thread_local` 容器按线程独立；C++98 无 `thread_local`。正向 `UserThreadLocalContainersArePerThread`。
- **#40 `unordered_*` + `alignof > 256`**：`aligned_buffer<_Value>`（`hashtable_policy.hpp:232/924`）桶上限硬错误；有序 `tree` 直接成员不受限（正向覆盖到 256）。负向 1 条。
- **#41 关联/适配器 over-aligned 元素对齐与对象自然对齐**：有序/无序节点与适配器底层容器按元素对齐；对象对齐自然；属性/TLS 口径同 sequences #133/#134。正向 5 TEST。
- **C 类**：无新增（sequences C7 / assoc C4 不变）；**D 类**：无新增（sequences D0 / assoc D4 不变）。
- **未发现需修的 P1/B**：无 C++98 可近似未做项；无伪造的可选设施；`max_align_t`/aligned-new 属 C++17/平台层，不在容器模块承诺范围。

## 6. P1/P2 与文档交接

- **P1 = 0**。**P2 = 2**：①正向 TU + 4 负向；②契约计数/边界/负向清单/§12 + 本报告。
- **文档一致性**：`docs/test-contract/container-sequences.md` §0「A/B/C/D 计数」= A104/B23/C7/D0（134 行）、§0 测试目录 = cxx14 4 TU/26 TEST、负向 46 条；`container-associative.md` §0 = A30/B3/C4/D4（41 行）、4 TU/26 TEST、46 条；§3 标题与结果与 `run_negative_tests.py --module container` 实测 46 项一致；`contract refs` 实测 A/B 接口行 146 条、B 边界行 14 条、标记 304 个（32 文件）与两契约计数自洽。
- **未改的共享/他模块文档**：`tests/cxx14/README.md`（无模块计数；新增 TU 由 GLOB 自动注册）、`tests/README.md`、`README.md`、`docs/1.1.8计划书.md`、`docs/API分析/**`、`docs/接口属性审查范围.md`（根文档/lead 范围）。
- **给 lead 的交接**：本模块无跨模块阻塞；`type-traits` #43 / `move` #33 已登记同一 `aligned_storage` 桶边界，容器侧新增 B 行与其一致；`allocator.hpp`（memory 写域）的 over-aligned 手工对齐路径经容器 16..256 实测正确，无需 memory 模块改动；`detail/platform/support/aligned_buffer.hpp` 未改。

## 7. 验证命令与结果（真实执行）

- **环境**：`Ubuntu 26.04.1 LTS` x86_64；`g++ 15.2.0`；`clang++ 22.1.2`（libstdc++ 15）；`cmake 4.2.3`、`ninja 1.13.2`。独立目录 `/tmp/cxx14-118b-1/`（gtest 自建于 `gt/`；未触碰共享 `build-1.1.6*`）。
- **新 TU 正向（g++ / clang++ 严格档，0 告警）**：
  ```
  g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude \
      -Ithird_party/googletest/include -Ithird_party/googletest \
      -c tests/cxx14/container/container_cxx14_align_attr_tls_test.cpp -o /tmp/cxx14-118b-1/bin/container_cxx14_align_attr_tls_test.g++.o
  g++ -std=c++14 -O2 -pthread /tmp/cxx14-118b-1/bin/container_cxx14_align_attr_tls_test.g++.o \
      /tmp/cxx14-118b-1/gt/libgtest_main.g++.a /tmp/cxx14-118b-1/gt/libgtest.g++.a \
      -o /tmp/cxx14-118b-1/bin/container_cxx14_align_attr_tls_test.g++
  → [  PASSED  ] 11 tests.（clang++ 同构同样 11/11 PASS）
  ```
- **`tests/cxx14/container/` 全量（4 TU / 26 TEST，两编译器）**：`container_cxx14_constexpr_test` 5/5、`container_cxx14_final_test` 6/6、`container_noexcept_cxx14_a_review_test` 4/4、`container_cxx14_align_attr_tls_test` 11/11 → 每编译器 4/4 目标、26/26 TEST PASS（`[  PASSED  ]`，exit 0）。
- **负向门禁**：
  - `python3 tools/run_negative_tests.py --repo . --module container --cxx g++ --jobs 4` → `小结：46 项，FAIL 0 项`（exit 0；新增 4 条 PASS、旧 42 条无回归）。
  - 同上 `--cxx clang++` → `小结：46 项，FAIL 0 项`（exit 0）。
- **契约门禁**：`python3 tools/check_contract_refs.py --repo . --module container` → `契约文件：2 个；A/B 接口契约行：146 条；B 边界行：14 条；契约标记：304 个（32 个文件）`；6 项全 PASS（`小结：6 项，FAIL 0 项`，exit 0）。
- **纯净度门禁**：`python3 tools/test_purity.py --repo . --module container --gate` → `16 项，FAIL 0 项`（R1..R16 违规均 0；扫描 gtest TU 55 / 负向 46 / 辅助 0 / helper 头 9；其中 C++14 标准模式目录 4 个；exit 0）。
- **其它仓库门禁**：`check_test_includes.py --repo .` → `检查 1330 条 cxx14 include，允许 21 个头；PASS（0 条细粒度/detail include）`；`check_license_headers.py --repo .` → `total=1040 derived=68 self=972 bad=0`；`layer_guard.py --repo . --gate` → `PASS（头文件 161，违规 0，悬空 0）`；`platform_guard.py --repo . --gate` → `10 项，FAIL 0 项`（仅既有警告级提示）；`git diff --check -- docs/test-contract/container-sequences.md docs/test-contract/container-associative.md` → rc=0（新增文件同样无行尾空白问题）。
- **独立 CMake/Ninja 构建 + ctest**：
  ```
  cmake -S . -B /tmp/cxx14-118b-1/build -G Ninja -DCXX14_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Release
  → cxx14 tests：单元 273 个 TU，集成 17 个 TU，回归 41 个 TU，C++14 标准模式 103 个 TU
  ninja cxx14_test_cxx14_container_container_cxx14_align_attr_tls_test \
        cxx14_test_cxx14_container_container_cxx14_constexpr_test \
        cxx14_test_cxx14_container_container_cxx14_final_test \
        cxx14_test_cxx14_container_container_noexcept_cxx14_a_review_test   → 14/14 步成功
  ctest -R "cxx14_test_cxx14_container" --output-on-failure
  → 100% tests passed, 0 tests failed out of 4（标签 cxx14_module_container / cxx14_public / cxx14_std14）
  ninja cxx14_test_unit_container_*（36 个目标）→ 72/72 步成功
  ctest -R "^cxx14_test_unit_container_" --output-on-failure
  → 100% tests passed, 0 tests failed out of 36（标签 cxx14_module_container / cxx14_public）
  ```
  → 本模块 ctest 合计 **40/40 PASS**（cxx14 4 + unit 36）。
- **i386 ABI 探针**：见 §2.1 第 9 项（`g++/clang++ -m32` 均 rc=0；16/32/64/128/256 对齐 OK）。
- **标准属性探针**：T0 `-E -dM` 映射（§2.1 第 5 项）；`probe_noreturn_diag.cpp` 两编译器 rc=1 命中 `-Werror` noreturn 诊断（第 4 项）。
- **库头零改动**：`git diff --stat -- include/cxx14/container include/cxx14/detail/container` 为空；`git status --short` 中本任务仅 2 份契约（M）、1 新 TU、4 新负向、本报告（??）。

## 8. 跨模块风险与遗留

1. **`aligned_storage` 1..256 桶上限（type-traits/move 边界）**：容器 >256 对齐的硬错误根因在 `include/cxx14/type_traits/type_traits.hpp:5559` 的 `aligned_storage_impl`（未定义主模板，1..256 特化）与 `detail/platform/support/aligned_buffer.hpp:36`；属 `type-traits` #43 / `move` #33 已登记边界，本轮不改（不在写域）；若未来扩桶（type-traits/move 升级），需同步删改容器 4 条负向、sequences #130–#131、assoc #40 与 §12 对应文字。
2. **`vector` 的容量相关边界**：>256 对齐元素在**无富余容量**时 `insert(pos, cxx14::move(x))` 走重分配路径可编译运行，有富余容量时失败；该“随容量状态而异”的形态已在 #131 明写、不承诺无容量路径；若未来 `vector` 改为支持 >256（例如替换临时槽存储），需同步更新 #131 与负向 `neg_sequence_vector_move_insert_over_256_align.cpp`。
3. **`allocator.hpp` 属 memory 写域**：本轮未改；其 over-aligned 手工对齐路径（`__aligned_default_align`/`__aligned_alloc`/`__aligned_free`/`max_size` 扣减/`PTRDIFF_MAX` 上界）经容器 16..256 实测与 i386 探针正确；若 memory 模块后续改动该路径，容器对齐测试（#132/#41）与负向 #130/#131/#40 是回归哨兵。
4. **标准属性为“零消费点”结构**：`[[noreturn]]` 仅经 error 模块助手传递；若未来容器公开 API 新增 `[[deprecated]]`/`[[noreturn]]`，新 TU 的 `-Werror` 严格档 + `AtOutOfRangeThrowsAndPublicSurfaceIsAttributeClean` 是哨兵，但不会自动证明“不伪造”，仍需 review。
5. **C++98 档**：无 `alignas`/`alignof`/`thread_local` 关键字（B 类）；新 TU 仅注册于 C++14 模式（`tests/cxx14/`）；C++98 容器语义未变（unit 36 目标 ctest 36/36 PASS 佐证）。
6. **三机/编译器矩阵未实测**：MSVC（`CXX14_ALIGNAS` 走 `__declspec(align(n))` 分支）与 macOS AppleClang、CentOS6 GCC 4.4/Clang 3.4 未实机；本轮仅本机 g++ 15.2 / clang++ 22.1；`alignof(container)==alignof(void*)` 断言基于 libstdc++ 布局，理论上对 libc++/MSVC 同名容器亦成立（均为指针/指针+size 布局），但未实机验证，发布前三机 strict 验证覆盖。
7. **未改共享文档**：`tests/cxx14/README.md` 无模块计数无需同步；`docs/API分析/**`、`README.md`、`docs/1.1.8计划书.md` 属 lead/umbrella 范围。

## 9. 未执行声明与结论

- **未执行**：三机（centos6/win11/macos）与 MSVC 严格验证；GCC 6.4 实机编译（仅仓库源码对照）；全仓库 `ctest`（仅构建并执行 container 的 cxx14 4 目标 + unit 36 目标 = 40 目标，未跑 integration/regression/其它模块）；`tests/unit/container/` 的逐 TEST 计数（ctest 按目标计 36/36，未逐个统计 TEST 数，契约沿用 405）；`-m32` 下完整 cxx14 TU/gtest 运行（i386 仅用自写对齐 ABI 探针）；`tools/coverage_report.py`、`fake_green_guard.py`、`probe_std_deps.py`、`docs/API分析`/`api_surface` 刷新；UBSan/ASan 运行（对齐探针与测试为普通运行）。
- **结论**：container 模块 1.1.8「标准属性 / 对齐 / TLS」审查 **P0 = 0、P1 = 0、P2 = 2**；库头 0 改动、1.1.7 EBO 修复不回退；三族无适用项/桶边界按 7 项 B 类边界登记（sequences #130–#134、associative #40–#41），以 1 个 C++14 正向 TU（11 TEST）+ 4 条 C++14 负向 + 契约 §12 与两半区计数同步锁定；正/负向、契约、纯净度、五道仓库门禁、独立 Ninja 构建 + ctest（40/40）与 i386 ABI 探针均在本机真实执行并通过（§7）；未执行项已在上文逐条声明。
