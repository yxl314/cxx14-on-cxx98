# cxx14 与 std 的能力对照表

按模块列出 `cxx14` 相对 C++14 `std` 的能力与边界。写法对照（怎么改写代码）见
[`cxx14兼容说明.md`](cxx14兼容说明.md)；逐条判定与测试证据见 [`test-contract/`](test-contract/)。

## 0. 阅读前提

| 判定 | 含义 | 交付方式 |
|---|---|---|
| **A** | 可等价实现 | 同名接口，语义一致 |
| **B** | 有边界实现 | 提供但带边界（元数/类型/平台/性能），头注释写明 |
| **C** | 不可诚实模拟 | **不提供**，负向测试固化「不存在」 |
| **D** | 废弃/移除 | **不提供**（P6 红线） |

五条前提：① 库只承诺 C++98，C++11+ 编译器可编译但拿不到 C++11 精确语义；
② 定长接口上限 0~8 元（变参模拟），超限编译失败；③ 移动语义用 `tag<T>` 载体，
跨 `std`/ABI 不承诺；④ 单一 `seq_cst` 原子政策；⑤ 未实测的平台/编译器组合未确认。

## 1. 17 模块总览

| 模块 | 主要 std 对应设施 | 判定 | 边界 / 不提供（摘要） |
|---|---|---|---|
| `type_traits` | `type_traits` 类别/变换/常量 | A + B | 类别/变换/常量 A；构造/赋值/析构、trivial、nothrow、`common_type`、`underlying_type`、属性判定为 B（无内建时保守近似、假阴性）；`_t`/`_v`/`is_final`/`is_null_pointer` C；`is_pod`/`result_of`/`has_trivial_*` D |
| `move` | `std::move`/`forward`/`swap`/`exchange` | B | `tag<T>`/`rvalue<T>` 载体；`move` 对平凡类型为 no-op；跨 std 容器只承诺拷贝；move-only 元素跨 std 编译失败 |
| `variadic` | 变参模板 / `index_sequence` | B | `typelist` 无元数上限；`construct`/`emplace`/工厂 0~8 元，第 9 元编译失败；`CXX14_TYPELIST` 含裸模板逗号需 typedef 中转 |
| `atomic` | `std::atomic` | B + C | `atomic<T>` 仅 bool/整型/指针 + `atomic_flag`，单一 seq_cst，`is_lock_free` 与后端一致；泛型 `atomic<T>`、`memory_order`、`_explicit`、`fence`、`kill_dependency` C；`atomic_init`/`ATOMIC_*_INIT`/volatile 原子 D |
| `smart_ptr` | `unique_ptr`/`shared_ptr`/`weak_ptr`/`make_*` | A + B | 接口 A；`make_*`/`allocate_shared` 0~8 元；`unique_ptr` 强异常安全（删除器/转换抛出时源不变）；`atomic_load/store(&sp)` 单一 seq_cst；`auto_ptr`、`unique()`、`get_temporary_buffer`、`raw_storage_iterator` D |
| `container` | 序列/关联/无序容器 + 配接器 | A + B | `emplace` 0~8 元；有状态 allocator 移动赋值按运行期相等性分派；透明比较器查找（仅有序容器）；`initializer_list` 构造 C；`vector<bool>::data()` 为忠实桩 `void data()` |
| `iterator` | `iterator_traits`、迭代器、`begin/end/next/prev` | A + B | 辅助函数 A；与宿主 std 迭代器正向互操作；反向（category tag 不能同属两套）为 B 类边界 |
| `algorithm` | 排序/堆/查找/修改序列/数值 | A | 同名算法；排序/堆/修改族经 `tag` 搬移，支持 move-only 元素；`random_shuffle` D；并行算法 C |
| `functional` | `function`/`bind`/`mem_fn`/`ref`/`hash` | A + B | `function` 无 SBO、可调用体堆分配、无 `operator==(nullptr_t)`；`bind` 0~8 元且类函数对象需 `result_type`；`mem_fn` 对象+实参合计 0~8；`result_of` D |
| `concurrency` | `thread`/mutex 四族/条件变量/future/async | A + B | 线程实参 0~8、按 INVOKE 语义；mutex 四族齐备（单线程退化不伪造超时）；`shared_timed_mutex`/`shared_lock`；泛型原子/弱序/`*_at_thread_exit` 族不提供 |
| `tuple` | `tuple`/`get`/`make_tuple`/`tie` | B | 0~8 元；转换构造用「恒非 explicit」近似 C++14 条件 explicit；`apply` C |
| `chrono` | `duration`/`time_point`/`ratio`/三钟 | A + B | 时长/时间点/比率 A；`system_clock` POSIX 为 µs（实现定义差异）；`steady_clock` 无单调源平台类型不存在（需 `CXX14_CHRONO_HAS_STEADY_CLOCK` 守卫）；UDL/日历/时区 C |
| `error` | `error_code`/`error_category`/`system_error`/`exception_ptr` | A + B | 接口 A；`exception_ptr` 经平台 EH ABI 分派（Itanium/MSVC/libc++abi）；`-fno-exceptions` 下非抛路径可用、`__throw_*` 退化 `abort()`、`exception_ptr`/`future` 不提供 |
| `bitset` | `std::bitset` | A | 位运算/字符串互转；`to_ullong` 溢出 `overflow_error` |
| `typeindex` | `std::type_index` | A + B | 委托宿主 `type_info`，`hash_code` 统一为 `name()` 字节哈希；内部链接类型跨 TU 可区分性由宿主 ABI 决定（B 类边界）；`-fno-rtti` 构造编译期拒绝 |
| `utility` | `pair`/`make_pair`/`index_sequence`/`exchange` | A + B | `pair` 支持 `piecewise_construct`；`index_sequence` 为惰性区间编码（O(1) 实例化深度）；`initializer_list` C |
| `memory` | `allocator`/`allocator_traits` 支撑层 | A | 与容器共用唯一实现（不重复定义）；`pointer_safety` 空操作语义 |
| 伞头 `cxx14` | `<cxx14/cxx14.hpp>` | A | 唯一推荐入口；两级公开面（伞头 → 模块聚合头 → 细头/detail），细头与 detail 不承诺兼容 |

## 2. 横向机制

| 机制 | std（C++11/14） | cxx14 实现 | 判定 |
|---|---|---|---|
| 移动 | 右值引用 + `std::move` | `tag<T>` 显式标记 + `rvalue<T>` 持有载体 + `move()` 语法糖（载体就地存储，无额外堆分配） | B |
| 完美转发 | 引用折叠 | `fwd/forward` 单跳保类别（tag→tag，左值→`const T&`） | B |
| 变参 | 参数包 | 0~8 元定长特化（宏生成），9+ 编译失败 | B |
| 对齐存储 | `alignas`/`alignof` | 对齐桶 1/2/4/8/16/32/64/128/256，>256 实例化期拒绝；move 载体/控制块/hashtable 节点共用 | B |
| 异常 | `exception_ptr` | 唯一公共壳 + 平台 ABI 原语分派；无 EH ABI 平台不提供 | B |
| 并发下限 | C++11 线程/原子 | pthread / winpthreads / 单线程退化三后端，同一 API | B |
| 内存模型 | 6 种序 | 单一 seq_cst | C |
| 时间精度 | `steady_clock` | POSIX `CLOCK_MONOTONIC`；无单调源不提供（fail-fast，不拿墙钟冒充） | B |

## 3. 已知差异速查

| 差异 | 影响 | 处置 |
|---|---|---|
| 定长上限 0~8 元 | 超过 8 个实参/元素的接口不可用 | 负向测试固化；拆分为多次调用 |
| `move(x)` 对平凡类型是拷贝 | 行为与 `std::move` 不同（源不变） | 记录在 `move` 契约；语义无副作用 |
| `const A&` 转发 | 拷贝次数与 std 不同 | `variadic` 契约 §1 |
| `type_index` 内部链接类型跨 TU | 判等与否由宿主 ABI 决定（与宿主 `std::type_index` 一致） | 跨 TU 用外部链接类型 |
| POSIX `system_clock` 精度 µs | 微秒以下计时不可分辨 | 用 `steady_clock` |
| `vector<bool>::data()` 为 `void data()` | GCC 源忠实桩，不可读取 | 记录在 `container` 契约 |
| `-fno-exceptions` | `exception_ptr`/`future`/`nested_exception` 不提供 | 非抛路径可用，`#error` 明确拒绝 |
| `-fno-rtti` | `type_index` 构造编译期拒绝、`get_deleter` 返回 0 | 显式失败，不静默坏语义 |
| 混合标准编译 | 不承诺（库头零标准分支，任何 `-std` 同一份 C++98 实现） | 单一标准编译 |

## 4. 平台与编译器

| 平台 | 线程/锁 | 时钟 | 关键要求 |
|---|---|---|---|
| Linux（glibc） | pthread | `gettimeofday` + `clock_gettime(CLOCK_MONOTONIC)` | 8 字节原子在 i386 无 RMW 目标需 `-latomic`（CMake 自动探测） |
| Windows / MSVC | 原生线程 | `GetSystemTimeAsFileTime` + QPC | `/utf-8 /EHsc /std:c++14`（CMake 已传播 `/utf-8`） |
| Windows / MSYS2-MinGW | winpthreads | 同上 | 并发测试走 win32-emulation 单列，不计公开矩阵 |
| macOS / AppleClang | pthread | `gettimeofday` + `clock_gettime` | `exception_ptr` 需 `-lc++abi`（CMake 自动链接） |
| 单线程退化（`CXX14_GTHREAD_SINGLE`） | 无系统线程 | `time()` 秒级 | `steady_clock` 不提供；timed mutex 族仍提供 |

编译器：GCC ≥ 4.4.7、Clang、MSVC 19.5x、AppleClang；CMake ≥ 2.8.12。
「未实测」= 未确认，不以推导替代实测；SKIP 只表示未测，不得作为通过依据。

## 5. 判定规模与维护

- 17 个公开模块 + 伞头；公开 CTest 用例覆盖 17 模块，另有集成测试、负向用例（必须编译失败）、
  oracle 双标准差分（C++98 实现 vs C++14 `std` 逐项对拍）。
- 逐模块 A/B/C/D 明细与证据锚点在 [`test-contract/`](test-contract/) 各模块契约；
  本表只做摘要，两者冲突时以契约为准。
- 维护约定：新增/调整能力必须同时更新契约（判定 + 证据）与本表；C/D 类新增负向用例，
  B 类在实现处写明边界；不得以「近似」冒充 A 类。
