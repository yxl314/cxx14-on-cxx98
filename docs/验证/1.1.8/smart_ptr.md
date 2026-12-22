# 1.1.8 smart_ptr 模块审查报告（标准属性 / 对齐 / TLS）

> 任务：task-199（1.1.8 标准属性 / 对齐 / TLS 审查 worker，承接 1.1.7 接口属性复核 task-164）。
> 仓库：`/home/wpx/桌面/tmp/cxx14-111-base`，分支 `ver118/integration`（工作区含 lead 与其它 worker 的未提交改动，本任务只动 smart_ptr 写域）。工作 worker：`w118b-4`。日期：2026-12-22。
> 基准：`third_party/gcc-6.4/`（`include/c++/6/` 与 `reference/bits/`、`src/`）；宿主 libstdc++（GCC 15.2.0）只作 C++14 标准强制可观察语义的补充对拍；实现定义项锁 GCC 6.4。
> 输入：`接口属性审查范围.md` §5、`docs/1.1.8计划书.md`、`docs/铁面测试规范.md`、`tests/cxx14/README.md`、`docs/test-contract/smart_ptr.md`、`docs/验证/1.1.7/smart_ptr.md`“9 节”格式基线。

## 0. 结论摘要

| 面 | P0 数 | 结论 |
|---|---|---|
| 标准属性（`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`） | 1 | 公开面无消费点（B 类登记）；内部 `__throw_bad_weak_ptr` 缺 `CXX14_NORETURN` 且 `-fno-exceptions` 下硬错 → **P0-1 已修** |
| 对齐（allocator/align/pointer_traits/unique_ptr/shared_ptr/aligned_storage/operator new） | 0 | `unique_ptr` 删除器存储、`shared_ptr` 控制块、`make_shared`/`allocate_shared` 在 1..256 桶内全部满足 `alignof`；`>256` 桶硬失败与 `make_unique` 超对齐属 B 边界（跨模块/标准限制） |
| TLS（thread_local 公开 API 缺口、内部 TLS 载体） | 0 | 公开面无 `thread_local` API、实现无内部 TLS 载体（B 类登记）；用户侧 `thread_local cxx14::shared_ptr/weak_ptr/unique_ptr` 每线程独立与析构已锁 |
| 异常规范 / `-fno-exceptions` 可移植性 | 1 | `_M_init_ptr`/`_M_init_deleter` 的 `try/catch` 未以 `CXX14_COMPILER_HAS_EXCEPTIONS` 守卫，`-fno-exceptions` 下硬错 → **P0-2 已修** |

- **P0 = 2**，均在 `include/cxx14/smart_ptr/shared_ptr_base.hpp` 一个文件（+36/-3 行；2363 行）；公开面 0 语义变更、0 新公开名字、0 新宏。
- **正向测试**：新增 `tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_align_tls_test.cpp`（946 行 / 3 suite / 6 TEST / 197 `EXPECT_*` / 42 `ASSERT_*` / 27 `static_assert` / 69 条 `CONTRACT:` 标记，覆盖契约 41 行：A1–A5、S1–S21、U1–U4/U6–U14/U16/U18）；g++ 15.2.0 与 clang++ 22.1.2 严格档各 **6/6 PASS**。
- **负向**：新增 4 条（NEG-29…NEG-32，均 `NEG-STD: c++14`），28→32；两编译器各 **32/32 PASS**（FAIL 0）。
- **门禁**：独立 Ninja 构建 + `ctest -R smart_ptr` **25/25 PASS**；`test_purity.py --module smart_ptr --gate` **16/16 PASS**；`check_contract_refs.py --module smart_ptr` **5/5 PASS**（47 行契约，282 个标记 / 20 文件）；`check_test_includes.py` PASS；`platform_guard.py --gate` 10 项 FAIL 0；`git diff --check` rc=0。
- **B/C/D**：B 类新增/复核 4 项（B-1.1.8-1…4，报告 §5）；C 类 0；D 类 0；契约行数仍 47（A 8 / B 39 / C 0 / D 0）。
- **未改**：`shared_ptr_base.hpp` 之外的库头、`include/cxx14/detail/smart_ptr/**`、`include/cxx14/detail/platform/**`、`tests/CMakeLists.txt`、`tools/**`、其它模块、既有测试与负向 28 条。

## 1. 范围、口径与基线

### 1.1 写域与起始状态

写域（只允许改这些）：`include/cxx14/smart_ptr/**`、`tests/cxx14/smart_ptr/**`、`tests/unit/smart_ptr/**`、`tests/negative/smart_ptr/**`、`docs/test-contract/smart_ptr.md`、`docs/验证/1.1.8/smart_ptr.md`。

- 起始 `git status --short` 在 smart_ptr 写域内无任何改动（`include/cxx14/smart_ptr` 干净；无未跟踪/修改的 smart_ptr 测试）；仅其它 worker 的未跟踪/已改文件存在，本任务未触碰。
- 公开头 5 个（审计后行数，`wc -l`）：`smart_ptr.hpp` 36、`shared_ptr.hpp` 1017、`shared_ptr_atomic.hpp` 329、`shared_ptr_base.hpp` 2363（修前 2330）、`unique_ptr.hpp` 1420，合计 **5165**（修前 5132）。`detail/smart_ptr/` 4 个头（`compare_ops.hpp`、`hash_include.hpp`、`nullptr_marker.hpp`、`unwrap_ref.hpp`）未改。
- 测试基数：`tests/unit/smart_ptr/` 15 个测试 TU / 163 TEST（+1 辅助 TU `shared_ptr_test_allocation.cpp`）；`tests/regression/smart_ptr/` 4 TU / 4 TEST；`tests/cxx14/smart_ptr/` 修前 5 TU / 32 TEST（修后 6 TU / 38 TEST）；`tests/negative/smart_ptr/` 修前 28 条（修后 32 条）。

### 1.2 口径

- 标准属性的**公开消费点**只在公开头（`include/cxx14/smart_ptr/**`）；实现层内部助手（如 `__throw_bad_weak_ptr`）按 GCC 6.4 对应物口径处理，不把标准库内部实现当公开属性消费点。
- 对齐只承诺 C++14 标准强制可观察语义：对象地址满足 `alignof(T)`/`alignof(D)`；`aligned_storage` 超过既有 1..256 桶、全局 `::new` 超 max_align 不保证对齐属 GCC 6.4/C++14 既有边界，不伪造（不新增 aligned new / 不扩 `aligned_storage`）。
- TLS：`[util.smartptr]` 无 `thread_local` 公开接口 → 不新增公开 TLS API、不伪造内部 TLS 载体；登记 B，并用用户侧 `thread_local` 公开对象锁定每线程语义。
- 不新增无消费点宏；测试遵守 `docs/铁面测试规范.md` R1–R16（无平台/编译器/标准宏、无条件编译、无 `detail` include、无宿主 std 实现定义断言；`tests/cxx14/**` 允许标准头与 std 对拍）。
- 宿主 std 仅作标准强制可观察语义补充（如 `noexcept`、`alignof`、`type_traits`）；实现定义（`max_size`、EBO、控制块布局、异常规范细节）锁 GCC 6.4。

### 1.3 环境与工具

- 编译器：`g++ (GCC) 15.2.0`、`clang++ 22.1.2`（`g++ --version` / `clang++ --version`）；x86_64，另做 `-m32` 探针；`-pthread` 链接。
- 构建：CMake + Ninja，独立 build 目录 `/tmp/cxx14-118b4/spbuild`（仓库外，不动 repo 构建产物）。
- gtest 1.8.1：`third_party/googletest`，静态库 `/tmp/cxx14-118b4/gtest/{libgtest.a,libgtest_main.a}`（`gtest-all.cc` + `gtest_main.cc` 以 C++98 编译，`-isystem` 引入头）。
- 严格档旗标：`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude`。
- 探针目录：`/tmp/cxx14-118b4/sp/`（`probe_sp118.cpp`、`probe_sp118_512.cpp`、`probe_noexcept_sp.cpp`、`probe_noexc_sp.cpp`、`probe_noexc_sp98.cpp`、`probe_attr_noexc.cpp`、`neg/n_*.cpp`）；全部本机真实编译运行。

## 2. 审计：标准属性 / 对齐 / TLS

### 2.1 方法与原始证据（全部本机真实执行）

**(a) 公开面属性/对齐/TLS 静态扫描**

```text
$ grep -rn "CXX14_NORETURN\|\[\[noreturn\]\]\|\[\[deprecated\]\]\|\[\[carries_dependency\]\]\|CXX14_ALIGNAS\|CXX14_ALIGNOF\|alignas\|alignof\|alignment_of\|aligned_storage\|thread_local\|__thread\|pthread_key\|TlsAlloc\|FlsAlloc" include/cxx14/smart_ptr include/cxx14/detail/smart_ptr
```

- 修复前：**0 命中**（`smart_ptr/` 与 `detail/smart_ptr/` 均无属性、无对齐设施、无 TLS）。
- 修复后：仅 2 行命中，均为 P0-1 新增：`shared_ptr_base.hpp:344`（注释）与 `:346`（`CXX14_NORETURN inline void`）。
- `include/cxx14/smart_ptr/**` 内 `thread_local`/`__thread`/`TlsAlloc`/`FlsAlloc`/`pthread_key` 为 0；`shared_ptr_atomic.hpp` 的同步用原子/spinlock（`detail/platform/atomic/**`），非 TLS。
- GCC 6.4 smart_ptr 相关头无 `__attribute__` 命中；`unique_ptr.h` 无 `alignas`/`alignof`/`aligned` 命中。

**(b) GCC 6.4 基准原文**

- `third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:69-80`：`bad_weak_ptr` 默认构造 `noexcept`、`what() const noexcept`、`virtual ~bad_weak_ptr() noexcept`；`:78-80` `__throw_bad_weak_ptr() { _GLIBCXX_THROW_OR_ABORT(bad_weak_ptr()); }`（无 `noreturn`/`__attribute__`；`_GLIBCXX_THROW_OR_ABORT` 在 `-fno-exceptions` 下为 abort 宏）。
- `third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:209`、`:490`：`unique_ptr(unique_ptr&& __u) noexcept`；`:286` `operator*` 无 `noexcept`。
- `third_party/gcc-6.4/include/c++/6/bits/exception_defines.h:34-38`：`__try`/`__catch`/`__throw_exception_again` 在 `-fno-exceptions` 下分别降级为 `if (true)`/`if (false)`/空——即 GCC 官方在异常关闭档把 try/catch 块降级、而不是拒绝编译。
- 本库现状（修前）：`shared_ptr_base.hpp:339-340` `inline void __throw_bad_weak_ptr() { throw bad_weak_ptr(); }`（无 `CXX14_NORETURN`、无降级）；`_M_init_ptr`/`_M_init_deleter` 的 `try/catch` 未加异常守卫。`unique_ptr.hpp` 的移动构造/赋值已为 `CXX14_DETAIL_NOEXCEPT`（`tag<unique_ptr>` 载体，`:549/:592/:611` 主模板、`:889/:927/:946` 数组特化），与 GCC 6.4 的 `noexcept` 一致。

**(c) `-fno-exceptions` 证据（修复前 → 修复后）**

修复前（`probe_noexc.cpp` / `probe_noexc_sp.cpp`，`-std=c++14 -fno-exceptions`）：

```text
g++:     include/cxx14/smart_ptr/shared_ptr_base.hpp:339:24: error: exception handling disabled, use ‘-fexceptions’ to enable
clang++: include/cxx14/smart_ptr/shared_ptr_base.hpp:339:5: error: cannot use 'throw' with exceptions disabled
```

且 `try/catch` 在 `_M_init_ptr`/`_M_init_deleter` 实例化处同样被 `-fno-exceptions` 拒绝。即修复前 `memory.hpp`（include `smart_ptr.hpp`）与 `smart_ptr.hpp` 在异常关闭档不可编译，与 GCC 6.4（`_GLIBCXX_THROW_OR_ABORT` + `exception_defines.h` 降级）不一致。

修复后（`-std=c++14 -fno-exceptions`，编译链接并运行；`probe_noexc_sp` 末尾按设计构造过期的 `weak_ptr`→`shared_ptr`）：

```text
$ ./probe_noexc_sp_g++_c++14 && ./probe_noexc_sp_clang++_c++14
noexc-smart-ptr fails=0        # g++，随后 abort（rc=134）
noexc-smart-ptr fails=0        # clang++，随后 abort（rc=134）
$ ./probe_noexc_sp98_g++ && ./probe_noexc_sp98_clang++
noexc-smart-ptr98 fails=0      # 两编译器；C++98 档同样在未打印 UNEXPECTED-CONTINUE 前 abort
```

`fails=0` 表示 make_shared/weak lock/unique_ptr/over-aligned 删除器/over-aligned 元素/计数归零全部正常；末尾 abort 是 `__throw_bad_weak_ptr` 在 `-fno-exceptions` 下按 GCC 6.4 口径降级为 abort 的**预期行为**（`UNEXPECTED-CONTINUE` 未打印）。

**(d) 异常规范对拍（`probe_noexcept_sp`，g++ 15.2.0 构建，与宿主 std 对拍；`cxx14` 值再对 GCC 6.4 原文核对，见 §2.1(b)）**

```text
bad_weak_ptr()=1/1  what()=1/1  ~bad_weak_ptr()=1/1  is_polymorphic=1  is_base_of exception=1
shared_ptr():1/1  copy:1/1  move:1/1  (const weak_ptr&):0/0  (int*):0/0  operator=:1/1  swap:1/1
reset():1/1  reset(int*):0/0  get:1/1  use_count:1/1  operator bool:1/1  owner_before(shared/weak):1/1
get_deleter:1/1  make_shared:0/0  allocate_shared:0/0
weak_ptr():1/1  (shared_ptr):1/1  copy:1/1  move:1/1  lock:1/1  expired:1/1  use_count:1/1  owner_before:1/1
unique_ptr():1/1  (pointer):1/1  get:1/1  get_deleter:1/1  release:1/1  reset():1/1  swap:1/1  operator bool:1/1
unique_ptr<int[]>::operator[]:0/0  make_unique:0/0
hash<shared_ptr<int>>:1/1
```

- `unique_ptr(unique_ptr&&)` 一行探针写成 `noexcept(unique_ptr(make_unique<int>()))`（`cxx14=0 / std=1`），系 `make_unique` 本身非 `noexcept` 混淆；改用移动表达式（`/tmp/cxx14-118b4/sp/t_move.cpp`）两编译器实测：

```text
$ ./t_move_g ; ./t_move_c
move ctor ptr=1 src_null=1
noexc(move-ctor)=1
noexc(move-assign)=1
noexc(move-assign2)=1
```

即 `unique_ptr` 移动构造/移动赋值均 `noexcept`，与 GCC 6.4 `unique_ptr.h:209/490` 一致（移动通过 `cxx14::tag<unique_ptr>` 载体完成；`noexcept` 求值见报告 §2.2）。

**(e) 对齐探针（`probe_sp118` / `probe_sp118_512`，g++ 与 clang++ 均实际运行）**

```text
$ ./probe_sp118_g++      （clang++ 同值）
alignof(shared_ptr<int>)=8 std=8 ; alignof(weak_ptr<int>)=8 std=8 ; alignof(enable_shared_from_this<int>)=8 std=8
uniq<int,ED64> align=64 size=64 | std align=64 size=64
uniq<int,ED64F> align=64 size=128 | std align=64 size=128
uniq<int,DN64> align=64 size=128 | std align=64 size=128
uniq<int,ED64&> align=8 size=16
uniq ED64: deleter mod64=0 ; ED64F: mod64=0 ; DN64: mod64=0 ; ED64& ref: mod64=0
make_shared<A64>: ptr mod64=0 val=7 OK ; make_shared<A128>: mod128=0 OK ; make_shared<A256>: mod256=0 OK ; make_shared<Big64>: mod64=0
allocate_shared<A64>: mod64=0 OK ; allocate_shared<A256>: mod256=0 OK
shared E64Empty: deleter mod64=0 ; E64Final: mod64=0 ; D64State: mod64=0 ; D64State+alloc: mod64=0
weak lock over-aligned: same=1 ; fails=0
```

```text
$ ./probe_sp118_512_g++ ; ./probe_sp118_512_clang++
alignof(unique_ptr<int,E512>)=512 size=512
uniq E512 deleter mod512=0 ; shared E512 deleter mod512=0 ; shared D512 deleter mod512=0 ; shared D512+alloc deleter mod512=0 ; fails=0
```

`-m32`（`probe_sp118_m32`，g++/clang++）：`make_shared<A64/128/256>`、`allocate_shared<A64/A256>`、4 种控制块与 `unique_ptr` over-aligned 删除器均 `mod=0`，`fails=0`。

**(f) `aligned_buffer` / `aligned_storage` 桶边界（跨模块事实）**

- `include/cxx14/detail/platform/support/aligned_buffer.hpp:35-36`：`typedef typename ::cxx14::aligned_storage<sizeof(_Tp), ::cxx14::alignment_of<_Tp>::value>::type _Storage;`；底层 `aligned_storage`（`type_traits/type_traits.hpp:5559`）只有 1/2/4/8/16/32/64/128/256 对齐桶特化，超桶/非法对齐在实例化 `::type` 时硬失败。
- smart_ptr 唯一使用点：`shared_ptr_base.hpp:765-780` 的 `_Sp_counted_ptr_inplace::_Impl::_M_storage`（`make_shared`/`allocate_shared` 原地元素）；`_Sp_counted_ptr_inplace` 自身控制块经 `_Sp_alloc_rebind` + `__allocate_guarded` 走 `new_allocator`（over-aligned 已由 `detail/container/allocator.hpp` 的 `__aligned_alloc` 分支支持，1.1.8 memory task-197 已验 `alignas(512)` 可达）。
- 实测边界：`make_shared<alignas(512)>` / `allocate_shared<alignas(512)>` 编译硬错（`n_make.cpp`/`n_alloc.cpp`，诊断见 §2.1(g) 与 §4.2）；`make_shared`/`allocate_shared` 在 32/64/128/256 桶内对齐满足（上表）。
- `make_unique<alignas(64)>` 走全局 `::new`（`unique_ptr.hpp` 的 `make_unique` → `new _Tp`），C++14 无 aligned new，不保证 64 对齐（探针 `mod64=48`；GCC 6.4 同）；仅值语义可用。
- 归属：`aligned_buffer.hpp` 属 `include/cxx14/detail/platform/**`（平台/伞头维护，本模块只读、未改）；`aligned_storage` 桶属 type_traits 写域。本模块以负向 NEG-29/NEG-30 锁定「诚实硬失败」而非扩桶。

**(g) 负向候选诊断（`-std=c++14 -Iinclude -c`，与负向用 `NEG-EXPECT`/`NEG-LINE` 对应）**

```text
make_shared<alignas(512)>（n_make.cpp = NEG-29）
  g++:     include/cxx14/type_traits/type_traits.hpp:5559:8: error: invalid use of incomplete type 'struct cxx14::detail::aligned_storage_impl<512, 512>'
           include/cxx14/detail/platform/support/aligned_buffer.hpp:36:67: error: no type named 'type' in 'struct cxx14::aligned_storage<512, 512>'
           追溯：aligned_buffer.hpp:36:60 required from 'struct cxx14::detail::aligned_buffer<Over512>' ← shared_ptr_base.hpp:780:39 `_Sp_counted_ptr_inplace<Over512,…>::_Impl`
  clang++: include/cxx14/type_traits/type_traits.hpp:5559:26: error: implicit instantiation of undefined template 'cxx14::detail::aligned_storage_impl<512, 512>'
allocate_shared<alignas(512)>（n_alloc.cpp = NEG-30）：同两条（g++/clang++ 均经 aligned_buffer.hpp:35/36 + shared_ptr_base.hpp:780）
n_noex_weak.cpp（static_assert(noexcept(shared_ptr<int>(weak_ptr<int>())), "…this guard must fail")）
  g++:     static assertion failed: shared_ptr(const weak_ptr&) may throw bad_weak_ptr; this guard must fail
  clang++: static assertion failed due to requirement 'noexcept(cxx14::shared_ptr<int>(cxx14::weak_ptr<int>()))': …this guard must fail
n_noex_what.cpp（static_assert(!noexcept(bad_weak_ptr().what()), "…this guard must fail")）
  g++:     static assertion failed: bad_weak_ptr::what() must be noexcept; this guard must fail
  clang++: static assertion failed due to requirement '!noexcept(cxx14::bad_weak_ptr().what())': …this guard must fail
```

**(h) 属性探针（`probe_attr_noexc`，g++/clang++ 均运行）**

```text
noexcept(cxx14::bad_weak_ptr())=1 std=1
noexcept(what)=1 std=1
is_polymorphic=1
caught bad_weak_ptr: bad_weak_ptr
```

### 2.2 逐项结论

| 审计项 | 结论 | 证据 |
|---|---|---|
| `[[noreturn]]` 公开消费点 | 无（B 类；GCC 6.4 smart_ptr 公开面亦无） | §2.1(a)(b)；`-Werror` 哨兵 `PublicSurfaceIsUsableWithoutAttributeConsumption` |
| 内部 `[[noreturn]]`（`__throw_bad_weak_ptr`） | 修前缺 `CXX14_NORETURN` → P0-1 已补；C++14 档展开 `[[noreturn]]` | §2.1(b)(c)、§3 |
| `[[deprecated]]` / `[[carries_dependency]]` | 无公开消费点（不伪造） | §2.1(a) 0 命中；GCC 6.4 smart_ptr 头无 |
| `unique_ptr` over-aligned 删除器 | 删除器存储经 `_Tuple_equiv`（`tuple`/`_Ref_tuple`），对齐与 `sizeof` 与 GCC 6.4 一致；`Del64` 64/64、空 final 64/128、有状态 64/128、引用 8/16 | §2.1(e)；`UniquePtrOverAlignedDeleterStorage` |
| `shared_ptr` 控制块 over-aligned 删除器 | 4 种形态（空 EBO/`final` 空/有状态/有状态+分配器）删除器地址均满足 `alignof(D)`；`alignof(shared_ptr/weak_ptr)=8` | §2.1(e)；`SharedPtrOverAlignedDeleterControlBlock` |
| `make_shared`/`allocate_shared` 对齐 | 32/64/128/256 桶内满足；`alignas(512)` 桶外硬失败（B 边界，跨模块） | §2.1(e)(f)；`FactoryAlignmentWithinAlignedStorageBuckets`；NEG-29/30 |
| `make_unique` / `operator new` | 走 `::new`，C++14 不保证超 max_align 对齐（`mod64=48`）；与 GCC 6.4 同 → B 边界 | `make_unique` 探针；NEG 无（不伪造） |
| `bad_weak_ptr` 异常规范 | 默认构造/`what()`/`~bad_weak_ptr()` 均 `noexcept`、多态、继承 `std::exception` | §2.1(d)(h)；`ExceptionSpecificationsMatchGCC64Reference`；NEG-32 守护 `what()` |
| `shared_ptr(const weak_ptr&)` | 保持非 `noexcept`（过期抛 `bad_weak_ptr`）；NEG-31 反命题守护 | §2.1(d)；`ExceptionSpecificationsMatchGCC64Reference` |
| `make_shared`/`allocate_shared`/`make_unique`/`shared_ptr(Y*)`/`reset(Y*)` | 均非 `noexcept`（与 GCC 6.4 同） | §2.1(d) 静态断言 |
| `unique_ptr` 移动构造/移动赋值 | `noexcept(unique_ptr(cxx14::move(u)))==1`、`noexcept(assign(move))==1`，与 GCC 6.4 `unique_ptr.h:209/490` 一致 | §2.1(d) `t_move`；`ExceptionSpecificationsMatchGCC64Reference` |
| `atomic_is_lock_free` | 保持非 lock-free（链接 pthread 时恒 false，A1） | `PublicSurfaceIsUsableWithoutAttributeConsumption` |
| TLS 公开 API / 内部载体 | 均无（B 类）；用户侧 `thread_local cxx14::shared_ptr/weak_ptr/unique_ptr` 每线程独立、退出析构 | §2.1(a)；`ThreadLocalSmartPtrObjectsArePerThreadAndDestroyedOnExit` |
| `-fno-exceptions` 可编译性 | 修后 C++14/C++98 均可编译运行；过期 weak 构造处按 GCC 6.4 降级 abort | §2.1(c)、§3 |

## 3. P0 判定与修复

**判定口径**：P0 = 违反 C++14 强制可观察语义（`noexcept`/对齐/属性）、或使 GCC 6.4 基线可用的合法配置（`-fno-exceptions`）在本库硬错、或属性助手缺失导致语义错误；纯实现定义差异/B 边界不作 P0。

### P0-1：`__throw_bad_weak_ptr` 缺 `CXX14_NORETURN` 且 `-fno-exceptions` 下硬错

- 位置：`include/cxx14/smart_ptr/shared_ptr_base.hpp:337-355`（修前 `:337-340`）。
- 现状（修前）：`inline void __throw_bad_weak_ptr() { throw bad_weak_ptr(); }`——无 `CXX14_NORETURN`；`-fno-exceptions` 下 `throw` 被拒（GCC `exception handling disabled` / Clang `cannot use 'throw' with exceptions disabled`）；原注释「Substitute for bad_weak_ptr object in the case of -fno-exceptions」与实际实现不符。
- 基准：GCC 6.4 `bits/shared_ptr_base.h:78-80` `__throw_bad_weak_ptr() { _GLIBCXX_THROW_OR_ABORT(bad_weak_ptr()); }`；`_GLIBCXX_THROW_OR_ABORT` 在 `-fno-exceptions` 下为 `abort()`。
- 修复：
  - 补 `#include <cxx14/detail/platform/compiler/compiler.hpp>`（`CXX14_COMPILER_HAS_EXCEPTIONS` 来源）；声明改 `CXX14_NORETURN inline void __throw_bad_weak_ptr()`（C++14 档 `CXX14_NORETURN`→`[[noreturn]]`，C++98 档 `__attribute__((noreturn))` 等平台映射）；
  - 函数体按 `#if CXX14_COMPILER_HAS_EXCEPTIONS` 分支：开启时 `throw bad_weak_ptr();`，关闭时 `CXX14_BUILTIN_ABORT();`（对齐 GCC 6.4 `_GLIBCXX_THROW_OR_ABORT` 语义）；
  - 仅用 `CXX14_COMPILER_HAS_EXCEPTIONS` 既有平台宏，不新增宏、不改 `detail/platform/**`。
- 验证：`-fno-exceptions` 探针 C++14/C++98 两编译器编译运行通过且在过期 weak 构造处 abort（§2.1(c)）；正常异常路径 `bad_weak_ptr` 被捕获且 `what()` 正确（§2.1(h)）；`ExceptionSpecificationsMatchGCC64Reference` / `PublicSurfaceIsUsableWithoutAttributeConsumption` 两编译器严格档通过。

### P0-2：`_M_init_ptr` / `_M_init_deleter` 的 `try/catch` 未加异常守卫，`-fno-exceptions` 下硬错

- 位置：`include/cxx14/smart_ptr/shared_ptr_base.hpp:1142-1200`（修前 `:1127-1180`）。
- 现状（修前）：两函数用 `try { … } catch (const bad_alloc&) { … }` 做构造/分配回滚，未以异常开关守卫；在 `-fno-exceptions` 档即使不实例化，`try`/`catch` 语法也被拒绝；GCC 6.4 基线通过 `bits/exception_defines.h:34-38` 的 `__try`/`__catch` 降级可编译。
- 修复：两函数体分别加 `#if CXX14_COMPILER_HAS_EXCEPTIONS` … `#else`（按 GCC 6.4 降级口径直接执行无 try 路径：`new` 失败由 `operator new` 自身处理；删除器/分配器清理分支不参与编译）… `#endif`；异常开启档代码逐字节不变（diff 仅新增 `#if`/`#else`/`#endif` 与注释）。
- 验证：`-fno-exceptions` 探针通过（§2.1(c)）；正常异常路径与 `bad_alloc` 回滚测试（既有 `shared_ptr_make_test` 等）全绿（`ctest -R smart_ptr` 25/25）。

### P0 汇总

| P0 | 位置 | 类型 | 状态 |
|---|---|---|---|
| P0-1 | `shared_ptr_base.hpp:337-355` | 标准属性（`[[noreturn]]`）+ 异常关闭降级 | 已修 |
| P0-2 | `shared_ptr_base.hpp:1142-1200` | 异常块守卫（`-fno-exceptions` 可编译性/可移植性） | 已修 |

公开面语义/签名/名字 0 变更；`git diff --stat -- include/cxx14/smart_ptr` 仅 `shared_ptr_base.hpp | 36 + 3 -`。

## 4. 测试变更

### 4.1 正向 TU：`tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_align_tls_test.cpp`（新增，946 行）

- 只 include 公开聚合头 `<cxx14/smart_ptr/smart_ptr.hpp>` + 标准头（`<cstddef>`、`<exception>`、`<string>`、`<thread>`、`<type_traits>`、`<utility>` 等）+ gtest；无 `CXX14_*` 宏、无 `detail`、无平台/标准分支、无宿主 std 实现定义断言（`tests/cxx14/**` 标准对拍口径）。
- 规模：**3 suite / 6 TEST / 197 `EXPECT_*` / 42 `ASSERT_*` / 27 `static_assert` / 69 条 `// CONTRACT: smart_ptr:<行>` 标记**，覆盖 41 行：A1–A5、S1–S21、U1–U4/U6–U14/U16/U18。
- TEST 清单与覆盖：
  1. `SmartPtrCxx14Align.UniquePtrOverAlignedDeleterStorage`（`:193`）——U2/U3/U4/U10/U12/U18：`alignas(64)` 有状态/空/`final` 空/引用删除器；对象 `alignof`/`sizeof` 与 GCC 6.4 对拍；移动构造/移动赋值后删除器地址仍 `mod 64 == 0`；删除器调用计数与释放正确。
  2. `SmartPtrCxx14Align.SharedPtrOverAlignedDeleterControlBlock`（`:286`）——S2/S3/S6/S8/S13：空 EBO/`final` 空/有状态/有状态+分配器 4 种控制块；`get_deleter` 地址 `mod 64 == 0`；`shared_ptr(unique_ptr&&)` 转移一致；别名/交换/复制后对齐保持。
  3. `SmartPtrCxx14Align.FactoryAlignmentWithinAlignedStorageBuckets`（`:388`）——S14/S15/S19/U16：`make_shared`/`allocate_shared` 对 `alignas(32/64/128/256)` 元素 `mod==0` 且值正确；`enable_shared_from_this` 的 over-aligned 派生类两工厂可用；`make_unique` 仅验值语义（B-1 边界）。
  4. `SmartPtrCxx14Attr.ExceptionSpecificationsMatchGCC64Reference`（`:482`）——S5/S16/S20/U2/U4/U7/U8/U11/U16 等：全部 `noexcept` 静态断言（上表 §2.1(d)），含 `bad_weak_ptr` 三成员、`shared_ptr(const weak_ptr&)` 非 `noexcept`、工厂非 `noexcept`、`unique_ptr` 移动/`reset`/`release`/`swap`/`operator bool` 等。
  5. `SmartPtrCxx14Tls.ThreadLocalSmartPtrObjectsArePerThreadAndDestroyedOnExit`（`:616`）——S14/S16/U1：`thread_local cxx14::shared_ptr/weak_ptr/unique_ptr`（含 over-aligned 删除器）；主线程与子线程计数/地址独立；线程退出析构（自定义删除器计数归零）后主线程对象仍有效。
  6. `SmartPtrCxx14Attr.PublicSurfaceIsUsableWithoutAttributeConsumption`（`:755`）——A1–A5/S/U 公开面哨兵：`-Werror` 下完整调用公开接口（含 `atomic_is_lock_free` 断言 false、`bad_weak_ptr` 捕获、`hash<shared_ptr>`、`owner_before` 等），证明无 `[[deprecated]]`/`[[carries_dependency]]` 公开消费点且无新增告警。
- 编译测试（两编译器严格档，真实执行）：

```text
$ g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude \
    -isystem third_party/googletest/include -isystem third_party/googletest \
    tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_align_tls_test.cpp \
    -L/tmp/cxx14-118b4/gtest -lgtest_main -lgtest -o /tmp/cxx14-118b4/sp/attr_align_tls_g++
$ ./tmp/…/attr_align_tls_g++     # [  PASSED  ] 6 tests.  (3 test cases)
$ clang++ …同上… -o …/attr_align_tls_clang++
$ ./…/attr_align_tls_clang++     # [  PASSED  ] 6 tests.
```

  g++ 编译 rc=0（stderr 仅 1 条 note：`shared_ptr.hpp:261` 关于 64 字节对齐参数 ABI 的 GCC 4.6 提示，非 warning；`-Werror` 下不失败）；clang++ rc=0、0 输出。

### 4.2 负向 4 条（`tests/negative/smart_ptr/`，`NEG-STD: c++14`）

| ID | 文件 | 守护面 / 契约行 | NEG-LINE 与诊断 |
|---|---|---|---|
| NEG-29 | `neg_smart_ptr_make_shared_over_256_bucket.cpp` | S14 B 边界：`make_shared<alignas(512)>` 超 `aligned_storage` 256 桶，必须编译失败 | `make_shared<Over512>(1)`；g++ `type_traits.hpp:5559:8 invalid use of incomplete type 'cxx14::detail::aligned_storage_impl<512, 512>'` + `aligned_buffer.hpp:36:67 no type named 'type'`；clang++ `type_traits.hpp:5559:26 implicit instantiation of undefined template 'cxx14::detail::aligned_storage_impl<512, 512>'` |
| NEG-30 | `neg_smart_ptr_allocate_shared_over_256_bucket.cpp` | S15 B 边界：`allocate_shared<alignas(512)>` 控制块 `_M_storage` 同样依赖 256 桶 | `allocate_shared<Over512>(a, 1)`；诊断同 NEG-29（两编译器均经 `aligned_buffer.hpp:35/36` → `shared_ptr_base.hpp:780`） |
| NEG-31 | `neg_smart_ptr_weak_ctor_marked_noexcept.cpp` | S5 反命题守护：`shared_ptr(const weak_ptr&)` 不得 `noexcept` | `static_assert(noexcept(shared_ptr<int>(weak_ptr<int>())))`；两编译器 `static assertion failed` |
| NEG-32 | `neg_smart_ptr_bad_weak_ptr_what_not_noexcept.cpp` | S20 反命题守护：`bad_weak_ptr::what()` 必须 `noexcept` | `static_assert(!noexcept(bad_weak_ptr().what()))`；两编译器 `static assertion failed` |

`NEG-EXPECT`：NEG-29/30 = `incomplete type|implicit instantiation of undefined template|undefined template|invalid application of`；NEG-31/32 = `static assertion failed|static_assert failed|static_assertion<false>`。运行结果见 §7。

### 4.3 既有测试

- `tests/unit/smart_ptr/` 15 个测试 TU / 163 TEST：未改（全部经 `ctest -R smart_ptr` 回归通过）。
- `tests/cxx14/smart_ptr/`：5→6 TU、32→38 TEST（新增 TU 6 TEST）；既有 5 TU 未改。
- `tests/regression/smart_ptr/` 4 TU / 4 TEST：未改。
- `tests/negative/smart_ptr/`：既有 28 条未改，新增 4 条 → 32 条。

## 5. B 类边界与 C 类

| ID | 边界 | 依据/理由 | owner/交接 | 处置 |
|---|---|---|---|---|
| B-1.1.8-1 | smart_ptr 公开面 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 零消费点 | `[util.smartptr]` 公开接口无这些属性；GCC 6.4 smart_ptr 头同样无；不伪造消费点 | smart_ptr | 契约 §13 登记；`PublicSurfaceIsUsableWithoutAttributeConsumption` 哨兵 + 负向反命题守护异常规范 |
| B-1.1.8-2 | 无公开 TLS API、实现无内部 TLS 载体 | `[util.smartptr]` 无 `thread_local` 接口；用户自建 `thread_local` 对象即可满足每线程语义；不新增公开 API | smart_ptr | 契约 §13 登记；`ThreadLocalSmartPtrObjectsArePerThreadAndDestroyedOnExit` 锁定用户侧语义 |
| B-1.1.8-3 | `aligned_storage` 1..256 桶组合边界：`make_shared<alignas(>256)>`/`allocate_shared<alignas(>256)>` 编译期硬失败 | `detail/platform/support/aligned_buffer.hpp:35-36` 复用 `aligned_storage`（`type_traits.hpp:5559` 仅 1..256 桶）；超桶无对齐保证，诚实硬失败优于运行时错位；GCC 6.4 用 `__attribute__((aligned(N)))` 可编译但 `::new` 不保证运行时对齐 | type_traits（`aligned_storage` 桶）/ platform（`aligned_buffer`）；跨模块已在 memory 报告登记 | NEG-29/NEG-30 锁定；smart_ptr 不扩桶、不改平台头 |
| B-1.1.8-4 | `make_unique<alignas(>max_align)>` 不保证超对齐（走 C++14 全局 `::new`，`mod64=48`）；`unique_ptr`/`shared_ptr` 移动语义沿用 `cxx14::move`/`tag` 载体（`std::move` 不直接可用） | C++14 无 aligned new，GCC 6.4 同（`make_unique` 经 `::new`）；`cxx14::move` 载体是既有 move 模块设计（1.1.x 全库口径），非 1.1.8 引入 | smart_ptr / move（既有设计） | 契约 §13 登记；测试仅验 `make_unique` 值语义，不伪称对齐；对齐需求走 `allocate_shared<T>(allocator<T>)` |

- **C 类**：0（契约 C 仍 0）；**D 类**：0；契约行数仍 47（A 8 / B 39 / C 0 / D 0），未新增公开名字/行。

## 6. P1/P2 与文档交接

- **P1（B 登记）**：B-1.1.8-1…4 已写入 `docs/test-contract/smart_ptr.md` §13 与 §1 注记；未新增契约行。
- **P2（契约/测试/报告同步）**：
  - `docs/test-contract/smart_ptr.md`：§0 计数（cxx14 6 TU/38 TEST、负向 32、头行数 5165、状态行/维护行）；§1 行 58 计数；S/U/A 行 11 行的 1.1.8 注记与测试锚点（S14/S15/S20/S5/S2/S16/U4/U7/U8/U11/A1）；§3 标题 28→32、新增 NEG-29…32 行与运行证据；§6 计数与 checklist 新增 1.1.8 条；追加 §13（完整复核记录）。
  - `tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_align_tls_test.cpp`（新增）；`tests/negative/smart_ptr/neg_smart_ptr_*_over_256_bucket.cpp`（2）、`neg_smart_ptr_weak_ctor_marked_noexcept.cpp`、`neg_smart_ptr_bad_weak_ptr_what_not_noexcept.cpp`（新增）。
  - 本报告 `docs/验证/1.1.8/smart_ptr.md`（新增）。
- **改动文件清单**：
  - 修改：`include/cxx14/smart_ptr/shared_ptr_base.hpp`（+36/-3）、`docs/test-contract/smart_ptr.md`。
  - 新增：`tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_align_tls_test.cpp`、`tests/negative/smart_ptr/neg_smart_ptr_make_shared_over_256_bucket.cpp`、`tests/negative/smart_ptr/neg_smart_ptr_allocate_shared_over_256_bucket.cpp`、`tests/negative/smart_ptr/neg_smart_ptr_weak_ctor_marked_noexcept.cpp`、`tests/negative/smart_ptr/neg_smart_ptr_bad_weak_ptr_what_not_noexcept.cpp`、`docs/验证/1.1.8/smart_ptr.md`。
- **未改**：`smart_ptr.hpp`/`shared_ptr.hpp`/`shared_ptr_atomic.hpp`/`unique_ptr.hpp`、`include/cxx14/detail/smart_ptr/**`、`include/cxx14/detail/platform/**`（只读引用 `aligned_buffer.hpp`/`attributes.hpp`/`compiler.hpp`/`override_spec.hpp`）、`tests/CMakeLists.txt`（GLOB 自动注册）、`tools/**`、其它模块文件、既有测试与负向 28 条。

## 7. 验证与证据（真实执行，2026-12-22）

| # | 命令 | 结果 |
|---|---|---|
| 1 | `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -isystem third_party/googletest/include -isystem third_party/googletest tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_align_tls_test.cpp -L/tmp/cxx14-118b4/gtest -lgtest_main -lgtest -o /tmp/cxx14-118b4/sp/attr_align_tls_g++` 并运行 | 编译 rc=0（仅 1 条 ABI note）；`[ PASSED ] 6 tests`（3 test cases） |
| 2 | 同上 `clang++` 版本并运行 | 编译 rc=0、0 输出；`[ PASSED ] 6 tests` |
| 3 | `python3 tools/run_negative_tests.py --repo . --module smart_ptr --cxx g++` | 小结：**32 项，FAIL 0 项** |
| 4 | 同上 `--cxx clang++` | 小结：**32 项，FAIL 0 项** |
| 5 | `python3 tools/check_contract_refs.py --repo . --module smart_ptr` | 5 项 PASS / FAIL 0；契约 47 行；标记 282 个（20 文件） |
| 6 | `python3 tools/test_purity.py --repo . --module smart_ptr --gate` | 16 项 PASS / FAIL 0（R1–R16 各 0） |
| 7 | `python3 tools/check_test_includes.py --repo .` | PASS（1371 条 include，0 条细粒度/detail；0 detail 测试目录） |
| 8 | `python3 tools/platform_guard.py --repo . --gate` | 10 项 FAIL 0（仅 R9 警告级既有建议，与 smart_ptr 无关） |
| 9 | `cmake -G Ninja -S /home/wpx/桌面/tmp/cxx14-111-base -B /tmp/cxx14-118b4/spbuild`；`ninja -j8 <25 个 smart_ptr 目标>`；`ctest -R smart_ptr -j4 --output-on-failure` | 配置 rc=0；构建 rc=0、0 warning；**100% tests passed, 0 tests failed out of 25**（15 unit + 4 regression + 6 cxx14；标签 `cxx14_std14=6`） |
| 10 | `git diff --check` | rc=0 |
| 11 | 探针：`probe_sp118`、`probe_sp118_512`（g++/clang++）、`probe_sp118_m32`（g++/clang++）、`probe_noexcept_sp`、`probe_noexc_sp`（C++14/C++98 × 两编译器）、`t_move`（两编译器）、`probe_attr`（两编译器） | 见 §2.1：`fails=0`、`noexc-smart-ptr fails=0` + 预期 abort、`noexc(move-ctor)=1` 等 |

**未执行声明**：

- 未执行三机（Windows/MinGW、ARM、macOS）验证；本机仅 x86_64 与 `-m32` 探针（`-m32` 只跑窄范围对齐/属性探针，未对新增 TU 做完整 `-m32` gtest 构建）。
- 未执行全仓 `ctest`（仅 `ctest -R smart_ptr` 25/25）与全仓负向/purity（仅 `--module smart_ptr` 与本报告列出的全仓 `check_test_includes.py`、`platform_guard.py`）。
- 未执行覆盖率构建（`tools/coverage_report.py --gate` 未在本次运行；新增 TU/负向已登记契约标记与 §13，覆盖率台账沿用既有 §4 记录）。
- 未执行 MSVC/`/std:c++14` 构建；`-m32` 未跑完整 gtest TU；未对 `std::move(cxx14::unique_ptr)` 做兼容性修复（既有 move 载体设计边界，见 §5 B-1.1.8-4）。
- 未运行 `git commit`/切分支/远程机（遵守铁律）；repo 内其它 worker 的未提交改动未触动、未纳入验证。

## 8. 跨模块风险交接

1. **`aligned_storage` 1..256 桶边界（owner: type_traits；platform 的 `aligned_buffer` 只读）**：`make_shared<alignas(>256)>`/`allocate_shared<alignas(>256)>` 因 `detail/platform/support/aligned_buffer.hpp:35-36` 复用 `cxx14::aligned_storage<sizeof(T), alignment_of<T>::value>` 而编译期硬失败；`aligned_storage` 默认对齐/桶覆盖已有 memory 报告（task-197 §8）登记。smart_ptr 侧以 NEG-29/30 锁定诚实硬失败；若后续 type_traits/platform 扩桶，需同步解除本两条负向并更新 §13/§5。**不阻塞本任务**。
2. **`make_unique` 超对齐不保证（owner: smart_ptr/全局 `operator new`；C++14 标准限制）**：`make_unique<alignas(64)>` 走 `::new`（`mod64=48`），GCC 6.4 同；对齐需求应使用 `allocate_shared<T>(allocator<T>)`（已过 `new_allocator` over-aligned 分支）或用户自管。属 B-1.1.8-4，不在本任务扩 aligned new。
3. **`cxx14::move`/`tag` 载体（move 模块既有设计）**：`cxx14::unique_ptr` 在 C++14 档仍经 `tag<unique_ptr>` 载体移动，`std::move(up)` 编译失败（private copy ctor）；这不是 1.1.8 引入（1.1.x 既有口径），本任务未改。若 1.1.8 全局要求 C++14 用户可用 `std::move`，需 move/smart_ptr 跨模块统一评估；本报告仅登记事实，供 lead 决策。
4. **`-fno-exceptions` 修复的连带影响**：`shared_ptr_base.hpp` 修复后 `smart_ptr.hpp`/`memory.hpp` 在 `-fno-exceptions` 下可编译；memory 模块 task-197 报告已记「`memory.hpp` 因 `smart_ptr.hpp` 失败」，现该阻塞解除（memory 报告未回改；如需可在汇总时说明）。
5. **共享平台头/平台文件**：本模块未改 `include/cxx14/detail/platform/**`；`aligned_buffer.hpp`、`compiler.hpp`、`attributes.hpp`、`override_spec.hpp` 仅只读引用，无共享平台风险。
6. **其它 worker 未提交改动**：未触及、未回滚；`platform_guard.py --gate` 全仓 10 项 FAIL 0（含其它模块当前树）说明未互相破坏。

## 9. 结论

- smart_ptr 模块 1.1.8「标准属性 / 对齐 / TLS」审计完成：**P0=2 均修复并验证**（`shared_ptr_base.hpp` +36/-3，公开面 0 语义变更）；对齐/TLS P0=0，B 边界 4 项登记（B-1.1.8-1…4），C/D 0；契约仍 47 行。
- 交付物：① P0 修复 + 正向 TU 1 个（946 行 / 6 TEST / 69 标记）/负向 4 条（28→32）；② `docs/test-contract/smart_ptr.md` 同步（§0/§1/§3/§6/§13）；③ 本报告；④ 独立构建 + `ctest -R smart_ptr` 25/25、严格档 6/6×2、负向 32/32×2、purity 16/16、contract 5/5、`check_test_includes` PASS、`platform_guard` FAIL 0、`git diff --check` rc=0（全部本机真实执行；未执行项见 §7 声明）。
- 遗留：跨模块项（§8 1–4）不阻塞；本模块无未关闭任务项。
