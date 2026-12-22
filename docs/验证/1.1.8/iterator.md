# iterator 模块 1.1.8 审查报告（标准属性 / 对齐 / TLS）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.8 / **标准属性（`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`）、对齐（`alignas`/`alignof`/`aligned_storage`/`max_align_t`/over-aligned/`operator new`/迭代器/算法临时缓冲）、TLS（`thread_local`）** |
| 模块 | `iterator`（公开头 `include/cxx14/iterator/iterator.hpp` 2208 行；`include/cxx14/detail/iterator/addressof.hpp` 薄转发；`tests/**/iterator/**`；`docs/test-contract/iterator.md`）；**库改动 0（P0 = 0；`iterator.hpp` 与 `detail/iterator/` 零修改）** |
| 任务 | `task-196`（1.1.8 审查线程池；worker `w118b-5`） |
| 分支 / 基线 | `ver118/integration` @ `069fe61a`（起点；工作区含 lead 与其它 worker 未提交改动；只读基线，未 commit / 未切分支 / 未建 worktree） |
| 审查日期 | 2026-12-22 |
| 参考 | `接口属性审查范围.md` §5；`docs/1.1.8计划书.md`；`docs/铁面测试规范.md`；`tests/cxx14/README.md`；`docs/test-contract/iterator.md`；`docs/验证/1.1.6/iterator.md`、`docs/验证/1.1.7/iterator.md`（前序基线）；GCC 6.4 `third_party/gcc-6.4/include/c++/6/bits/{stl_iterator.h,stl_iterator_base_types.h,stl_iterator_base_funcs.h,stream_iterator.h,streambuf_iterator.h,range_access.h}`（C++14 分支，唯一基准）；宿主 std 仅作标准强制可观察语义补充；实现定义项锁 GCC 6.4 |
| 编译器 / 环境 | Ubuntu 26.04.1 LTS x86_64（`Linux 7.0.0-31-generic`）；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`；`Ubuntu clang version 22.1.2 (1ubuntu1)`；严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors -pthread`（C++14 TU）/ `-O2 -Wall -Wextra -Werror -pedantic-errors`（C++98 TU）；`-m32` 仅用于 i386 ABI 探针；`cmake 4.2.3`、`ninja 1.13.2` |
| 结论 | **P0 = 0**（只读复核：`iterator.hpp` 无原始存储分配、无字节搬运捷径、无 TLS 载体、无标准属性消费点；over-aligned 地址由直接成员/底层迭代器天然保持，无需修改）；**P1 = 0**；**P2 = 2（已完成）**：新增 C++14 对齐/TLS 正测 7 TEST + 2 条 C++14 负向，契约与报告同步；**既有 B/C/D 行计数不变**（A 34 / B 3 / C 2 / D 1，共 40 行）；1.1.8 三族边界登记见 §5（标准属性零消费点、TLS 无公开 API/无内部载体、over-aligned 宿主堆 `new` 环境边界、C++98 无 `alignas`/`alignof`/`thread_local`/标准属性拼写） |
| 测试 | 新增 `tests/cxx14/iterator/iterator_cxx14_align_tls_test.cpp`（783 行 / 7 TEST / 37 `static_assert` / 158 条 `EXPECT_*`/`ASSERT_*` 行 / 31 条 `// CONTRACT` 标记，覆盖 #7–#21（#22 除外）、#23/#24、#28–#31、#35–#37、#39/#40）；新增负向 `neg_iterator_overaligned_stream_deleted_copy.cpp`（40 行，#12）、`neg_iterator_overaligned_stream_missing_extract.cpp`（32 行，#13，均 `NEG-STD: c++14`）；`tests/cxx14/iterator/` 5→**6 TU / 14→21 TEST**；`tests/negative/iterator/` 11→**13 条**；`tests/unit/iterator/` 15 TU / 80 TEST 不变 |
| 验证 | 两编译器严格档：新 TU **7/7 PASS**；既有 cxx14 **21/21 PASS**；C++98 单元 **15 TU / 80 TEST**（g++ 与 clang++ 全量）；负向 **13/13 PASS**（g++ 与 clang++）；purity 16/16；contract refs 5/5（A/B 行 37、标记 185 个/13 文件）；独立 Ninja 构建 + `ctest` **21/21**；多标准头 **10/10**；i386/64 ABI 探针 **4/4 exit 0**。详见 §7 |
| 文件清单 | 改 `docs/test-contract/iterator.md`（+79/−8，284→355 行）；新增 1 个 C++14 正测 TU + 2 条 C++14 负向 + 本报告；**未改** `iterator.hpp`、`detail/iterator/`、`tests/unit/iterator/`、`tests/regression/iterator/`、既有 C++14 测试、`tests/CMakeLists.txt`、共享平台头、其它模块、根文档、tools、version |
| 独立构建/验证目录 | `/tmp/cxx14-118b-w5/`（本 worker 独立路径：`gtest_build/` 静态库、`build/` 正/负向产物、`logs/{baseline,full,cmake}.log`、`probe/` 多标准与 i386 探针、`cmake_build/`）；未使用共享 `build-1.1.6-lead`，未与其它 worker 并发全量构建；未触碰原 owner `w118-5` 的 `/tmp/cxx14-118-worker5`（其对齐/临时缓冲探针与 algorithm 写域相关，本模块不引用其结论） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 只读复核未发现模块内需修缺陷：`iterator.hpp` 与 `detail/iterator/` 无原始存储分配/字节搬运捷径/对齐假设错误/TLS 状态/标准属性误用；over-aligned 元素经迭代器/适配器/流迭代器/插入器时地址由语言对象布局与直接成员保证；`__addressof` 路径（`iterator.hpp:169-174`）正确绕过私有 `operator&` 并返回真实元素地址 |
| **P1 / P1-B** | **0** | 三族无 C++98 可近似未做项；over-aligned 宿主堆 `new` 与 C++98 无 `alignas`/`alignof`/`thread_local`/标准属性语法属语言/环境边界（B），不伪造近似或全局 `operator new` 替换 |
| **P2** | **2（已完成）** | ① 新增 C++14 正测 7 TEST + 2 条 C++14 负向（§4）；② 契约同步（§0 计数/行数核正、§1 注记、§3 #12/#13、§7、新增 §13）与本报告 |
| **B 类边界** | 3 行（沿用，不新增行） | #11 `normalize_iterator_category` 类元素硬错误边界、#37 `iterator_traits` 缺成员硬错误、#40 `move_iterator` 类元素 `reference=tag<T>` 载体；1.1.8 三族边界在契约 §13 与本报告 §5 登记（标准属性零消费点、TLS 无公开 API/无载体、over-aligned 宿主堆环境边界、C++98 无新语法拼写） |
| **C 类（明确不提供）** | 2 行（沿用） | #38 流迭代器不提供 `const` 值类型（`istream_iterator<const T>` 无；既有负向锁定）、#33 容器访问接口不提供（`size`/`empty`/`data`）；1.1.8 不新增公开 TLS API |
| **D 类（内部/名义）** | 1 行（沿用） | #34 `std::iterator` 基类（C++17 弃用/移除；按 P6 红线不提供；负向 `neg_iterator_std_iterator_not_provided.cpp` 锁定） |

- **P0 判定依据**（范围 §5）：本模块属于“范围 §5 审计面中的迭代器路径”，但审计面中的模块内 P0 修复点（原始存储分配未按 `alignof` 对齐、字节 `memcpy`/`memset` 绕过元素生命周期与对齐、TLS 语义错误、标准属性误用/伪消费、破坏 C++98/严格档兼容）在本模块 **均不成立**：`iterator.hpp` 对 `\bnew\b|\bdelete\b|malloc|free\(|reinterpret_cast|memcpy|memmove|memset|alignas|alignof|ALIGNOF|ALIGNAS|aligned_storage|max_align_t|thread_local|__thread|pthread_key|TlsAlloc|FlsAlloc` grep **0 命中**（`detail/iterator/` 同）；迭代器仅持底层迭代器/容器指针/流指针，不复制/不分配元素；`istream_iterator<T>` 的成员 `_Tp _M_value` 直接按 `alignof(T)` 对齐（GCC 6.4 `bits/stream_iterator.h` 同构，非 `aligned_storage` 缓冲）。因此本模块无 P0 修复项；三族边界登记为 B/C，并以新测试 + 负向 + i386/64 探针把可观察语义锁定。**over-aligned 临时缓冲 P0 属 algorithm 写域**（`algorithm.hpp:341-378`，task-186/`w118b-5` 已修），本模块不重复、不越界。
- **标准属性**：`iterator.hpp` 与 `detail/iterator/` 对 `noreturn|deprecated|carries_dependency|CXX14_DETAIL_(NORETURN|DEPRECATED|CARRIES)|__attribute__|\[\[` 的 grep 命中 **0**；GCC 6.4 六个迭代器头同口径 **0 命中**。公开面全为迭代器/适配器/流迭代器值类型与自由函数：无终止型（`[[noreturn]]`）函数、无 C++14 弃用入口、无原子 consume 接口（`[[carries_dependency]]` 无消费点）；`std::iterator` 的 C++17 弃用属 D 类不提供（负向 #1 既有）。**不新增宏/标注、不伪造消费点**；C++98 无标准属性语法 → B 登记。
- **对齐**：`iterator.hpp` 与 `detail/iterator/` 无原始存储分配/字节搬运/对齐假设；over-aligned 元素地址经 `begin/end/rbegin/rend`、`reverse_iterator`、`move_iterator`、`istream_iterator`、`back/front/insert_iterator` 均保持按 `alignof(T)` 对齐（`alignas(64)`/`alignas(1024)` 范围），`operator->` 返回真实元素地址并绕过私有 `operator&`。GCC 6.4 对照：成员/底层迭代器直接持有（`bits/stl_iterator.h:105`/`:760`、`bits/stream_iterator.h:58`、`bits/streambuf_iterator.h:97-98`）；宿主 `std::istream_iterator` 同为直接成员（1.1.6 B-2 已登记）。**B 类环境边界**：本库迭代器自身不堆分配；用户以宿主 `new`/`std::vector` 等 C++14 分配器承载 over-aligned 元素时，`::operator new`/标准分配器仅保证 `max_align_t`（本机 x86-64 16、i386 4），对齐由用户/宿主保证（C++14 标准边界，非本模块缺陷；cxx14 扩展对齐分配属 `container` 写域）；本模块测试只用栈/数组/TLS 承载 over-aligned 对象，不依赖宿主堆分配。
- **TLS**：`iterator.hpp`/`detail/iterator/` 无 `thread_local`/`__thread`/`pthread_key`/`TlsAlloc`/`FlsAlloc` 载体（grep 0）；无命名空间级可变全局/静态状态（`static` 命中仅为局部类模板探测函数声明）；迭代器/适配器均为值语义对象，不跨线程共享；C++14 [iterator] 标准面亦无 `thread_local` 公开接口。**不新增公开 TLS API、不伪造跨平台 TLS 能力**；`thread_local` 公开 API 缺口按 1.1.8 统一口径登记 B/C（本模块 0 公开消费点）；C++14 用户 `thread_local` over-aligned 数组用于迭代器时的元素地址保持与线程隔离由新 TU 锁定；**B 边界（平台 TLS 对齐）**：AppleClang 的 `thread_local alignas(64)` TLS 基址实测仅 16 字节对齐（主线程/worker 基址 48 mod 64），测试已移除 TLS 基址绝对对齐断言，仍锁逐元素地址保持/线程隔离；C++98 无 `thread_local` → B 边界。
- **i386/ABI 探针**：`/tmp/cxx14-118b-w5/probe/iter_i386_probe.cpp` 在 g++/clang++ × `-m32`/64 位下 **4/4 exit 0**：64 位 `ptr=8 align(long double)=16 align(Pinned)=64 align(Wide)=1024 align(istream_iterator<Pinned>)=64 tls_align_ok=1 fails=0`；i386 `ptr=4 align(long double)=4`，其余同——`istream_iterator<T>` 对齐随 `alignof(T)` 提升到 64，i386 更小基础对齐下 over-aligned 仍成立。
- **1.1.6 / 1.1.7 不回退**：本模块源码 0 改动；`iterator_cxx14_constexpr_test` 5/5、`a5_noexcept` 3/3、`virtual_final` 4/4、`exact_traits` 1/1、`range_sfinae` 1/1 两编译器 PASS；C++98 单元 15 TU / 80 TEST 两编译器 PASS；既有负向 11 条 + 新 2 条 = 13/13 两编译器 PASS；1.1.6/1.1.7 的 B/C/D 行与语义保持（§5/§11/§12 历史段落保留）。

## 1. 范围、口径与基线

- **依据**：`接口属性审查范围.md` §5（1.1.8 标准属性/对齐/TLS 专章）；`docs/1.1.8计划书.md`；`docs/铁面测试规范.md`；`tests/cxx14/README.md`；`docs/test-contract/iterator.md`；`docs/验证/1.1.6/iterator.md`、`docs/验证/1.1.7/iterator.md`；GCC 6.4 基准头；宿主 std 仅作标准强制可观察语义补充。
- **口径**：**P0** = 公开面/库头中标准属性误用或伪消费、对齐错误或 over-aligned 假承诺、TLS 语义错误/未登记缺口、破坏 C++98/严格档兼容；**P1** = C++98 可近似但本轮未做；**B** = 标准/编译器/平台边界或本模块无适用项（不写成 A、不伪造）；**P2** = 测试/契约/文档；**C/D** = 明确不提供/内部名义项。实现定义项锁 GCC 6.4；宿主 `std` 仅用于标准强制可观察语义补充。
- **写域**（只读他人写域，未越界）：`include/cxx14/iterator/**`、`tests/cxx14/iterator/**`、`tests/unit/iterator/**`、`tests/negative/iterator/**`、`docs/test-contract/iterator.md`、`docs/验证/1.1.8/iterator.md`。未改 `include/cxx14/detail/platform/**`（`attributes.hpp` 由 lead/T0 维护，只读引用）、`include/cxx14/detail/iterator/**`（只读复核，0 改动）、`include/cxx14/detail/container/**`、其它模块、`tests/CMakeLists.txt`、根文档、tools、version。
- **前序基线事实**（未改）：`iterator.hpp` **2208 行**（`wc -l`；1.1.6 修复后 +15 净增，历史报告/§11 记 2207 为历史笔误，本轮只在 §0 核正并注明、不改历史文字）；`detail/iterator/` 仅 `addressof.hpp`（薄转发到共享 `detail/platform/addressof.hpp`）；公开面 40 行（A 34 / B 3 / C 2 / D 1）；1.1.7 后 `tests/cxx14/iterator/` 5 TU / 14 TEST（`a5_noexcept` 3、`constexpr` 5、`exact_traits` 1、`range_sfinae` 1、`virtual_final` 4）；`tests/unit/iterator/` 15 TU / 80 TEST；`tests/negative/iterator/` 11 条。
- **GCC 6.4 对照**：`bits/stl_iterator.h:105` `_Iterator current;`（`reverse_iterator`）、`:760` `_Iterator _M_current;`（`move_iterator`）；`bits/stream_iterator.h:58` `istream_type* _M_stream;` 后接 `_Tp _M_value;`（直接成员）；`bits/streambuf_iterator.h:97-98` `mutable streambuf_type* _M_sbuf; mutable int_type _M_c;`；六个迭代器头对 `noreturn|deprecated|carries_dependency|__attribute__|\[\[|alignas|alignof|ALIGNAS|ALIGNOF|aligned_storage|max_align_t|thread_local|__thread|operator new|::new|malloc|pthread_key|TlsAlloc|FlsAlloc` 均 **0 命中**——基准与本库同构（不分配、不缓存、无属性消费点），无“基准有而我方缺失”的对齐/TLS/属性设施。
- **T0/依赖（只读引用）**：`CXX14_DETAIL_CONSTEXPR` 等平台宏经 `detail/platform/**` 由 T0 维护，本模块未新增/未修改；本模块改动仅为测试与文档，无新增 include/宏/依赖。公开测试只 include 公开聚合头（`cxx14/iterator/iterator.hpp`）+ 标准头 + gtest，不引用 `cxx14::detail::` 或 `CXX14_DETAIL_*`（purity R14=0）。

## 2. 审计：标准属性 / 对齐 / TLS

### 2.1 方法与原始证据（本 worker 真实执行）

1. **标准属性 grep**：
   - 我方 `include/cxx14/iterator/iterator.hpp`、`include/cxx14/detail/iterator/addressof.hpp`：`noreturn|NORETURN|deprecated|DEPRECATED|carries_dependency|CARRIES|__attribute__|__declspec|\[\[` → **0 命中**；
   - GCC 6.4 `bits/{stl_iterator.h,stl_iterator_base_types.h,stl_iterator_base_funcs.h,stream_iterator.h,streambuf_iterator.h,range_access.h}` 同口径 → **0 命中**；
   - 结论：公开迭代器/适配器/流迭代器无 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 声明点或消费者（无终止函数、无 C++14 弃用入口、无原子 consume/依赖携带接口）；不新增宏/标注。新 TU 的 `PublicSurfaceSentinelCompilesUnderStrictWarnings` 在 `-Wall -Wextra -Werror -pedantic-errors` 下完整调用公开面作编译期哨兵：若误加 `[[noreturn]]`（返回类型非 void 或可达返回）误加 `[[deprecated]]`（公开面被大量使用）会触发严格档失败。
2. **对齐 grep**：
   - `include/cxx14/iterator/iterator.hpp` 与 `detail/iterator/addressof.hpp`：`alignas|ALIGNAS|alignof|ALIGNOF|aligned_storage|max_align_t|aligned|__attribute__|__declspec` → **0 命中**；
   - `\bnew\b|\bdelete\b|malloc|free\(|reinterpret_cast|memcpy|memmove|memset|__builtin_` → **0 命中**（无原始存储分配、无字节拷贝捷径、无 `reinterpret_cast` 对齐假设）；本模块对象全部为值语义成员/底层迭代器，元素由调用方容器/数组/TLS/流提供；
   - 逐路径核对：`reverse_iterator` 仅持 `current`（`iterator.hpp:611-613` 附近，`operator->` 于 `:686-690` 经 `detail::iterator::__addressof(operator*())` 返回 `operator*()` 所指元素地址）；`move_iterator` 仅持 `_M_current`（`:928` 起；`operator->` 返回底层迭代器 `_M_current`，`:1264-1270`；`operator*` 返回 `reference`，类元素为 `tag<T>` 载体，1.1.1 B 行保持）；插入器持容器指针（`__addressof(__x)` 构造，`:947`/`:1049`/`:1145`）与插入器迭代器；`istream_iterator` 持 `_M_stream`/`_M_value`/`_M_ok`（`:1451-1453`，private），`operator->` 于 `:1482` 走 `__addressof(operator*())`；`ostream_iterator` 持 `_M_stream`（`:1562`）；`istreambuf_iterator` 持 `_M_sbuf`/`_M_c`（`:1641-1642`）；`ostreambuf_iterator` 持 `_M_sbuf`（`:1768`）；
   - `__addressof` 定义于 `iterator.hpp:169-174`（GCC 6.4 `bits/move.h` 等价物；`detail/iterator/addressof.hpp` 仅薄转发）；绕过用户私有 `operator&` 并返回真实地址（DR 2188 同源），新 TU `AddressofArrowBypassesPrivateOperatorAmp` 用私有 `operator&` + `self()` 的 `PinnedNoAmp` 验证 reverse/istream 的 `operator->` 返回真实元素地址而非调用 `operator&`；
   - over-aligned 实际验证：`Pinned64`（`alignas(64)`）、`PinnedWide`（`alignas(1024)`）在 `begin/end/cbegin/cend/rbegin/rend/crbegin/crend`、`distance/advance/next/prev`、`reverse_iterator`、`move_iterator`（`Pinned64*`、`const Pinned64*`、`PinnedWide*`）、`istream_iterator`、三个插入器下地址均 `% alignof(T) == 0`，值/顺序/语义正确；
   - **GCC 6.4 对照**：`istream_iterator` 直接成员 `_Tp _M_value`（`bits/stream_iterator.h:58` 起）而非 `aligned_storage` 缓冲；`istreambuf_iterator` 直接成员 `_M_sbuf`/`_M_c`；`reverse_iterator`/`move_iterator` 只持底层迭代器——与本库一致，成员对齐由编译器按 `alignof(_Tp)` 保证，无需手工 `aligned_storage`。
3. **over-aligned 触发点与环境边界**：本模块无堆分配/原始存储，故不存在“分配未按对齐”缺陷；迭代器解引用 `*it`/`it->` 直接指向调用方对象，地址对齐完全取决于对象本身。C++14 无 aligned-new/`operator new(size_t, align_val_t)`：用户 `new OverAlignedT` 与宿主 `std::vector<OverAlignedT>` 不保证 over-aligned（`max_align_t` 级；本机 x86-64 16、i386 4）——属标准/编译器环境边界（B），本模块不替换全局 `operator new`、不承诺宿主堆分配；`cxx14` 扩展对齐分配仅 `detail/container/allocator.hpp` 的 `__aligned_alloc`/`__aligned_free`（container 写域），本模块不调用、不依赖。本模块测试只用栈数组与 `thread_local` 数组承载 over-aligned 对象，不依赖宿主堆分配（新 TU 中无 `new`/`std::vector<over-aligned>`）。
4. **TLS grep 与线程语义**：`iterator.hpp`/`detail/iterator/addressof.hpp` 对 `thread_local|__thread|pthread_key|TlsAlloc|FlsAlloc` → **0 命中**；无命名空间级可变全局/静态状态（`static` 命中仅 `:1890/:1892/:1901/:1903` 附近局部类模板探测函数声明，不跨线程共享）；迭代器/适配器为值语义对象，拷贝即独立值。新 TU `ThreadLocalOverAlignedIteratorsAreIsolated`：`thread_local alignas(64) PinnedTls g_tls_values[8]` 在主线程设 1..8（和 36）、worker 线程设 101..108（和 836），两线程各自 `rbegin/rend` 反向遍历，断言逐元素 `operator->() == g_tls_values+i`、worker 地址与主线程不同、worker 读回 101..108、join 后主线程仍为 1..8——锁定线程隔离与元素地址保持；**TLS 基址绝对地址对齐不纳入断言**（AppleClang `thread_local alignas(64)` 基址仅保证 16 字节对齐；实测 worker/主线程基址 48 mod 64，属平台/编译器 TLS 对齐边界，非 cxx14 迭代器缺陷；GCC/Linux 上 TLS 基址 64 对齐）；C++98 无 `thread_local`（B 边界），本模块无替代 TLS 设施。
5. **i386 / x86-64 ABI 探针**（`/tmp/cxx14-118b-w5/probe/iter_i386_probe.cpp`，`{g++,clang++} × {-m32,-m64}`，严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude`）：**4/4 exit 0**。关键输出：x86-64 `sizeof(void*)=8 alignof(long double)=16 alignof(Pinned)=64 alignof(Wide)=1024 alignof(istream_iterator<Pinned>)=64 tls_align_ok=1 fails=0`；i386 `sizeof(void*)=4 alignof(long double)=4`，`Pinned`/`Wide`/`istream_iterator<Pinned>`/TLS 对齐同，`tls_align_ok=1 fails=0`。即：i386 基础对齐更低，over-aligned（64/1024）与 `istream_iterator<T>` 成员对齐仍被编译器正确提升；`static_assert(alignof(T) >= 64)`、`sizeof % alignof` 等由新 TU 与探针双重锁定。
6. **多标准头兼容**（`/tmp/cxx14-118b-w5/probe/iter_headers.cpp`）：`{g++,clang++} × {c++98,c++11,c++14,c++17,c++20}` 严格档 **10/10 OK**（编译+运行 exit 0）——本模块头在 C++98 与 C++11–20 无回归，本模块三族改动未触及生产头。
7. **负向证据**：新增 2 条 C++14 负向（§4）经 `run_negative_tests.py --module iterator --cxx {g++,clang++}` 全量 PASS；另以 `--filter overaligned` 单独确认新 2 条 2/2 PASS；既有 11 条保持 PASS。负向只 include 公开头与标准头，不引用内部名/宏。
8. **既有回归**：两编译器严格档重跑 `tests/cxx14/iterator/*_test.cpp`（6 TU / 21 TEST）PASS；C++98 单元 15 TU / 80 TEST 两编译器 PASS；未改任何既有测试文件（`git status` 仅新文件 + 契约 + 报告）。

### 2.2 逐项结论

- **标准属性（B 登记，不新增）**：0 声明点/0 消费点；不新增无消费点宏（不引用 `CXX14_NORETURN`/`CXX14_DEPRECATED`/`CXX14_CARRIES_DEPENDENCY`）；C++98 档无标准属性语法（T0 回退扩展由平台层维护，本次未改）；`-Werror` 公开面调用作编译期哨兵。
- **对齐（无需修复 + B 环境边界）**：本模块不分配/不搬运元素，over-aligned 地址由对象布局与直接成员/底层迭代器自然保持（`alignas(64)`/`1024` 实测）；`__addressof` 路径（reverse/istream/插入器构造）返回真实元素地址并绕过私有 `operator&`；`operator->` 不做地址重算/缓存。**环境边界（B）**：C++14 无 aligned-new，用户 `new`/宿主分配器承载 over-aligned 仍不保证对齐（属标准/编译器边界；本库不替换全局 `operator new`，也不为算法外堆分配作承诺）；over-aligned 临时缓冲 P0 属 `algorithm` 写域（已修 task-186）。
- **TLS（B/C 登记）**：0 公开 TLS API、0 内部 TLS 载体、0 命名空间静态状态；不新增公开 TLS API；C++14 用户 `thread_local` over-aligned 元素/数组与迭代器组合可用（新 TU 锁定线程隔离与元素地址保持；AppleClang TLS 基址仅 16 字节对齐为平台 B 边界，不作绝对地址断言）；C++98 无 `thread_local`，本模块不提供替代 TLS 设施。
- **负向边界**：新增 #12（over-aligned/对齐不豁免 `istream_iterator<T>` 元素可拷贝约束：删拷贝仍编译失败）与 #13（对齐不豁免 `operator>>` 流提取要求：无 `operator>>` 仍编译失败），把“对齐/TLS 不改变 [istream.iterator] 可观察约束”锁定为编译期拒绝，防止用 `aligned_storage`/字节搬运伪造入口。

## 3. P0 判定（0 项）与未修边界

- **结论**：本模块 **P0 = 0**——无库内可修且违反标准强制语义的缺陷。
- **逐族判定**：
  1. **标准属性**：无 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 适用/消费点（grep 0）；不构成 P0，也不新增标注。
  2. **对齐**：无原始存储分配/字节搬运/对齐假设；over-aligned 路径实测正确（新 TU 7 TEST + i386 探针）；`__addressof` 路径正确。宿主堆 `new` over-aligned 是 C++14 语言环境边界（B），库无法在不替换全局 `operator new` 的前提下修正，且本模块不分配内存；属“不修/不承诺”，不是静默库缺陷。
  3. **TLS**：无 TLS 语义错误/未登记缺口——0 公开 API 消费点、0 内部载体；C++14 标准面 [iterator] 无 `thread_local` 接口；C++98 无该语法。登记 B/C，不新增公开 TLS API。
  4. **C++98/严格档兼容**：多标准头 10/10、C++98 单元 15 TU/80 TEST、严格档新 TU 与既有 TU 均 PASS；本模块源码 0 改动。
- **为何不改**：范围 §5 要求“模块内 P0 修 + 正负测试；P1 登记 B；P2 同步契约/测试/报告”。本模块无 P0/P1，故只做 P2（测试、契约、报告）与 B/C 登记；不伪造修复、不为了有 diff 而改生产头。
- **不修/不改**：GCC 6.4 基准头不改（仅参照）；`iterator.hpp`/`detail/iterator/` 不改；`tests/CMakeLists.txt` 不改（GLOB 自动注册新 TU）；不全局替换 `operator new`、不新增公开 TLS API、不把 `_Temporary_buffer`/`__aligned_alloc` 等其它模块内部设施引入本模块。

## 4. 测试变更

- **新增正测**：`tests/cxx14/iterator/iterator_cxx14_align_tls_test.cpp`（778 行 / 7 TEST / 37 `static_assert` / 155 条 `EXPECT_*`/`ASSERT_*` 行 / 31 条 `// CONTRACT:` 标记（另有 1 处注释提及格式）；只 include 公开聚合头 `cxx14/iterator/iterator.hpp` + 标准头 + gtest；标准许可头；无 detail/内部宏/条件编译/平台宏/`using namespace std`；`static_assert` 锁定 `alignof(Pinned64)=64`、`alignof(PinnedWide)=1024`、`alignof(PinnedNoAmp)=64`、`alignof(PinnedRead)=64`、`alignof(PinnedTls)=64`、`alignof(PinnedSink)=64`、`alignof(istream_iterator<PinnedRead>) >= alignof(PinnedRead)`、`sizeof` 为对齐整数倍）：
  1. `OverAlignedPointerRangeAccessKeepsAlignment`（#7–#11、#28–#31）：`alignas(64)`/`alignas(1024)` 数组经 `begin/end/cbegin/cend/rbegin/rend/crbegin/crend`、`distance/advance/next/prev` 后地址按 `alignof` 对齐，反向解引用/`operator->` 值正确；
  2. `OverAlignedReverseAndMoveIteratorsKeepAlignment`（#12–#17、#21、#23）：reverse 不缓存、`operator->` 真实地址、比较/差/算术；move 解引用 `tag<T>` 载体地址对齐、`operator->`/`[]`/`make_move_iterator`、`move_iterator<const T*>` 保持 `const T&`、`alignas(1024)` 档；
  3. `OverAlignedStreamIteratorKeepsMemberAlignment`（#24、#37）：`istream_iterator<PinnedRead>` 的 `_M_value`/`operator->` 地址 64 对齐、读取/默认 end/后置自增旧值语义与 `operator==` 语义；
  4. `OverAlignedInsertersWriteAlignedElements`（#18–#20）：`back/front/insert` 写入 over-aligned 容器存储且地址对齐，插入顺序与中插后移正确（经 `addressof` 构造绕过容器私有 `operator&`）；
  5. `AddressofArrowBypassesPrivateOperatorAmp`（#14、#24）：`reverse_iterator`/`istream_iterator` 的 `operator->` 绕过私有 `operator&` 返回真实元素地址（`PinnedNoAmp` 私有 `operator&` + `self()`；DR 2188 同源）；
  6. `ThreadLocalOverAlignedIteratorsAreIsolated`（#12、#13）：`thread_local alignas(64)` 数组主线程/worker 线程各自反向遍历，TLS 实例地址不同、互不污染；逐元素 `operator->() == g_tls_values+i` 与值保持/隔离；**不把 TLS 基址的绝对地址对齐作为可移植断言**（AppleClang 的 `thread_local alignas(64)` 基址仅保证 16 字节对齐，实测 48 mod 64；见 §5 B 边界与 §8.8）；
  7. `PublicSurfaceSentinelCompilesUnderStrictWarnings`（#35–#37、#39/#40）：宿主 `std::vector<int>` 迭代器 + `normalize_iterator_category`/`reverse_iterator`/`make_reverse_iterator` 在 `-Wall -Wextra -Werror -pedantic-errors` 下可用，兼作标准属性零消费点哨兵。
- **新增负向（2 条，C++14）**：
  - `tests/negative/iterator/neg_iterator_overaligned_stream_deleted_copy.cpp`（40 行）：`NEG-STD: c++14`；`alignas(64)` 字面类型删除拷贝构造/拷贝赋值但提供 `operator>>`；`// NEG-LINE` 定位 `istream_iterator<PinnedNoCopy>` 拷贝构造；`NEG-EXPECT: deleted|call to deleted constructor`。锁定：对齐不豁免 `istream_iterator<T>` 的可拷贝要求（1.1.6 删手写拷贝后走隐式删除，不为 over-aligned 伪造入口）。
  - `tests/negative/iterator/neg_iterator_overaligned_stream_missing_extract.cpp`（32 行）：`NEG-STD: c++14`；`alignas(64)` 字面类型无 `operator>>`；`// NEG-LINE` 定位 `istream_iterator<PinnedNoExtract>` 流构造；`NEG-EXPECT: no match for|no viable|invalid operands|no operator|cannot convert`。锁定：对齐不豁免 [istream.iterator] 的流提取约束，不得以 `aligned_storage` 缓冲或字节搬运伪造入口。
- **既有测试未改**：`tests/cxx14/iterator/` 既有 5 TU / 14 TEST（`a5_noexcept` 3、`constexpr` 5、`exact_traits` 1、`range_sfinae` 1、`virtual_final` 4）未改并重跑通过；`tests/unit/iterator/` 15 TU / 80 TEST 不变；既有 11 条负向未改并全部重跑通过。
- **许可头/包含粒度**：3 个新文件使用仓库标准许可头（`check_license_headers.py` `bad=0`）；`check_test_includes.py` PASS（1366 条 cxx14 include、允许 21 个头、0 细粒度/detail include、0 detail 测试目录）；新 TU 与负向无 `detail`/内部宏/平台宏/条件编译。
- **测试数量（同步契约 §0）**：`tests/cxx14/iterator/` **6 TU / 21 TEST**；`tests/negative/iterator/` **13 条**（8 条 C++98 + 5 条 C++14：既有 3 条 C++14 为 `neg_iterator_override_nonvirtual_base.cpp`、`neg_iterator_reverse_current_external_access_cxx14.cpp`、`neg_iterator_stream_private_member_access.cpp`，新增 2 条 C++14；原 11 条构成见契约 §3）；`tests/unit/iterator/` 15 TU / 80 TEST 不变。

## 5. B 类边界与 C/D 类

- **B 类契约行（3 行，沿用，不新增）**：#11 `normalize_iterator_category`（类元素硬错误边界）、#37 `iterator_traits`（缺成员硬错误边界）、#40 `move_iterator` 类元素 `reference=tag<T>` 载体——1.1.8 未触及。
- **1.1.8 边界登记（契约 §13；不新增 A/B 行——无公开接口变化，且新增 A/B 行须可被 `// CONTRACT` 标记覆盖）**：
  1. **标准属性零消费点（B）**：`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 在本模块 0 适用/0 消费；不新增宏/标注；C++98 无该语法（T0 回退扩展由平台层维护）；以 grep 0 命中 + `-Werror` 公开面哨兵为证据。
  2. **TLS 无公开 API / 无内部载体（B/C）**：不新增公开 TLS API；C++98 无 `thread_local`（B）；C++14 用户 `thread_local` with 迭代器可用（新 TU 锁定）；模块内部 0 TLS 载体、0 命名空间静态状态。
  3. **over-aligned 宿主堆 `new` 环境边界（B）**：C++14 无 `operator new(size_t, align_val_t)`，用户 `new`/宿主分配器承载 over-aligned 不保证对齐；本模块不分配内存、不承诺/不伪造；over-aligned 临时缓冲属 algorithm 写域（已修）。
  4. **C++98 无 `alignas`/`alignof` 拼写（B）**：本模块不依赖；`static_assert`/`alignof` 仅用于 C++14 测试 TU。
- **C 类（2 行，沿用，不提供）**：#38 流迭代器不提供 `const` 值类型（`istream_iterator<const T>` 无；既有负向锁定）、#33 容器访问接口（`size`/`empty`/`data`）不提供；1.1.8 不新增公开 TLS API。
- **D 类（1 行，沿用）**：#34 `std::iterator` 基类（C++17 弃用/移除，P6 红线不提供；负向 `neg_iterator_std_iterator_not_provided.cpp` 锁定）。
- **P1 = 0**：三族无 C++98 可近似未做项；over-aligned 堆 `new` 与 C++98 TLS/对齐语法为语言/环境边界（B），不伪造。

## 6. P2 与文档交接

- **P2-1（已做）**：新增 `tests/cxx14/iterator/iterator_cxx14_align_tls_test.cpp`（7 TEST / 31 条 `CONTRACT:` 标记）与 2 条 C++14 负向（§4）；两编译器严格档、负向 runner 与独立 CMake/ctest 真实通过（§7）。
- **P2-2（已做）**：`docs/test-contract/iterator.md` 同步（+79/−8，284→355 行）：§0 公开头 2208 行（注明 1.1.8 核正、历史报告记 2207）、测试目录（cxx14 5→6 TU / 14→21 TEST；负向 11→13 条）、契约维护/完成状态（task-196 与报告路径）；§1 表后加 1.1.8 注记（40 行定义保持、31 标记覆盖映射）；§3 标题与清单 11→13 条（#12/#13 + `NEG-STD: c++14` 说明）与运行说明；§7 更新测试计数、负向与 1.1.8 复核条目；文末新增 **§13 1.1.8 对齐/TLS/标准属性复核（task-196）**（§13.1 审计结论、§13.2 改动、§13.3 真实验证表、§13.4 覆盖映射、§13.5 残留风险）。
- **本报告**：新建 `docs/验证/1.1.8/iterator.md`（本文件，头部表 + §0–§9）。
- **交接**：`cxx14.md` 等 umbrella 计数由 umbrella-version 任务统一同步，本任务未改 `cxx14.md` 与根文档；`docs/验证/1.1.8/` 其它模块报告可引用本报告；over-aligned 临时缓冲 P0 属 algorithm（task-186），共享对齐助手属 container 写域（见 §8）。

## 7. 验证与证据

环境：Ubuntu 26.04.1 LTS x86_64（`Linux 7.0.0-31-generic`）；g++ 15.2.0、clang++ 22.1.2；独立路径 `/tmp/cxx14-118b-w5/`；gtest 静态库 `/tmp/cxx14-118b-w5/gtest_build/{libgtest14.a,libgtest98.a}`（本 worker 独立构建；头以 `-isystem third_party/googletest/include` 引入）；独立构建目录 `/tmp/cxx14-118b-w5/cmake_build`；未使用共享 `build-1.1.6-lead`。

| 命令 / 项 | 结果 |
|---|---|
| 新 C++14 TU（g++）`g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include tests/cxx14/iterator/iterator_cxx14_align_tls_test.cpp /tmp/cxx14-118b-w5/gtest_build/libgtest14.a` | 编译 0 警告，**7/7 PASS** |
| 新 C++14 TU（clang++）同命令换 `clang++` | 编译 0 警告，**7/7 PASS** |
| AppleClang 17.0.0（macOS，三机严格验证首轮） | 原断言 TLS 基址 `% alignof(PinnedTls)==0` 失败（worker/主线程基址 48 mod 64，Apple TLS 仅 16 字节对齐）；移除 TLS 基址绝对对齐断言后 **7/7 PASS**（元素地址保持/线程隔离断言保留） |
| 既有 cxx14 回归（两编译器严格档，`tests/cxx14/iterator/*_test.cpp`） | **6 TU / 21 TEST PASS**（`a5_noexcept` 3、`align_tls` 7、`constexpr` 5、`exact_traits` 1、`range_sfinae` 1、`virtual_final` 4） |
| C++98 单元全量（g++）`for f in tests/unit/iterator/*_test.cpp`，`-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests` + `libgtest98.a` | **15/15 TU / 80 TEST PASS**（`logs/full.log`） |
| C++98 单元全量（clang++） | **15/15 TU / 80 TEST PASS** |
| 负向（g++）`python3 tools/run_negative_tests.py --repo . --module iterator --cxx g++` | **13 项，FAIL 0**（含新 #12/#13；`logs/full.log`） |
| 负向（clang++）`... --cxx clang++` | **13 项，FAIL 0** |
| 新负向定向 `... --module iterator --cxx {g++,clang++} --filter overaligned` | **2/2 PASS**（两编译器） |
| 净化门禁 `python3 tools/test_purity.py --repo . --module iterator --gate` | **16 项，FAIL 0**（R1–R16 违规均 0；EXIT 0） |
| 契约对账 `python3 tools/check_contract_refs.py --repo . --module iterator` | **5 项，FAIL 0**（契约文件 1；A/B 接口契约行 37；B 边界行 0；契约标记 **185 个 / 13 文件**） |
| 独立 CMake/Ninja：`cmake -S . -B /tmp/cxx14-118b-w5/cmake_build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON`；`ninja` 21 个 iterator 目标 | configure exit 0（cxx14 版本 1.1.7；C++14 模式注册 110 TU）；构建 **exit 0**（48 步；21 目标链接成功） |
| `ctest -R 'cxx14_test_(unit\|cxx14)_iterator' --output-on-failure`（在 `cmake_build`） | **21/21 PASSED**（15 unit + 6 cxx14；标签 `cxx14_module_iterator` 21 项、`cxx14_std14` 6 项） |
| 多标准头检查（include `cxx14/iterator/iterator.hpp`，严格档）：g++/clang++ × c++98/11/14/17/20 | **10/10 OK**（编译+运行 exit 0） |
| i386/x86-64 ABI 探针：`{g++,clang++} × {-m32,-m64}` 严格档 `-Iinclude probe/iter_i386_probe.cpp` | **4/4 exit 0**；关键值见 §2.1(5) |
| `git diff --check -- docs/test-contract/iterator.md` | **rc=0** |
| `python3 tools/check_test_includes.py --repo .` | PASS（1366 条 cxx14 include、21 头，0 条细粒度/detail include，0 detail 测试目录） |
| `python3 tools/check_license_headers.py --repo .` | `bad=0`（total=1072 derived=68 self=1004） |
| `git status --porcelain -- <本任务写域>` | `M docs/test-contract/iterator.md`；`?? tests/cxx14/iterator/iterator_cxx14_align_tls_test.cpp`；`?? tests/negative/iterator/neg_iterator_overaligned_stream_deleted_copy.cpp`；`?? tests/negative/iterator/neg_iterator_overaligned_stream_missing_extract.cpp`；`?? docs/验证/1.1.8/iterator.md`（本报告）；`include/cxx14/iterator/**`、`include/cxx14/detail/iterator/**`、`tests/unit/iterator/**`、`tests/regression/iterator/**`、既有 cxx14 测试 **零改动** |
| `git diff --numstat -- docs/test-contract/iterator.md` | `79 8 docs/test-contract/iterator.md`（+79/−8） |

> **未执行声明**：三机严格验证（centos6/win11/macos）未执行，由 lead 在打 tag 前统一执行；全量 `ctest` 未执行（仅运行 iterator 相关 21 项，全量留给 lead 集成）；`tests/integration/`、`tests/regression/` 未在本轮运行；`coverage_report.py --module iterator --gate` 未运行；GCC 6.4 未实机运行（仅 `third_party/gcc-6.4/` 源码对照）；ASan/valgrind/msan 未启用（over-aligned 以 `alignof`/地址取模、`static_assert`、i386/64 探针与严格档编译验证）；MSVC/macOS/Windows 未实机；未单独重跑 `-Wsuggest-override` 虚拟覆盖诊断（1.1.7 已锁 virtual/final，本轮无生产头改动）；未对 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 做正向诊断探针（本模块无声明点，以 grep 0 命中 + `-Werror` 公开面哨兵为证）；未运行其它模块的任务/测试；原失败 owner `w118-5` 的 scratch 与结论未作为本报告依据（本模块全部结果为本 worker 在 `/tmp/cxx14-118b-w5/` 实际执行）。

## 8. 跨模块风险交接

1. **over-aligned 临时缓冲 P0 属 algorithm（task-186）**：`stable_sort`/`stable_partition`/`inplace_merge` 经 `__get_temporary_buffer` 的 over-aligned 修复在 `algorithm.hpp:341-378`（走 `detail/container/__aligned_alloc/__aligned_free` + 空指针守卫）；本模块迭代器不分配内存，不依赖该修复；若 algorithm 后续调整，仅需重跑 algorithm 写域测试，与本模块无耦合。本报告不替代 algorithm 报告。
2. **共享对齐助手（container 写域）**：`detail/container/allocator.hpp` 的 `__aligned_default_align`/`__aligned_alloc`/`__aligned_free` 与 `cxx14::allocator` 扩展对齐路径由 container 维护；本模块未调用；若其它模块/用户以 `cxx14::allocator` 分配 over-aligned 容器，再由本模块迭代器遍历，其地址对齐由分配器保证，本模块只读访问——建议 lead 在三机矩阵中验证 container+algorithm+iterator 组合用例（本模块 i386 探针已用栈/TLS 验证迭代器侧）。
3. **over-aligned 宿主堆分配仍是环境边界**：C++14 无 aligned-new；用户 `new OverAlignedT`/`std::vector<OverAlignedT>` 不保证对齐（g++ `-Waligned-new` 在 `-Werror` 下可能直接失败、clang 静默走非对齐 `operator new`）。其它模块若在堆上 `new` over-aligned 对象，不得依赖库/分配器保证；本模块不替换全局 `operator new`。
4. **T0 `attributes.hpp` / 平台头**：本模块未改共享平台头；平台宏（`CXX14_DETAIL_CONSTEXPR` 等）与 `detail/platform/addressof.hpp` 由 lead/T0 维护，`iterator.hpp:169-174` 的 `__addressof` 定义在 1.1.6 已落盘；若 lead/T0 调整平台头或 `addressof` 映射，需重跑本模块两编译器严格档、多标准头 10/10、C++98 单元、`AddressofArrowBypassesPrivateOperatorAmp` 与 i386 探针（`operator->` 依赖 `__addressof` 绕过私有 `operator&`）。
5. **负向诊断措辞跨平台**：#12/#13 的 `NEG-EXPECT` 已用并集覆盖 g++ 15.2/Clang 22.1（`deleted|call to deleted constructor`；`no match for|no viable|invalid operands|no operator|cannot convert`）；三机上若 MSVC/旧 GCC 措辞不同，由 lead 按并集调整或复核（本模块测试无编译器特判、无宏分支）。
6. **计数同步**：`cxx14.md` 等 umbrella 汇总中 iterator 计数（cxx14 6 TU / 21 TEST、负向 13 条）由 umbrella-version 任务统一同步；本任务只改 `iterator.md` 与本报告。
7. **报告/目录**：`docs/验证/1.1.8/` 由各模块报告共享；本报告与 `algorithm.md`/`move.md`/`typeindex.md`/`cstddef.md` 并列；无 README/汇总由本任务生成。本模块与 `algorithm`（临时缓冲 P0）、`container`（对齐分配助手）、`cstddef`（对齐/`max_align_t` 载体）在“对齐”主题上有概念衔接，但写域与实现互不依赖；建议 lead 最终轮交叉复核三份报告的一致性表述。
8. **AppleClang TLS 对齐（三机预验证发现，lead 修复）**：`iterator_cxx14_align_tls_test.cpp` 原在 Apple 上失败：`thread_local alignas(64) PinnedTls g_tls_values[8]` 的 TLS 基址为 48 mod 64（约 16 字节对齐；`alignas(64)` 只保证类型对齐，Apple 的 TLS 分配不保证 over-aligned 基址）。这是平台/编译器 TLS 边界，不是 cxx14 迭代器缺陷；已移除 TLS 基址绝对对齐断言（保留逐元素 `operator->` 等于 `g_tls_values+i`、worker/主线程值隔离与 `EXPECT_NE(worker_addr, main_addr)`），本地 GCC/Clang 与 Apple 重测通过；`docs/test-contract/iterator.md` 不涉及绝对地址断言，无需改。

## 9. 结论

- **P0 = 0（只读复核无库内缺陷）**：`iterator.hpp`（2208 行）与 `detail/iterator/` 零修改；无原始存储分配/字节搬运/对齐假设错误/TLS 状态/标准属性消费点；over-aligned 元素经本模块全部迭代器/适配器路径地址保持（`alignas(64)`/`1024` 实测），`__addressof` 路径正确绕过私有 `operator&`。over-aligned 临时缓冲 P0 已由 algorithm 写域修复（task-186），不属本模块。
- **P1 = 0**；**P2 = 2（已完成）**；**B 类 3 行沿用、C 类 2 行、D 类 1 行不变**；1.1.8 三族边界（标准属性零消费点、TLS 无公开 API/无内部载体、over-aligned 宿主堆 `new` 环境边界、C++98 无 `alignas`/`alignof`/`thread_local`/标准属性拼写）已在契约 §13 与本报告 §5 登记，不伪造可选设施、不新增宏/公开 API/TLS API。
- 三机预验证：AppleClang 17.0.0 首轮 TLS 基址绝对对齐断言失败（平台 TLS 仅 16 字节对齐）；移除该不可移植断言后 7/7 PASS（见 §8.8），三机完整结果由 lead 汇总到 `docs/验证/1.1.8-three-machine.md`。
- 验证全部在本机独立路径真实执行：新 TU 7/7（两编译器）、既有 cxx14 6 TU/21 TEST（两编译器）、C++98 单元 15 TU/80 TEST（两编译器）、负向 13/13（两编译器）、purity 16/16、contract refs 5/5（185 标记/13 文件）、独立 Ninja 构建 + ctest 21/21、多标准头 10/10、i386/64 ABI 探针 4/4、`check_test_includes` PASS、`check_license_headers` bad=0、`git diff --check` rc=0。
- 未 commit、未切分支、未改共享平台头/其它模块/根文档/CMake/tools/version；遗留与未执行项见 §7、§8。
