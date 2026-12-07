# R2 缺陷狩猎报告 · smart_ptr 模块

> 任务：task-16 / 猎手 hunter-smartptr / Round-2 blind hunt
> 模块范围：`src/include/cxx14/smart_ptr/**`、`src/tests/unit/smart_ptr/**` 所覆盖的
> `unique_ptr` / `shared_ptr` / `weak_ptr` / `enable_shared_from_this` / `bad_weak_ptr` /
> 工厂（make_shared/allocate_shared/make_unique）/ 原子自由函数。
> 依据：`docs/round2-hunting-spec.md`（唯一判定口径）、`docs/test-contract/smart_ptr.md`。
> 盲猎：**未读** `第五轮bug审查.md`、`reports/` 历史结论；未修改产品源码与既有测试。
> 实验代码与证据：`hunt-reports/smart_ptr/`（本报告同目录）。

## 结论（B 计数）

| 分类 | 数量 | 编号 |
|---|---|---|
| **B1 背离 std（运行期）** | **1**（P1） | R2-smart_ptr-001 |
| B2 接口缺失 | 0（另登记 1 项观察项 OBS-1，按"纯编译期差异不记"口径未计入） | — |
| B3 行为有误 | 0 | — |

**最严重一条（P1，已即时上报 lead）**：`cxx14::make_shared<T>(arg)` 在「单实参、且该实参可
隐式转换为 `T`」的路径上，先在栈上构造 `T(arg)` 临时对象、再**拷贝构造**进控制块；
`std::make_shared` 是严格**就地构造**（0 次拷贝）。对「自有裸资源 + 隐式浅拷贝」的常见类型，
临时对象析构即释放资源，控制块内副本悬空 → `heap-use-after-free` / `double free`；
对拷贝构造可抛的类型 → std 成功而 cxx14 抛异常（运行结果不同）。

---

## 缺陷清单

### R2-smart_ptr-001（P1）

- **现象**：`make_shared<T>(arg)`（单实参、`arg` 可隐式转换为 `T`）在 cxx14 下多调用一次
  `T` 的拷贝构造函数：先构造栈上临时 `T(arg)`，再拷贝进 inplace 控制块；
  `std::make_shared` 只就地构造一次、不调用拷贝构造。导致
  （a）浅拷贝所有权的类型 UAF/double-free（P1）；
  （b）拷贝构造有副作用的类型可观察计数不同（B1）；
  （c）拷贝构造抛异常时 std 成功、cxx14 抛（运行结果不同）；
  （d）不可拷贝但可构造类型：std 编译通过、cxx14 编译失败（见 OBS-1）。
  同一问题经 `allocate_shared<T>(std::allocator<T>(), arg)` 亦可复现（m4）。
  根因定位（不作为交付要求）：cxx14 的 `std::allocator` 是 C++98 形态，`construct` 只有
  `construct(pointer, const T&)`；`allocator_traits` 的 1 元钩子探测判真后调用该钩子，
  走「`int`→`const T&` 需先造临时 `T` 再拷贝」；std C++14 的 `std::allocator::construct`
  为变参就地构造。
- **最小复现**（完整可编译，`hunt-reports/smart_ptr/repro_p1_doublefree.cpp`）：
  ```cpp
  #include <cstdio>
  #if defined(USE_CXX14)
  #include <cxx14/smart_ptr/smart_ptr.hpp>
  namespace sp = cxx14;
  #else
  #include <memory>
  namespace sp = std;
  #endif
  struct Owning {
    char* p;
    Owning(int n) { p = new char[n]; p[0] = 'A'; }
    ~Owning() { delete[] p; }        // 隐式拷贝构造：两个对象共享 p
  };
  int main() {
    sp::shared_ptr<Owning> q = sp::make_shared<Owning>(8);
    q->p[0] = 'Q';
    std::printf("alive=%c\n", q->p[0]);
    return 0;
  }
  ```
- **复现命令**（本机 ubuntu26 / g++ 15.2.0；`$INC=.../on_cxx98/src/include`）：
  ```bash
  # std 参考侧（同一份代码，仅宏不同）
  g++ -std=c++14 -O2 repro_p1_doublefree.cpp -o /tmp/rp_std && /tmp/rp_std
  # cxx14 侧（ASan）
  g++ -std=c++98 -DUSE_CXX14 -I $INC -g -O1 -fsanitize=address \
      repro_p1_doublefree.cpp -o /tmp/rp_cxx && /tmp/rp_cxx
  # cxx14 侧（无 sanitizer，干净构建亦可观察）
  g++ -std=c++98 -DUSE_CXX14 -I $INC -O2 repro_p1_doublefree.cpp -o /tmp/rp_cxx_plain && /tmp/rp_cxx_plain
  ```
  注：本机存在 `libtr_inject64.so` 预加载，ASan 需 `export ASAN_OPTIONS=verify_asan_link_order=0`。
- **实际输出（cxx14）**：
  - ASan：`ERROR: AddressSanitizer: heap-use-after-free ... WRITE of size 1 ...`
    `freed by thread T0 here: ... in operator delete[](void*) ... in Owning::~Owning() ...`
    `cxx14::detail::container::__alloc_construct_dispatch1<...>::_S_do ...`
    `cxx14::_Sp_counted_ptr_inplace<...>::_Sp_counted_ptr_inplace<int>`（完整见
    `evidence_doublefree.txt`）
  - 无 sanitizer：`free(): double free detected in tcache 2`，进程 SIGABRT（rc=134）
- **std 输出（g++ -std=c++14，同一份代码）**：
  ```
  alive=Q
  rc=0
  ```
- **分类**：B1（背离 std；同时构成契约 S14「就地构造」声明与实现不符）
- **契约是否已声明**：**未声明**。`docs/test-contract/smart_ptr.md` §1 S14 明确写
  「单次分配（inplace 控制块）；`use_count==1`；元素构造抛异常时分配回滚」，
  实现多一次拷贝构造与「inplace」不符；§2「不进差分的已知差异」4 条均未涵盖此差异。
- **可观察差分（非崩溃形态，便于复核）**：`probe_makeshared_copy.cpp`（同目录）
  ```text
  # std:                                  # cxx14:
  m1.ctor_calls=1                         m1.ctor_calls=1
  m1.copy_calls=0                         m1.copy_calls=1        <-- 多 1 次拷贝构造
  m1.dtor_calls=1                         m1.dtor_calls=2
  m3.ok_val=3                             m3.threw=1             <-- std 成功，cxx14 抛
  m4.copy_calls=0  (allocate_shared)      m4.copy_calls=1
  ```
  证据文件：`evidence_makeshared_copy.txt`；半差分 `probe_makeshared_copy_std.out` /
  `probe_makeshared_copy_cxx.out`。
- **跨平台复核**：gcc 4.4.7（centos6）/ gcc 5.4.0（ubuntu16）/ gcc 15.2.0（本机）
  三个编译器、64-bit 与 `-m32` 下 `probe_makeshared_copy` 的 cxx14 输出**逐字节一致**
  （均 `m1.copy_calls=1`、`m3.threw=1`），说明非单一编译器/ABI 偶发。

### 同一根因的附带现象（并入 R2-smart_ptr-001 证据，不另计条数）

| # | 现象 | std C++14 | cxx14 | 性质 |
|---|---|---|---|---|
| A | 拷贝构造有计数副作用 | 0 次 | 1 次 | B1 运行期可观察 |
| B | 拷贝构造抛异常（`probe_makeshared_copy` m3） | 构造成功 | 抛异常 | B1 运行结果不同 |
| C | `allocate_shared<T>(std::allocator<T>(), arg)` | 0 次拷贝 | 1 次拷贝 | 同根因 |
| D | 自定义「C++98 形态 construct 钩子」分配器 | 同样临时+拷贝 | 同样临时+拷贝 | **两侧一致，非缺陷** |
| E | 不可拷贝但可构造类型（OBS-1） | 编译并运行 | 编译失败 | 纯编译期 |

---

## 观察项（未计入 B 计数）

### OBS-1（B2 候选；纯编译期，按规范 §0「仅编译期差异不记」未计入）

- **现象**：`make_shared<NoCopy>(4)`，其中 `NoCopy(int)` 公有、拷贝构造私有（C++98 常用
  "不可拷贝"惯用法）：`std::make_shared` 就地构造可编译运行；cxx14 编译失败：
  ```
  cxx14/detail/container/allocator.hpp:251: 错误: 'NoCopy::NoCopy(const NoCopy&)' 是私有的
  在此上下文中  (__gnu_cxx::new_allocator<_Tp>::construct(pointer, const _Tp&))
  required from ... __alloc_construct_dispatch1<..., true>::_S_do ...
  required from ... __alloc_construct_ops<...>::construct ... _Sp_counted_ptr_inplace ...
  required from ... make_shared(const _A1&)  (shared_ptr.hpp:837)
  ```
  与 R2-smart_ptr-001 同根因：C++98 的 `__alloc_has_construct1` 用 `sizeof` 探测
  `a.construct(p, arg)`，而 C++03 的访问检查不参与 SFINAE → 探测判真、随后硬错误。
  `make_unique<NoCopy>(4)` 两侧均正常（不经 allocator 钩子）。
- **复现**：`hunt-reports/smart_ptr/probe_makeshared_nocopy.cpp`
  ```bash
  g++ -std=c++14 -O2 probe_makeshared_nocopy.cpp -o /tmp/nc_std && /tmp/nc_std   # nocopy_ok=1
  g++ -std=c++98 -DUSE_CXX14 -I $INC probe_makeshared_nocopy.cpp -o /tmp/nc_cxx  # 编译失败
  ```
  证据：`evidence_nocopy.txt`（gcc 4.4.7 同失败）。
- **分类说明**：若按"B2 应提供的接口缺失"口径可记为 B2；但按本任务纪律「纯编译期差异不记」
  与规范 §0「仅编译期差异不算」，且其根因含 C++98 访问检查不参与 SFINAE 的语言限制成分，
  故只登记为观察项，**不计入 B1/B2/B3**。

---

## 覆盖矩阵（测了什么、怎么测、结论）

方法：**同一份 C++98 可编译探针源码**，用 `-DUSE_CXX14` 切换命名空间/移动载体
（`std` ↔ `cxx14`、`std::move` ↔ `cxx14::move`），分别以 `g++ -std=c++98` 与
`g++ -std=c++14` 编译，运行期逐行 diff；配合 ASan/UBSan/LSan、TSan、`-m32`、
老编译器（gcc 4.4.7 / 5.4.0）交叉复核。共 **13 个逐值差分探针、约 450 条可观察断言**
（另加并发/循环引用/对齐 3 个专项探针）。

| 探针文件 | 覆盖面 | 断言数 | 结论 |
|---|---|---|---|
| `probe_unique_ptr.cpp` | 默认/裸指针/自定义删除器/空指针不调删除器/移动构造移动赋值/自移动赋值/release/reset/swap/get_deleter/6 比较+nullptr 两侧+跨型/派生→基转换移动（含 MI 基址偏移）/数组形态/make_unique 0~3 元与数组/make_unique 抛异常回滚/reference deleter/operator*/->/default_delete 转换/void+函数指针删除器 | 69 | 全部一致 |
| `probe_shared_ptr.cpp` | 默认/裸指针/复制移动计数/自定义删除器/get_deleter 匹配与不匹配/nullptr_t+删除器不调用/`T[]` delete[]/别名构造(含空别名)/别名存活/make_shared/弱引用计数/lock/expired/esft(raw+make_shared+const)/bad_weak_ptr/weak→shared 抛/循环用 weak 打断/owner_before+owner_less/casts/比较/跨型比较/MI 基址转换/unique_ptr 互操作(reset 系列/swap/自赋值)/`shared_ptr<void>`/弱引用控制块生存期/weak swap-reset-assign/hash/less/make_shared 0 元/抛异常回滚 | 142 | 除 R2-smart_ptr-001 的 `s10.copy_ctor_calls` 外全部一致 |
| `probe_atomic.cpp` | `atomic_is_lock_free`/load(计数+1)/store(旧值释放)/exchange/compare_exchange strong+weak 成功失败与 expected 更新/owner 等价 + 别名空指针 CAS/空指针 CAS/weak 交互 | 31 | 全部一致 |
| `probe_concurrency.cpp` | 8 线程反复复制/析构共享控制块（最后持有者析构恰 1 次）/weak lock/expired 与 drop 竞态/原子自由函数并发（load/store/exchange/CAS）/weak 复制并发；**TSan 0 race** | 14 | 一致、0 race |
| `probe_allocator.cpp` | `allocate_shared` 分配器 allocate/deallocate/construct/destroy 钩子各 1 次/element ctor 抛 → 回滚无泄漏/allocate 抛 bad_alloc/`shared_ptr(ptr,d,A)`/3 元 reset/2 元 dispatch | 20 | 全部一致（与自定义 C++98 钩子分配器组合下 std 同行为） |
| `probe_arities.cpp` | make_shared/allocate_shared/make_unique **0~8 元**（5~8 元为宏生成新增档）取值/use_count/分配次数；`ref/cref` 解包到可变左值 | 25 | 全部一致 |
| `probe_mi_esft.cpp` | esft 作为非首基类（基址偏移）/首基类 + make_shared/别名到成员（get/owner/删除器可见）/weak 由别名 shared 构造再 lock/owner_before 三控制块反称+传递/owner_less shared+weak/`shared_ptr<Base>` MI 偏移/`dynamic_pointer_cast` 跨 MI 基/`const_pointer_cast`/unique_ptr 引用删除器→shared/派生→基转换/weak 转换 | 45 | 全部一致 |
| `probe_unique_more.cpp` | `unique_ptr<void,D>`/引用删除器 move-assign-swap/get_deleter/删除器可转换的转换移动/`int[]`→`const int[]` 转换移动/make_unique 拷贝计数=0/`make_unique<T[]>(0)`/`reset(release())` 自重置/`u = 0` | 27 | 全部一致 |
| `probe_misc.cpp` | allocate_shared 的 get_deleter 可见性/3 元构造 get_deleter/const 转换/`shared_ptr<int[]>` 数组与 `const int[]`、`void` 转换/空指针 owner_before/自 swap/原子 load 保留别名指针/`shared_ptr<void>` 原子/is_lock_free/const weak/unique_ptr 数组 reset | 33 | 全部一致 |
| `probe_exception.cpp` | 分配失败异常安全：`shared_ptr(raw)` 控制块分配失败→删除裸对象；`shared_ptr(unique_ptr)` 失败→unique_ptr 仍持有、不泄漏；make_shared 单次分配失败→无构造无泄漏；`shared_ptr(raw,d,A)` 分配器失败→删除器恰 1 次；LSan 0 泄漏 | 16 | 全部一致、0 泄漏 |
| `probe_const_nd.cpp` | `make_shared<const T>` / `make_unique<const T>` / 非默认构造删除器（move/assign/swap/reset/release）/unique_ptr→shared_path | 15 | 全部一致（探针内 1 处主动 release 未 delete 为两侧同款，非库泄漏） |
| `probe_alias_empty.cpp` | 别名空指针（`get()==0` 但 owner 存活）：bool/use_count/weak expired/lock/shared(weak)/owner_before/owner 释放后 | 16 | 全部一致 |
| `probe_cycle.cpp` | 共享环泄漏（预期）/weak 打断环无泄漏/esft 自环 | — | LSan 两侧同款：共享环 3 direct leaks、weak 打断 0 leak、dtor=2 |

### 与 std C++14 运行期差分结果汇总
- 除 **R2-smart_ptr-001**（`make_shared`/`allocate_shared(default allocator)` 单实参隐式转换
  多一次拷贝构造）外，其余全部探针 **cxx14 输出与 std C++14 输出逐行完全一致**。

### 动态工具（全部实测）
| 工具 | 对象 | 结果 |
|---|---|---|
| ASan + LSan | 上述全部探针（cxx14 与 std 各一份） | 除 R2-001 复现外 **0 error / 0 非预期 leak**；`probe_cycle` 共享环为 C++14 预期泄漏（std 同为 3 direct leaks，weak 打断后 0） |
| UBSan | `probe_align_fp.cpp` 等 | 无 cxx14 新增 UB（对 64/128 字节 over-aligned 类型：cxx14 的 aligned 分配路径给出**对齐正确**的地址；std C++14 因 over-aligned new 非 C++14 特性反而 misalign。该差异是本库扩展优势，且 std C++14 不保证，不算缺陷） |
| TSan | `probe_concurrency.cpp`（本机 gcc 15.2 + `-fsanitize=thread`） | **0 data race**；计数/析构各恰 1 次；已用已知 racy 程序验证 TSan 正常工作 |
| `-m32` | unique_ptr/shared_ptr/atomic/makeshared_copy/mi_esft/allocator/arities/misc/exception/unique_more（10 个探针） | cxx14 与 std C++14 **逐行一致**（含 `shared_ptr<void>`；契约 §7 R4 已知边界未在本次探针中触发差异） |
| 老编译器 | **gcc 4.4.7（centos6）、gcc 5.4.0（ubuntu16）、gcc 15.2.0（本机）** | 三个编译器 cxx14 侧输出**逐字节一致**（unique_ptr/atomic/shared_ptr/makeshared_copy/mi_esft/allocator/arities/misc/exception/unique_more 共 10 个探针，`-O2`）；ubuntu16 上 std 参考侧在 unique_ptr/atomic/makeshared_copy 上一致（其 libstdc++ 5.4 在 `-std=c++14` 下无 `shared_ptr<T[]>`，属 std 侧版本限制，cxx14 侧该扩展正常） |

### 明确判定"非缺陷"的项（避免误记）
1. **C++98 语言限制类**：`tag<T>` 载体移动、`make_*(ref/cref)` 之外的 `std::ref` 形态、
   无变参模板（9 元起不提供）、无 `noexcept`（删除器抛异常时 std 直接 terminate、cxx14 可传播
   ——契约 §0 B 类已声明"无 noexcept，用文档化异常保证替代"，不算）。
2. **纯编译期差异**：跨类型 `shared_ptr<B1> == shared_ptr<B2>`（MI 两个不相关基类）两侧都
   编译失败；`unique_ptr<Derived[]> → unique_ptr<Base[]>` 两侧都拒绝；`weak_ptr` 无别名构造
   两侧都不提供；`reset(nullptr, D)` 两侧都不接受（均用 `(int*)0`）。**均不计**。
3. **契约声明 C/D**：`memory_order`/`*_explicit`/volatile 原子形态、`shared_ptr::unique()`、
   `auto_ptr`、`weak_from_this` 等未测/不测（契约 §0 C/D）。
4. **已知环境边界**：`shared_ptr<T[]>` 在 C++14 标准中属 C++17（libstdc++ 扩展），本库契约
   §S2 已声明提供并走 `delete[]`（本次实测 `delete[]` 语义正确），按契约不算缺陷。
5. **循环引用泄漏**：C++14 标准语义即泄漏；实测 std 与 cxx14 同为 3 direct leaks，weak 打断后
   0 leak，行为等价，不算缺陷（已按要求说明）。

---

## 未解决项 / 限制

1. **未做全量产品测试回归**（狩猎阶段只读、只跑实测探针）；本报告结论基于 12 个探针 + 产品
   既有 21 TU 已由基线保证全绿，未重复跑 ctest。
2. **fancy pointer（自定义 `pointer`）**：按契约 §7 有界支持，未纳入差分（与契约一致）。
3. **`-fno-rtti` 下 `get_deleter` 返回 0**：契约声明边界，未测。
4. **`__shared_ptr` / `_S_single/_S_mutex` 锁策略内部接口（契约 B 组）**：仅经由公开
   `shared_ptr` 路径间接覆盖，未对内部三档锁策略做逐档差分（属实现细节，非 std 语义）。
5. **Windows/MSVC**：本轮未在 win11 上复核（按任务分工留给矩阵任务）；Linux 三编译器 +
   32 位口径结论一致。
6. 本机 ASan 需 `ASAN_OPTIONS=verify_asan_link_order=0`（宿主预加载
   `/opt/.trld/lib/libtr_inject64.so` 所致），非库问题，复现时需注意。

---

## 证据文件清单（本目录 `hunt-reports/smart_ptr/`）

- 探针源码：`probe_unique_ptr.cpp`、`probe_shared_ptr.cpp`、`probe_atomic.cpp`、
  `probe_concurrency.cpp`、`probe_allocator.cpp`、`probe_arities.cpp`、`probe_mi_esft.cpp`、
  `probe_unique_more.cpp`、`probe_misc.cpp`、`probe_exception.cpp`、`probe_const_nd.cpp`、
  `probe_alias_empty.cpp`、`probe_makeshared_copy.cpp`、`probe_makeshared_doublefree.cpp`、
  `probe_makeshared_nocopy.cpp`、`probe_align_fp.cpp`、`probe_cycle.cpp`
- **P1 最小复现**：`repro_p1_doublefree.cpp`（及 `df_plain_cxx`/`df_plain_std` 二进制）
- 差分脚本：`run_diff.sh`（本机 cxx14↔std 双编译+diff）、`remote_run.sh`（远端）
- 证据文本：`evidence_makeshared_copy.txt`、`evidence_doublefree.txt`、`evidence_nocopy.txt`
- 逐探针运行产物：`<probe>_cxx.out` / `<probe>_std.out` / `<probe>.diff` 等
