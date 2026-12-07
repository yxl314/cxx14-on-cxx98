# memory 模块 bug 狩猎报告（task-32，M-memory）

- **仓库/分支**：`/home/wpx/桌面/tmp/main-project/_wt/rev-consumer-memory`（worktree，分支 `hunt/memory`，基线 = main `d86bb70`）
- **只读口径**：库代码只读；脚本/日志/二进制在 `_hunt/memory-bughunt/`（构建目录未提交）
- **判定口径**：P0=阻断/错误；P1=不符合契约需改；P2=覆盖/契约缺口；P3=细节。**禁止放行**：不 allowlist、不静默跳过。
- **结论（先说）**：
  1. **memory 模块未发现 P0/P1 运行时缺陷**。模型/双标准差分（≥2×10^4 次 align 差分 + 对齐矩阵 + traits + 异常注入）在 64/32 位、C++98/11/14、ASan/UBSan+leak、O3、gcc4.4.7~15、clang3.4~22、macOS libc++、win11 MSVC 上全 0 failure；仓库自带 memory 单测 ASan 12/12、-m32 12/12 PASS。
  2. **发现 1 条 P2（契约 A 类承诺的 C++98 载体缺口，可复现的编译失败）**：`allocator_traits<A>::construct(a, p, args...)` 不保留**非 const 左值引用**——目标构造函数形参为 `T(int&)` / `T(volatile int&)` 时编译失败；`std::allocator_traits` 可正常转发并绑定原对象（std 对照 ok=1）。同一根因也使 `make_shared<T>(x)`/`allocate_shared<T>(...)` 对这类 T 编译失败。memory 契约 #21 将 `construct` 标为 A（LWG2070），但未登记该边界（variadic 契约 #33 只把「引用折叠/完美转发」列为 C 类）。
  3. 已知差异 K1/K2/K3 仍双向锁定（仓库 oracle 在全部实测平台 PASS，含 ASan 与 -m32）；无新增语义偏差。
  4. P3：`pointer_safety` 的跨 stdlib 对照在 libc++ 上不可行（libc++ 不提供 `std::pointer_safety`，环境限制非项目缺陷，harness 用 `__GLIBCXX__` 守卫）；construct 0~8 元上限（C++98 载体）建议在 memory 契约交叉引用 variadic #33/#18。

---

## 1. 方法（全部执行并留证据）

### 1.1 模型/双标准差分 harness（C++98 与 C++14 两种消费模式均可编译）

`_hunt/memory-bughunt/hunt_memory.cpp`，不依赖 gtest，失败打印 `FAIL <line>` + `SUMMARY`：

| 区块 | 内容 |
|---|---|
| `std::align` | 20,000 组随机（alignment∈{1,2,4,8,16,32,64,128}、随机 ptr offset/space/size；真实缓冲区）三方对照：**cxx14::align vs 独立整数模型 vs 宿主 `std::align`**（C++14 模式）；精确边界（space-diff==size 成功 / 减 1 失败 / 已对齐 diff=0 / size=0 / space=0）；非 2 的幂与 0（文档化返回 0 且不改参）；地址回绕防御（`(void*)(size_t)-8`，不崩溃、不改参） |
| allocator 对齐矩阵 | `allocator<T>`/`new_allocator<T>` 对 align 1/2/4/8/16/32/64/128/256 的类型：n∈{0,1,2,3,7} 分配→返回地址 `% alignof(T) == 0`→按字节写满 `n*sizeof(T)`（ASan 兜底 OOB）→deallocate；`allocate(max_size())` 对 over-aligned 必抛 `bad_alloc`（K2）；max_size 上界公式；`construct/destroy` 成员；rebind/跨类型构造/相等性；`allocator<void>` 类型 |
| allocator_traits | 默认/Minimal/花式指针/钩子/hint/Note A 分配器：pointer/const_pointer/void_pointer/difference_type/size_type 回退类型、poc*/is_always_equal、rebind_traits、`allocate(n,hint)` 转发计数、`max_size` 回退、select 钩子、construct/destroy 0~8 元、花式 `const_void_pointer` hint 转发 |
| uninitialized_*/destroy | 构造抛异常矩阵：copy/copy_n/fill/fill_n/default_n 分别在第 k 个构造抛出 → 已构造数 == 已析构数（2/2、1/1、2/2 等）；无异常路径返回值与计数；空区间；`destroy_n` 计数 |
| pointer_traits/addressof | 内建指针、cv 指针、花式指针（element_type/difference_type/rebind/pointer_to）、重载 `operator&` 绕过、无 difference_type 回退 ptrdiff_t、`__ptr_rebind`、数组 addressof |
| uses_allocator / pointer_safety | 转换方向矩阵（allocator<int>↔allocator<long>、new_allocator）、allocator_arg、6 个 pointer_safety 名字/枚举值/get=relaxed/undeclare 返回原指针/空操作；C++14 下与 `std::uses_allocator` 对照 |
| make_shared / allocate_shared | over-aligned A64/A256 的对象地址对齐；`allocate_shared` 用户分配器路径；构造抛异常时分配器 alloc/dealloc 计数配平（无泄漏）+ make_shared 异常路径（ASan leak 检测） |

### 1.2 定向探针（证据资产，均在 `_hunt/memory-bughunt/`）

- `ref_probe_std.cpp`：C++14 `std::allocator_traits<MinimalAlloc>::construct(a,p,x)` 对 `T(int&)` —— 编译 PASS 且 `&p->r == &x`（ok=1）。
- `ref_probe_cxx14.cpp`：同代码 cxx14 侧 —— **编译失败**（g++4.4/5/11/15、clang17~22 全部复现）；同一 TU 的 `make_shared<TakesRef>(x)` 也失败。
- `notea_probe.cpp`：Note A rebind 1/2/3 类型形参、嵌套 rebind 优先 —— PASS。
- `misc_probe.cpp`：8 元 construct、new_allocator 同类型比较、allocator 成员 pocma/iae —— PASS。
- `misc2_probe.cpp`：花式 `const_void_pointer` hint 转发、`pointer_traits<const int*>`、`addressof(array)` —— PASS。
- `tag_probe.cpp`：`allocator_traits::construct` 的 tag/move 载体透传 —— PASS。
- `hdr_v1.cpp`/`hdr_v2.cpp`：memory↔smart_ptr 两种包含顺序 + C++98/11/14/17/20 + `-Wall -Wextra -pedantic -Werror`。
- `macro_hygiene.cpp`：重复包含 + 与宿主 `<memory>` 混用。
- `win_probe.cpp`：MSVC 定向核心探针（over-aligned max_size/对齐、traits、align、uninitialized 异常配平、make_shared 对齐/异常）。

### 1.3 消毒器 / 架构 / 优化 / 矩阵

- ASan+UBSan：`-fsanitize=address,undefined -fno-sanitize-recover=all`，另跑 `detect_leaks=1`。
- `-m32`（ILP32，`unsigned long=4`，`alignof(long double)=4` → double/A8+ 走 over-aligned 手工对齐路径）。
- `-O0/-O2/-O3`；C++98/11/14/17/20 头文件矩阵 `-Werror`。
- 远端旧编译器：centos6 gcc4.4.7 + clang3.4、ubuntu16 gcc5.4 + clang3.8，各 64/32 单 TU harness；macOS（Apple clang 17/libc++）C++98 与 C++14；win11 MSVC（x64/Win32）。
- 仓库自带 11 个 memory gtest TU + selfsuff：ASan 12/12、`-m32` 12/12。

---

## 2. 结果：库本体 0 条 P0/P1 运行时缺陷

- **harness**：本机 g++15.2（C++98/C++14）× 64/32 × {ASan+UBSan, ASan leak, O2, O3}、`-m32`、C++11 模式：全部 `failures=0`；`std::align` 2 万组三方一致。
- **仓库单测**：`cmake --build --target <memory 11 TU + selfsuff>` + `ctest -R memory`：
  - ASan/UBSan：**12/12 PASS**（`_hunt/memory-bughunt/logs/asan_memory_final.log`）；
  - `-m32`：**12/12 PASS**（`.../logs/cmake_m32_build.log` + ctest）。
- **远端 harness**：centos6 gcc4.4.7/clang3.4 × 64/32、ubuntu16 gcc5.4/clang3.8 × 64/32：`SUMMARY memory failures=0`（`logs/remote_centos6.log`、`logs/remote_ubuntu16.log`）；macOS libc++ C++98 与 C++14 均 `failures=0`（`logs/remote_macos.log`、`logs/remote_macos14.log`）；win11 MSVC 见 §4。
- **头文件矩阵**：g++（默认 C++98/11/14/17/20）、g++-4.4（C++98）、clang++-22（全部标准）× `-Werror` + memory↔smart_ptr 两种包含顺序：全 PASS；g++-4.4 对 `-std=c++11/14/17/20` 不支持属编译器能力（非缺陷）；宏卫生（重复包含、与宿主 `<memory>` 混用）PASS。
- **已知差异复核**：K1（allocator<T>::max_size 除数 SIZE_MAX vs PTRDIFF_MAX）、K2（over-aligned max_size 扣头部）、K3（无 element_type 的类模板指针）由仓库 oracle 双向锁定；oracle 在 ASan、-m32、centos6、ubuntu16 全 PASS → 已知差异仍按契约存在，未扩散/未消失。
- **未复现**：over-aligned 分配回绕/越界（BUG-MEMORY-001 面）、花式指针 traits 回退（002）、hint 转发（003）、max_size 回退（004）、pocma/iae（005）——均按契约行为。

---

## 3. P2：`allocator_traits::construct` 不保留非 const 左值引用（A 类契约缺口，可复现编译失败）

### 3.1 事实

- 实现：`tests` 公开面 `cxx14::allocator_traits<A>::construct` 的 0~8 元重载家族在 `include/cxx14/detail/container/allocator.hpp:1000-1030`，参数一律写成 `const _A1& __a1`（2 元同样 `const _A2&`…），分派到 `__alloc_construct_dispatchN`（无条件 `__a.construct(__p, __a1)` 或 variadic fallback `variadic::construct<_Up, typelist<_A1>>::in_place(..., __a1)`，见同文件 `:836`、`:846` 附近）。
- 后果：实参 `int&` 传给 `const _A1&` 时 `_A1` 被推导为 `int`（引用被剥掉），variadic 侧 `construct_param<int>::type = const int&`（`include/cxx14/variadic/variadic.hpp:78-81`），目标构造函数若要求 `T(int&)` 则 **编译错误**：`binding reference of type 'int&' to 'const int' discards qualifiers`。
- 同一根因影响：
  - `allocator_traits<A>::construct(a, p, x)`（1~8 元任意位置的非 const 左值引用实参；`T(volatile int&)` 同理）；
  - `new_allocator<T>::construct(_Up*, const _A1&)` 模板重载（`allocator.hpp:265-266`，BUG-R2-SP-001 引入）→ **`cxx14::make_shared<T>(x)` / `allocate_shared<T>(alloc, x)` 对 `T(int&)` 编译失败**。
- 对照 `std::allocator_traits::construct`（C++14）：完美转发 `Args&&...`，`T(int&)` 正常编译且 `&p->r == &x`（`ref_probe_std.cpp` 输出 `STD_REF_PROBE ok=1`）。

### 3.2 证据

```
# cxx14 侧（期望失败，实际失败）：_hunt/memory-bughunt/ref_probe_cxx14.cpp
g++ -std=c++98 -I include _hunt/memory-bughunt/ref_probe_cxx14.cpp
→ include/cxx14/variadic/variadic.hpp:217: error: binding reference of type 'int&' to 'const int' discards qualifiers
   (g++4.4.7 / g++5.4 / g++11 / g++15 / clang17~22 全部复现；make_shared<TakesRef>(x) 同 TU 同样失败)

# std 侧（期望成功，实际成功）：_hunt/memory-bughunt/ref_probe_std.cpp
g++ -std=c++14 -I include _hunt/memory-bughunt/ref_probe_std.cpp && ./a.out
→ STD_REF_PROBE ok=1
```

- 契约冲突：`docs/test-contract/memory.md` #21 将 `allocator_traits::construct(a,p,args...)` 标 **A（LWG2070）**，但未提及引用实参边界；`docs/test-contract/variadic.md` #33 仅把「引用折叠/完美转发」列为 **C 类（不提供）**，memory 契约未交叉引用该 C 边界。
- 影响面：C++14 合法用户代码（allocator-aware 类型带非 const 引用构造参数，如 `T(std::vector<int>&)`）+ `make_shared/allocate_shared` 在 C++98 消费模式下不可编译；属**编译期硬错误**而非静默错值。

### 3.3 修复建议（未应用 patch；交 lead 派单）

**方案 A（修复语义，推荐）**：给 `__alloc_construct_ops` 的 1~8 元 construct 增加接受 `_A1&`（非 const 左值引用）的重载集合：对每个实参位置同时提供 `const _A1&` 与 `_A1&` 版本（重载决议下非 const 左值优先选 `_A1&`，路由为 `variadic::construct<T, typelist<_A1&>>`），并对 `new_allocator::construct` 模板补同样重载；需保持 const 实参的原有选择（避免二义性），并扩展 0~8 元负向/正向测试。
**方案 B（登记为 B 类）**：若暂不改语义，则在 `memory.md` #21 明确「引用实参按 `const A&` 折叠（variadic #33 C 边界）」，把 `construct(a,p,x)` 对 `T(int&)` 的失败列为文档化边界 + 负向用例固定；并在 smart_ptr 的 make_shared 契约同步交叉引用（同一限制）。
**验收（禁止放行口径）**：`ref_probe_cxx14.cpp` 在 g++4.4.7/5.4/11/15、clang3.4/3.8/17~22、MSVC x64/Win32 上编译并输出 ok=1；`ref_probe_std.cpp` 维持 std 一致；新增 `T(int&)`/`T(volatile int&)`/多参混合正例与 9 元负例；`make_shared<T>(x)` 同步可用（或明确文档化）。

---

## 4. 矩阵结果

| 平台 / 工具链 | 架构 | 内容 | 结果 |
|---|---|---|---|
| 本机 Linux g++15.2 | LP64 + -m32 | harness（C++98/C++14/11）× ASan/UBSan/leak/O2/O3 | **PASS（0 failure）** |
| 本机 g++-4.4.7/5.4/11/14/15、clang17/18/21/22 | 64/32 | 头文件矩阵 `-Werror`（memory↔smart_ptr 两包含序、C++98~20） | **PASS**（g++4.4 仅 C++98；其余标准该编译器不支持 → 非缺陷） |
| 本机 仓库 memory 单测 | 64 (ASan) / -m32 | 11 TU + selfsuff = 12 用例 | **12/12 PASS**（ASan 与 -m32 各 12/12） |
| centos6（gcc 4.4.7 / clang 3.4 / CMake 2.8.12） | 64 **和** -m32 | 单 TU harness | **PASS**（gcc/clang × 64/32 全 0 failure） |
| ubuntu16（gcc 5.4 / clang 3.8） | 64 **和** -m32 | 单 TU harness | **PASS**（gcc/clang × 64/32 全 0 failure） |
| macOS（Apple clang 17 / libc++，CMake 4.5） | 64 | harness C++98 与 C++14（std 参考侧） | **PASS**（C++98 0 failure；C++14 0 failure，libc++ 无 `std::pointer_safety` 用例已守卫） |
| win11（MSVC 14.51，x64/Win32 / Ninja+vim，CMake 4.5.1） | 64 / 32 | `win_probe.cpp`（MSVC 定向核心面：over-aligned A64/A256 对齐+max_size bad_alloc、traits、align、uninitialized 异常配平、make_shared/allocate_shared 对齐与异常） | **MSVC x64 + Win32 均 `failures=0`**（x64 `sizeof(void*)=8`/LLP64 `unsigned long=4`；Win32 `sizeof(void*)=4`） |
| ubuntu22（gcc 11） | — | 主机本次不可达（`ping 192.168.253.128` FAIL / ssh 超时） | 环境限制，非项目缺陷；矩阵待主机恢复补跑 |
| 仓库全量 ctest 335（远端） | — | 本次未跑（leader 已用 `_matrix/run_matrix.sh` 做收口；本任务优先模块级证据） | — |

**win11 补记**：MSVC 14.51，`/std:c++14 /utf-8 /Zc:__cplusplus`：
- x64（LLP64，`unsigned long=4`）：`BUILD_OK_x64` + `SUMMARY win_probe failures=0 sizeof(void*)=8`；
- Win32（x86）：`BUILD_OK_Win32` + `SUMMARY win_probe failures=0 sizeof(void*)=4`。
（2 次首跑因远程负载编译超时；降 `/O1` 后成功。日志 `logs/remote_win11_utf8.log`、`logs/remote_win11_win32b.log`。）

> 说明：memory 的公开实体在 `detail/**`（契约 §5 口径），因此矩阵证据以「模块单测 + harness + 头文件矩阵」为准；全量矩阵交 lead 统一收口。

---

## 5. P3 / 残余风险

1. **construct 元数上限 0~8**：C++98 载体（variadic 契约 #18/#33），`make_shared` 9 元在 smart_ptr 有负向用例；建议 memory 契约 #21 交叉引用，避免「A 类无边界」误读（与 P2 同源，修 P2 时一并处理）。
2. **跨 stdlib 对照面**：libc++ 不提供 `std::pointer_safety`（C++23 弃用/实现可选）→ macOS 上 pointer_safety 只能 cxx14 侧断言，不能与 std 差分；libstdc++ 侧差分正常。属实现可选差异，非项目缺陷。
3. **over-aligned 分配的上限语义**：`max_size()` 为 `SIZE_MAX` 口径上界，`allocate(max_size())` 因 `PTRDIFF_MAX` 上界检查抛 `bad_alloc`（K2 契约要求）；若用户期望「max_size 即最大可成功 n」，属标准允许的上界语义（allocate 可任意抛）。
4. **大端平台**未测（六机均 LE）；over-aligned 手工对齐路径的头部指针槽与 LE/BE 无关（按字节存原指针），但未实测。
5. **GC 钩子**按 GCC 6.4 C++14 实现为空操作（仅 relaxed），契约 #45 A 类；已测语义，无真实 GC 行为可测。
6. `allocator_arg` 每 TU 内部链接（C++98 无 constexpr 的载体，契约 #39 已文档化）。
7. 线程安全：分配器无共享状态（默认/最小分配器），未做多线程压力；本模块无并发契约。

---

## 6. 复跑入口

```bash
cd /home/wpx/桌面/tmp/main-project/_wt/rev-consumer-memory
# CT = cxx14；**** 全部单 TU：****
g++ -std=c++98 -O2 -Wno-long-long -I include _hunt/memory-bughunt/hunt_memory.cpp -o /tmp/hm && /tmp/hm
g++ -std=c++14 -O2 -Wno-long-long -I include _hunt/memory-bughunt/hunt_memory.cpp -o /tmp/hm14 && /tmp/hm14
g++ -std=c++98 -O2 -Wno-long-long -m32 -I include _hunt/memory-bughunt/hunt_memory.cpp -o /tmp/hm32 && /tmp/hm32
g++ -std=c++98 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -Wno-long-long \
    -I include _hunt/memory-bughunt/hunt_memory.cpp -o /tmp/hma
ASAN_OPTIONS=verify_asan_link_order=0:detect_leaks=1 /tmp/hma
# 定向探针
g++ -std=c++14 -I include _hunt/memory-bughunt/ref_probe_std.cpp -o /tmp/rp_std && /tmp/rp_std   # ok=1
g++ -std=c++98 -I include _hunt/memory-bughunt/ref_probe_cxx14.cpp -o /tmp/rp14   # 期望编译失败（P2 证据）
for p in notea misc misc2 tag; do g++ -std=c++98 -I include _hunt/memory-bughunt/${p}_probe.cpp -o /tmp/$p && /tmp/$p; done
# 仓库单测
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build -j2
ctest --test-dir build -R memory
# 远端旧编译器（需 ssh 别名 + -F ~/.ssh/config，见 logs/）
bash _hunt/memory-bughunt/run_remote_memory.sh centos6 '~/cxx14-matrix/<label>' /tmp/out.log g++ clang++
```

**实验资产**：`_hunt/memory-bughunt/{hunt_memory.cpp, ref_probe_cxx14.cpp, ref_probe_std.cpp, notea_probe.cpp, misc_probe.cpp, misc2_probe.cpp, tag_probe.cpp, hdr_v1.cpp, hdr_v2.cpp, macro_hygiene.cpp, win_probe.cpp, run_remote_memory.sh}`；日志 `_hunt/memory-bughunt/logs/`。

---

## 7. 结论与放行意见

- **memory 模块库本体：无 P0/P1 运行时缺陷**，建议在 **P2 登记/修复完成** 后放行（64/32 位、C++98/11/14、ASan/UBSan+leak、O3、新老编译器、libstdc++/libc++/MSVC 覆盖范围内未发现越界、对齐、异常安全、字长或语义偏差）。
- **P2 不得放行**：`allocator_traits::construct` 引用实参（及 make_shared 同路径）A 类承诺 vs C++98 载体不一致，必须修复或显式降级 B 并加负向用例；本报告未使用 allowlist/静默跳过。
- 附：`std::pointer_safety` 在 libc++ 缺失属环境实现差异，已在 harness 守卫，不影响结论。

---

## 修复记录（task-33，分支 `hunt/memory-fix`）

| 发现 | 修复 | 验证 |
|---|---|---|
| P2 `allocator_traits::construct` 丢非 const 左值引用（T(int&)/T(volatile int&) 编译失败） | `detail/container/allocator.hpp`：1~8 元增加 `_A1&...` 保引用分派（有 construct 钩子按非 const 左值转发；无钩子经 `variadic::construct` + 带引用 typelist 透传），`new_allocator::construct` 同步 1 元 `_A1&` 重载；`__alloc_is_move_tag<const T>` 识别剥 cv 后的 tag 载体 | 新增 `tests/unit/memory/memory_construct_ref_test.cpp`（1/2 元、volatile、混合 const、const& 回归）+ `_hunt/fix-memory/probe_traits.cpp`（4/4 PASS，g++/clang++ C++98 `-Werror`） |
| P2 同根因：`make_shared<T>(x)` / `allocate_shared<T>(a,x)` 对 `T(int&)` 编译失败 | 1 元真修：`smart_ptr/shared_ptr.hpp` 增 1 元裸非 const 左值重载，经既有 `_Ref_arg` 解包机制把 `T&` 透传到目标构造（不改 5 层 inplace 链路；`reference_wrapper`/数组/函数左值经 enable_if 排除仍走原路径） | `probe_factory_ref.cpp`（make_shared/allocate_shared × int&/volatile int&、ref/cref 回归、字符串/值/const/右值回归全 PASS）+ 新单测 |
| 2~8 元工厂非 wrapper 裸左值 | **B 类边界登记**（C++98 载体无转发引用；`cxx14::ref(x)` 是 std 的惯用替代）；契约同步 `docs/test-contract/memory.md` #21、`docs/test-contract/smart_ptr.md` S14/S15 | 文档登记，不做 40 处扩写（跨模块风险） |

### 修复后验证（task-33）

| 项 | 结果 |
|---|---|
| 本地全量 | 构建 354 TU **0 warning**；ctest **336/336 PASS**；run_all **14/14 PASS（违规 0）** |
| 本地 ASan+UBSan（memory/smart_ptr） | 38/38 PASS，0 sanitizer 报告 |
| 本地 O3 `-Werror`（memory/smart_ptr） | 38/38 PASS，0 warning |
| ubuntu16 g++5.4 / clang3.8 | 38/38 PASS，warns=0 |
| centos6 g++4.4.7 | 33/33 PASS，warns=0（无 C++14 参考侧 oracle 用例正确 SKIP） |
| centos6 clang3.4 | 33/33 PASS，warns=198 —— 全为 `arch/cache_line.hpp` 已知 F-8（`-Wconstant-logical-operand`），已在 `hunt/concurrency` `a20207a` 修复、待 lead 合并；非 memory 模块、非本修复引入 |
| win11 MSVC 14.51 x64 | 38/38 PASS（BUILD_RC=0 / CTEST_RC=0） |
| macos Apple clang17 | 38/38 PASS，warns=0 |
| ubuntu22 g++11/clang14 | host 全程不可达（banner 超时），本窗口未跑通（不记 PASS，由全局矩阵补） |
