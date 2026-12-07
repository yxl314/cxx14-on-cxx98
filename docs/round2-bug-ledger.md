# Round-2 缺陷裁决台账（交付物）

> 由 lead 在 2026-12-07 Round-2 狩猎收口时维护：19 个模块盲猎报告 → lead 独立复核 →
> 分类（B1 背离 std / B2 接口缺失 / B3 行为有误）→ 修复或登记。
> 修复冻结 commit：`ac0080c`（feat/r2-integration）；最终主线：`r2-final-main`。
> 本文件为 `reports/R2-BUG-LEDGER.md` 的入库副本。

# R2 Bug Ledger（Round-2 狩猎裁决台账）

> lead 维护。裁决口径：docs/round2-hunting-spec.md（B1 背离 std / B2 接口缺失 / B3 行为有误；语言限制与纯编译期差异不算）。
> 状态：`待复核` → `CONFIRMED`（lead 独立复现）→ `FIXED`（修复+回归）/ `WONTFIX`（契约/语言限制/环境）。

## 1. 裁决记录

| ID | 模块 | 严重度 | 分类 | 摘要 | 猎手 | lead 复核 | 状态 |
|---|---|---|---|---|---|---|---|
| R2-SP-001 | smart_ptr | P1 | B1/B3 | `make_shared<T>(x)` 单实参隐式转换路径：cxx14 经 allocator C++98 `construct(pointer, const T&)` 先造临时再拷贝，临时析构释放资源 → 控制块内悬空（heap-use-after-free / double-free）；std C++14 严格就地构造 0 次拷贝。契约 S14 声明"单次分配(inplace)"，未声明该差异 | hunter-smartptr | **CONFIRMED**（lead 独立 ASan 复现：`-std=c++98 -fsanitize=address -static-libasan` → heap-use-after-free，栈落在 `allocator.hpp:820 __alloc_construct_dispatch1<...,true>::_S_do`；std 侧正常） | **FIXED（fix/r2-smartptr `57cbbe6`，待集成复核）** |

### R2-SP-001 复现（lead 独立复现，2026-12-07 10:2x）

```text
struct Owning { char* p; Owning(int n){p=new char[n];} ~Owning(){delete[] p;} };
cxx14::shared_ptr<Owning> q = cxx14::make_shared<Owning>(8);
q->p[0] = 'Q';   // cxx14: heap-use-after-free；std: 正常
```

- cxx14: `g++ -std=c++98 -DUSE_CXX14 -I src/include -fsanitize=address -static-libasan adj.cpp` → ASan UAF
- std:   `g++ -std=c++14 -fsanitize=address -static-libasan adj.cpp` → 正常输出
- 根因方向：`detail/container/allocator.hpp` 的 1 元 construct 分派对"可隐式转换的实参"选择 allocator `construct(pointer, const T&)` 钩子，导致临时对象+拷贝；修复方向是让默认 allocator 具备 C++14 语义的"直接构造"模板 construct（或 make_shared 路径对默认 allocator 直接 placement-new 构造实参）。
- 影响面：`make_shared`/`allocate_shared` 单实参且实参可隐式转 T；普通可拷贝类型多一次拷贝（P2）；拷贝构造抛异常时行为与 std 不同；不可拷贝但可构造类型编译失败（B2 候选）。

## 2. 待裁决清单

- R2-HUNT-concurrency.md（早期失败 agent 留下的部分报告，需复核其有效性）
- 其余模块报告待猎手提交。

## 3. 修复批次规划（裁决后）

- 修复分支：`fix/r2-<module>`，每个缺陷一个最小补丁 + 回归测试（tests/unit/<module>/）。
- 门禁：局部 `ctest -R <module>` + 相关负向；A 类修复需 lead 独立复核。
- 合并策略：全部 A 类修复 → feat/r2-integration → 六机矩阵 → honor main。

## 4. R2-SP-001 修复记录

- 分支/提交：`fix/r2-smartptr` / `57cbbe6`（worktree `~/桌面/tmp/cxx14-local/wt-fix-smartptr`）
- 改动：`detail/container/allocator.hpp` new_allocator 增加 1 元模板 construct（就地构造，C++14 std::allocator 语义）；新增回归测试 `shared_ptr_bug_makeshared_implicit_conv_test.cpp`。
- 验证：本 worktree 全量构建 0 warning；`ctest -R 'smart_ptr|container|memory|allocator'` 87/87 PASS；
  ASan 最小复现由 heap-use-after-free → 与 std 一致；
  老编译器实测 gcc 4.4.7（centos6）、gcc 5.4（ubuntu16）、clang 3.4.2（centos6）、clang 3.8（ubuntu16）copy=0 与 std 一致。
- 待办：集成后六机矩阵复核；契约 docs/test-contract/smart_ptr.md 补记该修复与边界。

## 5. smart_ptr 狩猎终评（hunter-smartptr，task-16）

- 结果：B1=1（即 R2-SP-001，已修）、B2=0、B3=0；另 OBS-1（make_shared<NoCopy> 私有拷贝构造 std 可编译、cxx14 编译失败，B2 候选）。
- **OBS-1 核验**：R2-SP-001 修复后，`make_shared<NoCopy>(7)`（NoCopy(int) + 私有拷贝）在 cxx14 侧已可编译运行（v=7），与 std 一致 → 随 R2-SP-001 一并解决，无需单列。
- 覆盖证据：13 个差分探针 ~450 断言 + 并发/循环/对齐专项；ASan/LSan 0 error、TSan 0 race、UBSan 无新增 UB；gcc4.4.7/5.4/15.2 与 -m32 逐行一致。
- 报告：hunt-reports/R2-HUNT-smart_ptr.md（17 探针 + evidence）。未解决：win11/MSVC 留矩阵任务。

## 6. atomic 狩猎终评（hunter-atomic2，task-5）

- 结果：**B1=0，B2=0，B3=0**（未发现可复现运行期缺陷）。
- 覆盖面：逐值双标准差分 752 项 × 12 类型/指针/flag/自由函数、随机算子序列 41000 行（11 配置输出 md5 与 std 相同）、并发 8 类场景 × 3 后端 × 三机 × 64/32 位、TSan 0 race、ASan/UBSan 0 UB；A 类接口齐全、C/D 负向 14/14 PASS、现有单测 16/16 ×3 build。
- 最接近项：`-m32 + FORCE_SYNC + 8 字节` 时 is_lock_free()=false 而 ATOMIC_LLONG_LOCK_FREE=2 —— 契约已声明（B4 边界），实现一致，不计缺陷。
- 平台限制登记：ubuntu16 gcc5.4 TSan 不建模 __atomic_test_and_set/clear（std::atomic_flag 同样报 race，非库缺陷）。

## 7. container 顺序容器狩猎终评（hunter-seq，task-9）

| ID | 级别 | 分类 | 裁决 | 状态 |
|---|---|---|---|---|
| R2-CONTAINER-SEQ-001 | P2 | B2 | **CONFIRMED**：lead 独立复现——`deque<std::string>` 的 `deque(n,v)` 等在 g++15/clang22/g++4.4.7 均报 `_Destroy`/`__uninitialized_*` ADL 歧义（deque.hpp 内部调用未限定，std 类型的关联命名空间把 libstdc++ 同名内部设施拉进候选集）；std 正常。8 个常用操作受影响，现代宿主上 `deque<std 类型>` 基本不可用 | **FIXED（fix/r2-container-seq，见 §7.1）** |
| R2-CONTAINER-SEQ-002 | P2 | B3 | **WONTFIX（已登记 B 类边界）**：POC-CA=true 且实例不等时序列容器拷贝赋值不传播分配器。`docs/第五轮处理报告.md §4.5` 明确登记"POC-CA 仅无序容器按它分派"为既有设计（B 类不硬修）；本库保持旧实例且 mismatch=0 无 UB。建议契约 container-sequences.md 补登记该边界（文档缺口，非新缺陷） | WONTFIX/登记 |
| R2-CONTAINER-SEQ-003 | P3 | B3 | **WONTFIX（已知实现偏差）**：容器 allocator_traits 的 `select_on_container_copy_construction` 固定走"..."兜底返回原分配器（allocator.hpp:1127-1132 源码注释明确标注"cxx14 适配…非 GCC 原文"），忽略钩子；同库 detail/memory traits 有正确探测。P3、罕见用法，按已知偏差登记；契约补记 | WONTFIX/登记 |

### 7.1 R2-CONTAINER-SEQ-001 修复记录

- 分支：`fix/r2-container-seq`（worktree `~/桌面/tmp/cxx14-local/wt-fix-container-seq`）
- 改动：`deque.hpp` 中 __deque_detail 内部对 `_Destroy` 与 `__uninitialized_*` 的 13 处非限定调用全部限定为 `__deque_detail::`，关闭 ADL；语义不变。
- 回归：新增 `container_deque_std_element_adl_test.cpp`（std::string / std::pair / std::vector 元素的 8 个曾失败操作，编译+运行断言）。
- 验证：g++15/clang22 编译运行通过；待本 worktree 全量构建 + container 组测试。

## 8. bitset 狩猎终评（hunter-bitset，task-6）

- 结果：**B1=0，B2=0，B3=0**。约 2.2 万行输出逐字节 std 差分（本机 gcc15 LP64/ILP32、clang22、ubuntu16 gcc5.4、centos6 gcc4.4.7，含 -m32、-O0/O2/O3、ASan/UBSan/LSan、valgrind、_GLIBCXX_DEBUG）diff 全 0。
- 观察（不计缺陷）：无 putback streambuf 的 operator>> 本库符合 C++14 标准文本而 libstdc++ 偏离；`_Find_next((size_t)-1)` 与契约 #54 文字表述有出入（与 std 同行为，建议改契约文字）。

## 9. concurrency 狩猎终评（hunter-concurrency3，task-8）

| ID | 级别 | 分类 | lead 裁决 | 状态 |
|---|---|---|---|---|
| R2-CONCURRENCY-001 | P2 | B1 | **CONFIRMED**：lead 独立复现（g++15：cxx14 `state n=0 / copies=4` vs std `n=1 / copies=0`）。`call_once` 的可调用对象按值保存并执行副本（mutex.hpp `_Call0::_M_f`），而基线参考 GCC 6.4 已应用 DR2442（`std::__invoke(std::forward<_Callable>(__f),...)`，左值不拷贝）→ 对 functor 自身状态的修改对调用方不可见、每次调用多拷贝（拷贝副作用/异常可观察）。P2，非 A 类（无崩溃/死锁/UB），修复需重构 call_once 0..8 元存储语义（中等风险），**本轮按裁决记录不修**，入台账待 v8.2 处理 | CONFIRMED / fix-deferred |
| R2-CONCURRENCY-002 | P3 | B2 | **CONFIRMED（记录）**：`call_once(flag, &T::m, obj_lvalue, 42)`（对象左值+右值实参混合）编译失败；std 合法、C++98 可表达（需混合重载组）。契约仅声明 `&t` 指针形态；P3 罕见形态 | CONFIRMED / fix-deferred |

- 观察项（不计缺陷）：`shared_lock::unlock` 未持锁错误码 cxx14/ubuntu16 std/GCC6.4 参考均为 `resource_deadlock_would_occur(35)`，仅本机 GCC15 新 std 为 `operation_not_permitted(1)` → 与项目参考等价，记录不跟随新版。
- 覆盖：cv/mutex/4 种锁/unique_lock/shared_lock/lock()/try_lock/future/promise/packaged_task/async/thread 死亡测试/cv_any/notify_all_at_thread_exit；本机 std 差分逐行相同（除上述 2 条）；TSan 7 探针 0 race、ASan+UBSan 8 探针 0 error；centos6 g++4.4.7 9 探针一致、ubuntu16 g++5.4 cxx↔std 一致。

## 10. chrono / 关联容器 狩猎终评

### chrono（hunter-chrono，task-7）
- **B1=0 / B2=0 / B3=0**。覆盖 164 手工差分 + 490 随机 duration + 220 ratio 大数 + 54 边界 + 接口面 11 项，4 机 9 配置（本机 g++15 -O0/O2/O3/-m32/ASan+UBSan、ubuntu16 gcc5.4/clang3.8、centos6 gcc4.4.7+参考 g++9、win11 MSYS2 g++/MSVC14.51）全部与 std C++14 逐值一致；另补测 MSVC Win32 后端（FILETIME/QPC）：纪元差 0ms、20 万次 0 倒退。
- 仅 3 处契约 #56 已声明 B 类平台精度边界（gettimeofday µs、MSVC FILETIME ~1ms、MSVC system_clock duration 100ns vs 本库 nanoseconds），语义/纪元/往返一致 → 不计缺陷。
- 报告：hunt-reports/R2-HUNT-chrono.md。

### container-associative（hunter-assoc2，task-10）
- **B1=0 / B2=0 / B3=0**。本机 gcc15 差分 22 项逐字节相同；随机操作序列 14,006 条观测一致；centos6 gcc4.4.7、ubuntu16 gcc5.4、clang22、-m32 输出 sha256 与本机基准一致；ASan+UBSan+LSan 0 报告。
- 观察不计缺陷：self tag move 赋值 cxx14 安全 no-op（std valid-but-unspecified，契约已声明）；max_size/max_bucket_count 实现定义差异；rehash(n>max) 抛 bad_alloc 与宿主 std 相同；set::value_compare typedef 属纯编译期；契约已声明 tag/透明查找/allocator 近似。
- 报告：hunt-reports/R2-HUNT-container-associative.md。

## 11. iterator 狩猎终评（hunter-iterator2，task-13）

- **B1=0 / B2=0 / B3=0**。397 条差分断言行 cxx14(-std=c++98) 与 std(-std=c++14) 逐行相同（含最优路径操作计次、宿主 std tag 互操作、vector<bool> 代理 reverse/move、4 种流迭代器状态机、插入迭代器异常安全、多维/volatile 数组与 valarray range access）；ASan+UBSan 全绿、-m32 与 64 位逐行同、centos6 gcc4.4.7 / ubuntu16 gcc5.4 逐行同。
- 5 项契约已声明 B 类边界（如 std 算法作用于 cxx14 迭代器编译失败）探针实测一致，不计。报告：hunt-reports/R2-HUNT-iterator.md。

## 12. functional 狩猎终评（hunter-functional，task-12）

| ID | 级别 | 分类 | lead 裁决 | 状态 |
|---|---|---|---|---|
| R2-FUNCTIONAL-002 | P2 | B2 | **CONFIRMED**（lead 独立复现：`call_const(cxx14::bind<int>(F()))` → `no match for call to (const _Bind_result<int, F()>) ()`；std 同行合法）。`bind<R>` 的 `_Bind_result` 缺 const operator()（0~8 元全缺），而契约 §1 #29/#30 明确声明"const operator() 同基类"→ 实现不符。虽表现为编译失败，但属"应提供接口缺失"（C++98 可表达、契约要求），按 B2 计，非"纯编译期差异"豁免项 | CONFIRMED / fix-deferred（0~8 元补 const 重载，工作量中等） |
| R2-FUNCTIONAL-001 | P3 | B3 | **CONFIRMED**（lead 独立复现：`bind(o, arr)()` cxx14 输出 200（const int* 重载）vs std 100（int* 重载））。bind 绑定非 const 数组左值时 decay 为 `const T*`（bind.hpp 用 `decay<const _B0&>` 共 48 处），std 为 `T*`；契约 §1 #28 只声明"绑定实参 decay"未写数组细节 | CONFIRMED / fix-deferred（需区分 const/non-const 数组重载组，风险中） |
| DOC-001 | - | 文档 | 契约 §1 #51/#53 与 §2 #6/§8 #6 对 PMD 弱结果类型自相矛盾；实测实现与 §1 及 std 一致 → 需修订 §2/§8 过期文案（文档缺陷，不计产品 bug） | 待文档批次修 |

- 其余：17 个 std 差分探针 + 空态/异常/自赋值/PMF/PMD/多重继承/ref/bind 0~8/嵌套/hash，ASan+UBSan+LSan 0 报告、-m32、clang22、centos6 gcc4.4.7、ubuntu16 gcc5.4 逐行一致；只记上述 2 条 + 1 文档缺陷。P1 无。
- 报告：hunt-reports/R2-HUNT-functional.md。

## 13. memory 狩猎终评（hunter-memory，task-14）

| ID | 级别 | 分类 | lead 裁决 | 状态 |
|---|---|---|---|---|
| R2-memory-001 | P2 | B1/B2 | **CONFIRMED**（lead 独立复现：只提供 `construct(T*, T&)` 非 const 钩子的合法 C++14 分配器，`allocator_traits<A>::construct(a,p,x)` 硬编译错误 `binding reference ... discards qualifiers`，栈在 `allocator.hpp:1010 __alloc_construct_dispatch1<...,true>::_S_do`）。根因：钩子探测用非 const 左值（判"有钩子"），分派却把实参折叠成 `const _A1&`；同时存在 const/non-const 重载时命中错误重载（std nonconst=1/const=0 vs cxx14 nonconst=0/const=1）。契约 #21 只声明"优先调用钩子"，未声明钩子必须 const 引用 | CONFIRMED / fix-deferred（需把 1 元分派的形参按实参 cv 转发，风险中） |
| R2-memory-002 | P3 | B2 | **CONFIRMED（记录）**：`pointer_traits<P>::rebind` 对"类模板指针、有 element_type、无嵌套 rebind<U>::other"缺 std 的 `__replace_first_arg` 回退 → 硬编译错误；契约 K3 只覆盖"无 element_type"形态，未完全声明 | CONFIRMED / fix-deferred |

- 其余：7 组双标准差分 + over-aligned 专有探针；6 编译器（g++15.2/5.4/4.4.7、clang22/3.8/3.4）× x86-64/-m32 输出逐字节一致；ASan+UBSan+LSan 0 报告；_GLIBCXX_DEBUG 0 断言。K1/K2/K3、align 非 2 幂、pointer_safety 载体差异按契约复核为非缺陷。P1 无。
- 报告：hunt-reports/R2-HUNT-memory.md。

## 14. tuple 狩猎终评（hunter-tuple，task-17）

| ID | 级别 | 分类 | lead 裁决 | 状态 |
|---|---|---|---|---|
| R2-TUPLE-001 | **P1** | B1 | **CONFIRMED**（lead 独立复现：`tuple<tuple<int&> > t(a),u(b); t.swap(u);` → cxx14 `a=2 b=2`（丢值）vs std `a=2 b=1`；2/3 层嵌套同样复现）。根因：`_Tuple_impl::_M_swap` 的单元素交换对"有 tag 移动构造"的元素一律用 tag 三交换，嵌套 `tuple<int&>` 的 tag 赋值写穿引用 → 两个 referent 变成同一值；std 用 `using std::swap; swap(head1,head2)` 命中 tuple 的逐元素 swap。修复：`tuple_swap_impl` 增加"有成员 swap"分派并优先于 tag 三交换 | **FIXED（fix/r2-tuple，见 §14.1）** |
| R2-TUPLE-002 | P3 | B3 | CONFIRMED（记录）：`tuple<pair<int,int>>` 的 swap 在 cxx14 编译失败（adl_swap 里 std::swap vs cxx14::swap 二义），std 正常 | CONFIRMED / fix-deferred |

### 14.1 R2-TUPLE-001 修复记录

- 分支：`fix/r2-tuple`（worktree `~/桌面/tmp/cxx14-local/wt-fix-tuple`）
- 改动：`tuple.hpp` detail::tuple_swap_impl 增加 `tuple_has_member_swap` 探测（逗号表达式 + sizeof 探测，void 返回值安全），
  分派顺序改为：有成员 swap（且可移动/不可移动均）→ `a.swap(b)`；否则 tag 移动类型 → `swap_one`；否则 ADL/std::swap。
- 回归：`tuple_bug_nested_ref_swap_test.cpp`（2 层/混合/3 层嵌套引用、unique_ptr 元素、普通值 tuple）。
- 验证：lead 差分探针 A–E 全部与 std C++14 逐行一致；待本 worktree 全量构建 + ctest。

## 15. error 狩猎终评（hunter-error，task-11）

| ID | 级别 | 分类 | lead 裁决 | 状态 |
|---|---|---|---|---|
| R2-error-001 | P2（若 Windows DLL 在支持面内可考虑 P1） | B1 | **CONFIRMED（记录）**：`generic_category()/system_category()` 的 inline+函数局部 static 单例在跨 DSO/DLL 边界不保证唯一（`-fvisibility=hidden`、`-Wl,-Bsymbolic`、MSVC /MT 或 /MD 的 DLL+EXE 下），而 `error_category::operator==` 按对象地址比较 → `error_code`/`error_condition` 与 errc 的等价判定静默变 false；std 同场景 true。契约 error.md #20/#24 声明 A 类单例身份，未声明跨模块 B 边界。修复需把单例改为跨模块稳定的符号/地址比较口径（中高工作量），**本轮按裁决记录不修** | CONFIRMED / fix-deferred |
| DOC-002 | - | 文档 | 契约 §7 BUG-ERROR-009 描述已过期（源码已修，实测与 std 一致）→ 文档批次更新 | 待文档批次 |

- 其余：5 主机 8 组合（g++15.2/clang22+libc++、g++5.4、g++4.4.7、Apple clang17、MSVC14.51）exception_ptr/nested/error_code/condition/category/system_error 全量差分逐行一致；ASan/UBSan/并发压测、-m32、跨线程、-fno-exceptions、CXX14_HAS_ITANIUM_EH=0 回退均验证。P1 无。
- 报告：hunt-reports/R2-HUNT-error.md。

## 16. tuple 补充裁决（hunter-tuple 完整报告）

| ID | 级别 | 分类 | 裁决 | 状态 |
|---|---|---|---|---|
| R2-TUPLE-002 | P3 | B3 | CONFIRMED（记录）：const/volatile 空元素不做 EBO，`sizeof(tuple<const E,int>)` cxx14=8 vs std=4；契约行 22 布局/EBO 声明 A 类（仅 MSVC K4 例外）→ 实现与契约不符。C++98 继承 const 空类不可行，需 wrapper 方案（中高风险） | CONFIRMED / fix-deferred |
| R2-TUPLE-003 | P3 | B2 | `tuple<pair<int,int>>` 元素 swap 编译二义（adl_swap 内 std::swap vs cxx14::swap），std 正常 | CONFIRMED / fix-deferred |
| R2-TUPLE-004 | P3 | B2 | tuple_cat 不支持 pair/array 源（std C++14 支持） | CONFIRMED / fix-deferred |
| R2-TUPLE-005 | P3 | B2 | tuple<> 缺 tag 移动构造（std 可移动空 tuple） | CONFIRMED / fix-deferred |
| R2-TUPLE-006 | P3 | B3 | 转换拷贝构造恒 explicit，std 合法 copy-init 失败 | CONFIRMED / fix-deferred |

## 17. algorithm / typeindex 狩猎终评

### algorithm（hunter-algorithm，task-4）
- **B1=0 / B2=0 / B3=0**（运行期口径）。11 探针约 45.2 万行差分输出 cxx14(-std=c++98) vs std(-std=c++14) 逐值一致（partition 元素排列顺序标准未指定，划分点一致）；本机 gcc15.2/clang22、centos6 gcc4.4.7/clang3.4.2、ubuntu16 gcc5.4/clang3.8、-m32、ASan+UBSan 全 clean。
- 待裁决候选（编译期可用性，不计 B）：`vector<bool>` 位代理迭代器使 10 个算法（reverse/sort/stable_sort/partition/unique/rotate/swap_ranges/remove/next_permutation/iter_swap）编译失败；C++98 std::vector<bool> 同场景可编译。契约把 iter_swap 与 vector<bool> 迭代器都标 A 但组合未登记 → 记录为已知边界候选。
- 文档问题 D-1..D-7（行数/TU 数/覆盖率行号/mutation 行号/表述冲突）→ 文档批次处理。

### typeindex（hunter-typeindex，task-18）
- **B1=0 / B2=0 / B3=0**。std 差分 1424 项 0 mismatch；同进程 std vs cxx14 552 项全等（hash 数值除外）；跨 TU / 跨 .so / 内部链接 / -fno-rtti / 混合标准 TU / TSan / valgrind / -m32 / 老编译器全绿；hash_code 数值差异与内部链接判等行为均契约已声明。

## 18. type_traits P1 候选裁决（hunter-traits 中途上报，lead 已复核）

**候选**：`is_convertible/is_constructible` 在"无内建"老编译器路径上对"目标类私有/保护转换构造、私有转换运算符、歧义转换"硬编译错误（不是返回值）。契约 §2.2/§7 #10 明文"假阳性优先、绝不硬错误"。

**lead 独立复核**：centos6 g++4.4.7 复现 `错误：'P::P(int)'是私有的`（type_traits.hpp:2027）。确认属实。

**裁决：不计 B（语言限制边界），但需契约修订。** 理由：
1. 表现为**纯编译期硬错误**，round2-hunting-spec §0 明确"仅编译期差异（报错文本、SFINAE 形状、decltype 结果）不算"。
2. 根因是 C++98 语言限制：**访问控制检查不参与替换失败**（C++11 起才有 SFINAE 友好访问检查）；私有转换构造/运算符/歧义转换的探测在无编译器内建（GCC 4.4–12 老档、clang<3.4 档）时无法在不硬错误的前提下实现——同期 TR1/boost 实现同样硬错。C++14 std 能返回 false 是因为其编译器有 `__is_convertible` 内建。
3. 契约"绝不硬错误"承诺过宽 → 应在 `docs/test-contract/type_traits.md` 补登记"无内建档的访问控制/歧义转换探测为硬错误（C++98 语言限制）"边界（文档批次）。

记录：B3 候选 → WONTFIX（语言限制）；契约/兼容说明补边界。其余类型萃取项（alignment_of i386 P4 等）待 hunter 完整报告。

## 19. utility / variadic / type_traits 终评（补充）

### utility（hunter-utility，task-20）
| ID | 级别 | 分类 | lead 裁决 | 状态 |
|---|---|---|---|---|
| R2-UTILITY-001 | **P1** | B1 | **CONFIRMED**（lead 独立复现 `pair<pair<int&,int&>,int>::swap`：cxx14 a=3 b=4 **c=3 d=4** vs std a=3 b=4 **c=1 d=2**；move-only 元素 pair 旧实现不可 swap）。根因：旧 pair::swap 用"去引用类型三拷贝"，元素本身非引用但内含引用时临时量成别名；且不感知 tag 移动 | **FIXED（fix/r2-pair-swap 39bdefa，已并入 feat/r2-integration）** |
| R2-UTILITY-002 | P2 | B1 | 同族：pair::swap 不感知 tag 移动（拷贝抛/tag 移动不抛类型 std 不抛、本库抛；move-only 编译失败）。随 R2-UTILITY-001 一并修复（新增成员 swap/tag 三交换分派） | **FIXED（同上）** |

- 其余 pair 构造/赋值/比较/get/tuple 接口/make_pair/exchange/integer_sequence/tag/piecewise 差分全一致；ASan/UBSan/LSan clean；4 编译 + -m32 复现稳定。契约行13"三拷贝实现"字样被 hunter 判未声明，lead 同意按 P1 修（std 语义为准）。

### variadic（hunter-variadic，task-21）
- **B1=0 / B2=0 / B3=0**。construct/typelist/宏/集成全量差分 IDENTICAL（0 mismatch）；0 warning；模板深度断点与契约一致。
- 待裁决候选 OBS-3（未计）：typelist 的 tuple_size/contains/index_of::value 类内初始化无 out-of-class 定义，ODR-use（取地址/绑 const&）在 C++98 链接失败；std 正常。按 spec §0「仅编译期差异不算」未计入 → lead 裁决：**记录为 B2 候选/fix-deferred**（契约 #3/#7/#9 未声明；修复为给这些静态成员补命名空间作用域定义，低风险）。

### type_traits（hunter-traits，task-19）
| ID | 级别 | 分类 | lead 裁决 | 状态 |
|---|---|---|---|---|
| R2-type_traits-001 | P2 | B3 | **CONFIRMED**：i386（-m32）上 `alignment_of<抽象类>`/`alignment_of<const 抽象类>`/`aligned_union<Len,抽象类>` 硬编译错误（`alignof_abi<Abstract>::probe` 含抽象类型成员），std -m32 返回 4；x86_64 正常 8。契约 B32/B33 未排除抽象类。修复方向：i386 探针按 `__is_abstract(T)` 分派到 `__alignof__(T)` 回退 | CONFIRMED / fix-deferred |
| R2-type_traits-002 | - | - | is_convertible/is_constructible 无内建档对私有/保护转换、歧义转换硬错误（已单列 §18 裁决：C++98 语言限制，不计 B，契约补边界） | WONTFIX（语言限制） |

- 其余：135 类型×24 判定、is_convertible 500 对、construct/assign 0~8 元、alignment 94 类型、common_type、integral_constant ODR 全量差分；本机/centos6/ubuntu16 × x64/m32 除上述外 0 diff。P4 线索核查：i386 alignment_of<double>=4 与本库/现代 std 一致，旧 libstdc++ 参考值 8 是参考侧偏差，无缺陷。
- 报告：hunt-reports/R2-HUNT-type_traits.md。

## 20. 伞头/跨模块终评（hunter-umbrella，task-22）—— 19/19 狩猎完成

- 运行期：**B1=0 / B3=0 / P1=0**；20 组跨模块组合差分与 std C++14 逐值一致；ASan/UBSan/LSan/TSan 全净；伞头自足性/宏卫生/与宿主 std 头双向共存/ODR 全过。
- B2 候选（均为编译期可观察，按 spec §0 未计入）：
  1. **R2-UMBRELLA-001（P2/B2）**：`iter_swap/reverse/rotate/swap_ranges/remove/unique/partition/sort/stable_sort` 作用于 `cxx14::vector<bool>` 位迭代器硬编译失败；std C++98/C++14 均可用（libstdc++ 在 std 内提供按值 swap(_Bit_reference,_Bit_reference) 的 ADL 重载，C++98 可表达）。契约 algorithm #101 iter_swap 判 A、container-sequences #48/#49 判 A，未声明交叉面 → 与 algorithm 猎手独立发现重合（互相印证）。裁决：CONFIRMED / fix-deferred（需在 cxx14 提供位代理 swap 重载，涉及算法 ADL 面）。
  2. GCC 4.4.7 上 `function<…shared_ptr…> ← bind/mem_fn` 编译期缺口（老编译器弱结果类型边界；记录）。
- 报告：hunt-reports/R2-HUNT-cxx14-umbrella.md。

## 21. Round-2 狩猎总结（19/19 完成）

- 19 个模块任务全部完成（task-4..22），报告均在 hunt-reports/R2-HUNT-*.md。
- **P1（A 类）确认并修复 3 条**：R2-SP-001（make_shared 隐式转换 UAF）、R2-TUPLE-001（嵌套引用 tuple swap 丢值）、R2-UTILITY-001/002（pair 嵌套引用 swap 丢值 + tag 移动缺失）。
- **P2 确认并修复 1 条**：R2-CONTAINER-SEQ-001（deque<std 类型> ADL 编译失败）。
- P2/P3 确认记录未修：concurrency-001/002、memory-001/002、functional-001/002、error-001、type_traits-001、tuple-002..006、umbrella-001、variadic OBS-3 等（均为 P2/P3，按裁决不属 A 类修复范围）。
- 语言限制/WONTFIX：type_traits 私有转换硬错误（C++98 访问检查）、若干契约已声明 B/C/D 边界；文档缺陷 DOC-001/002 + 契约口径不一致 4 处 → 文档批次处理。

## 22. 最终矩阵前新增 P1/阻断项（win11 MSVC，2026-12-07 12:15）

| ID | 级别 | 分类 | 裁决 | 状态 |
|---|---|---|---|---|
| R2-WIN-001 | 阻断项（MSVC 8 组稳定 FAIL） | B1/B3 | **CONFIRMED**（win-matrix 在 win11 实测：`unit_atomic_atomic_backend_lock_test` 在 MSVC 8 组 pass=270/fail=1/skip=4；最小探针 cl /std:c++14 + `-DCXX14_FORCE_LOCK_BACKEND` → ATOMIC_*_LOCK_FREE=2、is_lock_free()=0）。根因：41d72db 为修 MSVC 宏重定义改为先 `#include <atomic>`，宿主无条件定义宏 → 后续 `#ifndef` 保护跳过，FORCE_LOCK 后端下宏不反映后端。 | **FIXED（fix/r2-atomic-msvc 0cb8805，已并入 feat/r2-integration，冻结 SHA=ac0080c）** |

- 修法：MSVC 分支在包含宿主 `<atomic>` 后、仅当 `CXX14_FORCE_LOCK_BACKEND` 时 undef 10 个 ATOMIC_*_LOCK_FREE，让 `#ifndef` 用锁后端 fallback=0 重建；默认 MSVC 后端/GCC/Clang 路径不变。
- 验证：本地全量（gcc）335/335 PASS、0 warning；MSVC 由 win11 最终矩阵实测确认。

## 23. 最终冻结与矩阵口径

- **最终冻结 SHA：`ac0080c`**（feat/r2-integration；含 4 个 P1 修复 + 1 个 P2 修复 + 门禁修复 + 2 份交付文档）。
- 单组 total = **279**（275 基线 + 4 个 R2 回归测试：deque ADL、make_shared 隐式转换、tuple 嵌套引用 swap、pair 嵌套引用 swap）。
- 六机矩阵组数：Linux 4 机 × 16 = 64；macOS clang64 × 4；win11 24（gcc/clang/msvc × 32/64 × 4）+ phase2 11×24。
- 验收：Linux/macOS pass=279/fail=0/skip=0；win11 MinGW 279/0/0、MSVC 275/0/4（4 条 FORCE_SYNC 平台排除，已登记）。
