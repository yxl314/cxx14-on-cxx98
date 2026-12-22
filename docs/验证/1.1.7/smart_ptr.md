# smart_ptr 模块 1.1.7 审查报告（virtual / override / final 接口属性族）

- 模块：smart_ptr（公开聚合头 `include/cxx14/smart_ptr/smart_ptr.hpp`；本任务改动集中在 `include/cxx14/smart_ptr/shared_ptr_base.hpp`：`bad_weak_ptr`、`_Sp_counted_*` 计数块、`_Sp_alloc_rebind`、`_Sp_ebo_helper`）
- 任务：`task-164`（owner worker-6，1.1.7 审查线程池；顺序 task-164 smart_ptr → task-177 memory）
- 分支 / 基线提交：`ver117/integration` @ `e282d19b`（只读基线；未 commit / 未切分支 / 未建 worktree）
- 审查日期：2026-12-21
- 工作树基线：`git status --short` 显示 1.1.7 启动后 T0/T1（`override_spec.hpp`、`platform.hpp`、`run_negative_tests.py`）与其它 worker 模块已有并发改动；本任务仅改/新增下列文件：
  - `include/cxx14/smart_ptr/shared_ptr_base.hpp`（+40 / −20，2310 → 2330 行；其余 4 个公开头 36/1017/329/1420 未动，5 头合计 5132 行）
  - `tests/unit/smart_ptr/smart_ptr_virtual_dispatch_test.cpp`（新增，370 行，5 TEST / 70 `EXPECT_*` / 15 `ASSERT_*` / 12 处 `// CONTRACT:`）
  - `tests/cxx14/smart_ptr/smart_ptr_cxx14_virtual_override_final_test.cpp`（新增，721 行，2 suite / 5 TEST / 151 `EXPECT_*` / 20 `ASSERT_*` / 19 `static_assert` / 16 处 `// CONTRACT:`）
  - `tests/negative/smart_ptr/neg_bad_weak_ptr_what_wrong_override.cpp`、`neg_control_block_ptr_final_derive.cpp`、`neg_control_block_deleter_final_derive.cpp`、`neg_control_block_inplace_final_derive.cpp`（新增，4 文件 85 行，均 `NEG-STD: c++14`）
  - `docs/test-contract/smart_ptr.md`（同步 §0/§1/§3/§6 + 新增 §12；339 → 392 行）
  - `docs/验证/1.1.7/smart_ptr.md`（新增，本报告）
- 独立构建/验证目录：`/tmp/cxx14-117-worker6`（`build/` 为独立 CMake 构建树；gtest 1.8.1 源编译，`-isystem` 引入；未使用共享 `build-1.1.6`/`build-1.1.7`，未与其它 worker 并发跑全量构建）。

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **1**：用户 `final` 分配器经 `allocate_shared` / `shared_ptr(ptr, deleter, alloc)` 触发库头硬错误（`_Sp_alloc_rebind` 继承 final 分配器） | 已修复：`_Sp_alloc_rebind` 由继承改为成员组合转接；红→绿证据见 §3 |
| **P1 / P1-B** | **0** | 无 C++98 可近似未做项；无降级处理 |
| **P2** | **0** | 契约 §12、本报告、正向/负向用例随本任务闭环；`docs/验证/1.1.6/smart_ptr.md` 为历史快照不回改 |
| **B 类边界** | **6（B-1…B-6）** | C++98/C++11 无 `override`/`final` 关键字、`is_final` 不提供公开接口、内部 final 非公开契约面、异常规范保持 1.1.5 口径、宿主 std 只对拍行为语义、final 分配器 P0 修复的兼容边界（§4） |
| **C 类（明确不提供）** | 1 | `is_final` 维持 C 类不提供（不新增公开接口/不伪装 `false_type`）；仅用 T0 `CXX14_DETAIL_IS_FINAL` 内部入口 |

- **P0 判定依据**：用户写 `struct FinalAlloc final { ... };`（C++14 合法，`final` 类可作 allocator）并调用 `cxx14::allocate_shared<int>(FinalAlloc<int>(), 1)` 或 `cxx14::shared_ptr<int>(new int(1), Del(), FinalAlloc<int>())` 时，库内部 `_Sp_alloc_rebind<_Alloc, _Sp_counted_ptr_inplace<...>>` 以 `public __alloc_rebind<...>::type` 继承该 final 分配器 → “cannot derive from final base”硬错误，符合标准的用法不可编译。范围 §4.2 smart_ptr 行点名的唯一 P0 候选命中。
- **范围对照**：`接口属性审查范围.md` §4.2 smart_ptr 行（`_Sp_alloc_rebind` 修前 `:282-291`/`:282`、内部 final 3、override 缺口）；§4.4 内部 final 候选 smart_ptr 3 项（本模块写域，已落盘）；6 个公开多态类中 smart_ptr 仅 `bad_weak_ptr`（虚析构/`what()` 齐全，无 P0）；`is_final` 为 C 类不提供；`-Wsuggest-override` 伞头修前 11 条 → 修后 0 条。
- **验证概览**：新 C++14 TU 5/5、新 unit TU 5/5（g++ 与 clang++ 严格档）；`ctest -R smart_ptr` **24/24 PASS**（15 unit + 4 regression + 5 cxx14）；负向 28/28（g++ 与 clang++，含新增 4 条 `NEG-STD: c++14`）；既有 unit 15 TU/163 TEST、cxx14 5 TU/32 TEST、regression 4 TU/4 TEST 全 PASS；`test_purity.py --module smart_ptr --gate` 16 项 FAIL 0；`check_contract_refs.py --repo . --module smart_ptr` 5/5 PASS（47 行、213 标记/19 文件）、全仓 23/23 PASS；`check_test_includes.py` PASS（1263）；`check_license_headers.py` total=978/derived=68/self=910/bad=0；`platform_guard.py --gate` FAIL 0；`git diff --check` rc=0；依赖模块冒烟 6/6 PASS。

## 1. 审计口径与范围

### 1.1 判定口径（与 `docs/1.1.7计划书.md` §6 / `接口属性审查范围.md` §4.3 一致）

- **P0**：公开多态类虚析构缺失/异常规范错误；纯虚未实现；覆盖签名/返回型/异常规范错误；`override` 未生效；`CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL` 在 C++14 被清空或破坏 C++98/严格档构建；用户 `final` 触发库头硬错误；C++98/严格档回归。
- **P1**：C++98 可近似但本轮未做（本模块 0 项）。
- **P1-B / B**：C++98/平台载体边界，不写 A（本模块 B-1…B-6）。
- **P2**：测试/契约/文档（本任务随写域完成）。
- **C**：明确不提供（`is_final`）。

### 1.2 审计对象与写域

- 写域（task-164 writeScopes）：`include/cxx14/smart_ptr`、`tests/cxx14/smart_ptr`、`tests/unit/smart_ptr`、`tests/negative/smart_ptr`、`docs/test-contract/smart_ptr.md`、`docs/验证/1.1.7/smart_ptr.md`。
- 只读对照：GCC 6.4 参考头 `third_party/gcc-6.4/reference/bits/{shared_ptr,shared_ptr_base}.h`（另 `unique_ptr.h`/`shared_ptr_atomic.h` 复核无 virtual）；`docs/接口属性审查范围.md` §4、`docs/1.1.7计划书.md` §4、`docs/铁面测试规范.md`、`tests/cxx14/README.md`、`docs/验证/1.1.5/smart_ptr.md`、`docs/验证/1.1.6/smart_ptr.md`。
- T0/T1 依赖（lead 已完成，task-161/162；本任务只读引用）：
  - `include/cxx14/detail/platform/compiler/override_spec.hpp`：`CXX14_DETAIL_OVERRIDE` / `CXX14_DETAIL_FINAL`（C++14+ 展开，C++98/C++11 为空）与 `CXX14_DETAIL_IS_FINAL(_Tp)`（GCC<4.7 回退 0，否则 `__is_final(_Tp)`）；由 `platform.hpp` include，业务头显式 include 亦可（`shared_ptr_base.hpp:91`）。
  - `tools/run_negative_tests.py`：支持 `NEG-STD: c++14`（缺省 `c++98`），自动以 `-std=c++14` 编译负向用例。
- 基线环境：宿主 `g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`clang++ 22.1.2`（Ubuntu 26.04.1 LTS x86_64）；严格档统一 `-O2 -Wall -Wextra -Werror -pedantic-errors`（unit/regression 用 `-std=c++98`，cxx14 用 `-std=c++14`）。GCC 6.4 仅源码对照，未实机。

### 1.3 检查面与结构扫描（修复前基线）

1. **公开多态类 / 虚析构 / 异常规范 / 访问控制**（范围 §4.2：`bad_weak_ptr`）：
   - `shared_ptr_base.hpp:326-334`（修前行号 306-314）：`class bad_weak_ptr : public ::std::exception`；`virtual char const* what() const CXX14_DETAIL_NOEXCEPT`；`virtual ~bad_weak_ptr() CXX14_DETAIL_NOEXCEPT`；均为 `public`。
   - 结论：虚析构存在、异常规范为 C++14 `noexcept`（`noexcept_spec.hpp:27`）/C++98 `throw()`（`:29`）、`what()` 覆盖正确、访问控制 public；**无 P0**。`shared_ptr`/`weak_ptr`/`unique_ptr`/`enable_shared_from_this` 均非多态类；`shared_ptr_atomic.hpp` 仅 `_Sp_locker`（无虚函数）。
   - 对照 GCC 6.4 `shared_ptr_base.h` `bad_weak_ptr`（`what() const noexcept override`、`~bad_weak_ptr() noexcept`）。
2. **内部类 final 候选**（范围 §4.4：smart_ptr 3 项）：
   - `_Sp_counted_ptr`（修前 `:593`）、`_Sp_counted_deleter`（`:665`）、`_Sp_counted_ptr_inplace`（`:734`）：修前均无 `final`；对照 GCC 6.4 `shared_ptr_base.h:364`、`:431`、`:497` 均为 `final`。
   - `_Sp_counted_base`（`:343`）、`_Sp_ebo_helper`（`:636`）、`_Mutex_base<_Lp>`（`:324`）为非 final 抽象/基类（GCC 6.4 同样非 final），不标 final。
3. **override 缺口**：修前 `shared_ptr_base.hpp` 虚函数站点（不含 `_Sp_counted_base` 纯虚/接口声明）：`bad_weak_ptr::what()` `:309`、`~bad_weak_ptr()` `:312`；`_Sp_counted_ptr` `:600/:604/:608`；`_Sp_counted_deleter` `:696/:700/:708`；`_Sp_counted_ptr_inplace` `:808/:815/:824`。其中 `-Wsuggest-override`（g++ 15.2 伞头 TU + `-std=c++14`，`-Werror` 下计为 error）报 **11 条**：`functional/function.hpp:105` ×1（其它模块）+ `shared_ptr_base.hpp` 10 条（`:309` ×1，`:601`/`:605`/`:609` 各 ×3 个 `_Lock_policy` 实例化；析构函数不被该告警提示；deleter/inplace 的虚覆盖在实例化其模板的 TU 中覆盖）。对照 GCC 6.4 全部虚覆盖均带 `override`/`noexcept`。
4. **EBO 的 `__is_final` 入口**：修前 `_Sp_ebo_helper` `:636` 直接调用编译器内建 `__is_final(_Tp)`（未走 T0 平台宏；1.1.7 要求改用 `CXX14_DETAIL_IS_FINAL`，GCC<4.7 可回退 0）。
5. **final 分配器 P0**：`_Sp_alloc_rebind`（修前 `:282-291`，`class` 行 `:282`）`class _Sp_alloc_rebind : public __alloc_rebind<_Alloc, _Up>::type`；当 `_Alloc` 为 final 类，`__alloc_rebind<_Alloc, _Sp_counted_ptr_inplace<...>>::type` 仍为 final → 派生 final 基类硬错误（§3）。GCC 6.4 无该适配器：`shared_ptr_base.h:450`/`:512` 直接 `using __allocator_type = __alloc_rebind<_Alloc, _Sp_counted_*>`，不派生。
6. **负向/无变化面**：`unique_ptr.hpp`/`shared_ptr.hpp`/`shared_ptr_atomic.hpp`/`smart_ptr.hpp` 无 `virtual`/`override`/`final` 站点、无 `__is_final`；`CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL` 修前在 smart_ptr 0 引用（导致 T0 `CXX14_DETAIL_FINAL` 在 platform_guard 报死宏，本任务落盘 3 处后消除）。
7. **1.1.5/1.1.6 语义保持**：1.1.5 的 noexcept/terminate 死亡测试（`unique_ptr_test.cpp` 的 `reset_throwing_deleter_terminates`、`move_assign_throwing_deleter_copy_terminates`）与 1.1.6 的 16 站 `constexpr`/nullptr 族全部未动，均 PASS；本轮 `shared_ptr_base.hpp` diff 无任何 `noexcept`/`CXX14_DETAIL_NOEXCEPT` 增删。

### 1.4 与 GCC 6.4 对照摘要

| 审计项 | GCC 6.4 | cxx14 修前 | cxx14 修后 |
|---|---|---|---|
| final 分配器经 `allocate_shared` | 直接 `__alloc_rebind` 别名（`shared_ptr_base.h:450/512`），可用 | 硬错误（`:282` 派生 final） | 可用（成员组合转接） |
| 内部 3 计数块 `final` | `:364/:431/:497` `final` | 缺 | `CXX14_DETAIL_FINAL` |
| 计数块 9 处虚覆盖 | 全部 `override`/`noexcept` | 缺 `override` | `CXX14_DETAIL_OVERRIDE` |
| `bad_weak_ptr` 虚析构/`what()` | `override`/`noexcept` | 缺 `override` | `CXX14_DETAIL_OVERRIDE` |
| EBO final 判定 | `!__is_final(_Tp) && __is_empty(_Tp)`（`shared_ptr_base.h:390` 附近） | 直接 `__is_final(_Tp)` | T0 `CXX14_DETAIL_IS_FINAL(_Tp)` |
| 公开多态类虚析构 | `bad_weak_ptr` 齐全 | 齐全 | 齐全（无 P0） |
| `shared_ptr_atomic.h` 虚函数 | 0 | 0 | 0 |
| `-Wsuggest-override`（伞头） | — | 11 条（含 functional 1 条） | **0 条** |

## 2. 修改文件清单

| 文件 | 变更 | 行数/规模 |
|---|---|---|
| `include/cxx14/smart_ptr/shared_ptr_base.hpp` | include T0 `override_spec.hpp`（`:91`）；`_Sp_alloc_rebind` 改成员组合（`:291-312`，+40/−20）；`bad_weak_ptr::what()`/`~bad_weak_ptr` 加 `CXX14_DETAIL_OVERRIDE`（`:329`/`:332`）；3 个计数块 `CXX14_DETAIL_FINAL`（`:613`/`:685`/`:754`）与 9 处 `CXX14_DETAIL_OVERRIDE`（`:621/625/629`、`:717/721/729`、`:829/836/845`）；`_Sp_ebo_helper` 改 `!CXX14_DETAIL_IS_FINAL(_Tp)`（`:656`）；注释更新 | 2310 → 2330 行（+40/−20） |
| `tests/unit/smart_ptr/smart_ptr_virtual_dispatch_test.cpp` | 新增 C++98 单元测试（虚析构经基类删除、`what()` 虚派发、`bad_weak_ptr` 异常层级） | 370 行 / 5 TEST |
| `tests/cxx14/smart_ptr/smart_ptr_cxx14_virtual_override_final_test.cpp` | 新增 C++14 对拍测试（final 分配器/删除器/元素/ESFT、多态派发与虚析构、override 正例、异常层级） | 721 行 / 5 TEST |
| `tests/negative/smart_ptr/neg_bad_weak_ptr_what_wrong_override.cpp` 等 4 文件 | 新增 `NEG-STD: c++14` 负向（override 错签名、3 个计数块 final 不可派生） | 85 行 / 4 条 |
| `docs/test-contract/smart_ptr.md` | §0 行数/计数、§1 测试列与 1.1.7 注记、§3 NEG-25…NEG-28、§6 计数、新增 §12 | 339 → 392 行 |
| `docs/验证/1.1.7/smart_ptr.md` | 本报告 | 新增 |

未改：其它 4 个公开头、`include/cxx14/detail/smart_ptr/**`、共享平台头、CMake、tools、根文档、版本号、其它模块；未 commit / 未切分支。

## 3. P0 修复：`_Sp_alloc_rebind` 派生 final 分配器

### 3.1 现象与根因

- 用户代码（符合 C++14 `[class.derived]/1`，final 类可正常作 allocator 类型实参）：
  ```cpp
  struct FinalAlloc final
  {
    typedef int value_type;
    template<typename U> struct rebind { typedef FinalAlloc<U> other; };
    FinalAlloc() { }
    template<typename U> FinalAlloc(const FinalAlloc<U>&) { }
    int* allocate(std::size_t n) { ... }
    void deallocate(int* p, std::size_t n) { ... }
  };
  cxx14::shared_ptr<int> p = cxx14::allocate_shared<int>(FinalAlloc<int>(), 7);
  ```
- 根因：`_Sp_alloc_rebind<_Alloc, _Up>` 通过继承 `__alloc_rebind<_Alloc, _Up>::type` 适配控制块分配器；`__alloc_rebind` 对带嵌套 `rebind` 的分配器返回 `FinalAlloc<_Sp_counted_ptr_inplace<...>>`（仍为 final 类），继承 final 基类 → 编译错误；`allocate_shared`（`:948` 等）与 `shared_ptr(ptr, deleter, alloc)`（`:1149`）两条路径均受影响。属于“用户 final 触发库头硬错误”的 P0。

### 3.2 修复内容（`shared_ptr_base.hpp:291-312`）

- 改为**成员组合转接**：`class _Sp_alloc_rebind` 不再继承 `_Base`（`typedef typename __alloc_rebind<_Alloc, _Up>::type _Base`）；成员 `_Base _M_alloc`；暴露 `value_type`、默认/转换构造、`allocate(n)`、`deallocate(p, n)` 转发给 `_M_alloc`；不再派生自 allocator 实体。
- 接口面兼容性：`__allocated_ptr` 只依赖 `value_type`/`allocate`/`deallocate`（见 `detail/container/allocated_ptr.hpp`），且 C++98 最小分配器（`CountingAlloc`/`tracking_allocator` 等，无 `allocator_traits`）直接路径保持可用；`_Sp_counted_ptr_inplace`/`_Sp_counted_deleter` 仍以 `allocator_traits<_Alloc>`（原始 `_Alloc`，非 `_Sp_alloc_rebind`）做元素 construct/destroy，未改。
- 语义保持：默认构造/转换构造、钩子计数（allocate/deallocate 各 1 次）、异常回滚路径、`allocate_shared` 0~8 元与 `ref/cref` 解包全部不变；未改 `noexcept`、未新增公开接口。
- 对 GCC 6.4 对齐：GCC 无本适配器、直接 `__alloc_rebind` 别名；本修复消除“继承 final 分配器”的附加限制，行为与标准/GCC 6.4 一致。

### 3.3 红→绿证据

| 探针 | 修复前（`/tmp/cxx14-117-worker6/base_include` 快照，基线头） | 修复后（当前 `include/`） |
|---|---|---|
| `/tmp/cxx14-117-worker6/p0_alloc.cpp`（final 分配器驱动 `allocate_shared`/`shared_ptr(ptr,deleter,alloc)`，g++ 15.2 严格档 C++14） | **FAIL**：`base_include/cxx14/smart_ptr/shared_ptr_base.hpp:282:9: error: cannot derive from 'final' base 'FinalAlloc<cxx14::_Sp_counted_ptr_inplace<int, FinalAlloc<int>, cxx14::_S_atomic> >' in derived type 'cxx14::_Sp_alloc_rebind<...>'` | g++ 编译 0 告警 rc=0；运行 rc=0（allocate/deallocate 各 1 次、元素值/计数正确）；clang++ 22.1.2 严格档同样 rc=0 |
| `/tmp/cxx14-117-worker6/p0_final_empty.cpp`（final 空删除器 + final 空分配器 + final `enable_shared_from_this`，覆盖 `_Sp_ebo_helper` 的 `CXX14_DETAIL_IS_FINAL` 路径） | 基线（继承 final 分配器）同样 FAIL | g++/clang++ 严格档 rc=0，运行输出 `ok`，钩子计数均衡 |
| `/tmp/cxx14-117-worker6/final_internal.cpp`/`final_internal_deleter.cpp`/`final_internal_inplace.cpp`（派生 `_Sp_counted_ptr`/`_Sp_counted_deleter`/`_Sp_counted_ptr_inplace`） | 基线头均编译通过 rc=0（无 final 属性，可派生） | 当前头 g++ 15.2 报 `cannot derive from 'final' base ... in derived type 'D1/D2/D3'`、clang++ 22.1.2 报 `base '...' is marked 'final'`，均 rc=1（与 §5 负向 NEG-26…28 一一对应） |

## 4. 属性补齐、B 类边界与未规定项

### 4.1 属性补齐（`shared_ptr_base.hpp`，行为语义不变）

| 项 | 落点（现行行号） | 说明 |
|---|---|---|
| `CXX14_DETAIL_OVERRIDE`（11 处） | `:329`、`:332`；`:621/625/629`；`:717/721/729`；`:829/836/845` | `bad_weak_ptr::what()`/虚析构 + 3 个计数块的 `_M_dispose`/`_M_destroy`/`_M_get_deleter`；C++14 展开 `override`（错签名由 NEG-25 锁定拒绝），C++98/C++11 为空 |
| `CXX14_DETAIL_FINAL`（3 处） | `:613`、`:685`、`:754` | `_Sp_counted_ptr`/`_Sp_counted_deleter`/`_Sp_counted_ptr_inplace`；C++14 展开 `final`（派生由 NEG-26…28 锁定拒绝），C++98/C++11 为空 |
| `CXX14_DETAIL_IS_FINAL` | `:656` | `_Sp_ebo_helper` 的 `bool __use_ebo = !CXX14_DETAIL_IS_FINAL(_Tp) && __is_empty(_Tp)`：final 空删除器/分配器/ESFT 不 EBO、行为仍正确；非 final 空类 EBO 不变 |
| T0 include | `:91` | `#include <cxx14/detail/platform/compiler/override_spec.hpp>`（与多数编译单元经 `platform.hpp` 已含不冲突，header-only 单头 TU 亦可） |

### 4.2 标准未规定 / 契约选择（B 类边界，保留 B）

| # | 边界 | 说明 / 证据 |
|---|---|---|
| B-1 | C++98/C++11 无 `override`/`final` 关键字 | T0 宏在 C++14+ 展开、C++98/C++11 空；C++98 行为语义由 `smart_ptr_virtual_dispatch_test.cpp` 覆盖（虚析构/虚派发/异常层级），属性关键字本身只在 C++14 档检查（NEG-25…28 带 `NEG-STD: c++14`）；C++98 严格档全部既有测试通过 |
| B-2 | `is_final` 不求值 / 不提供 C 类公开接口 | 不新增 `cxx14::is_final`；仅内部 `CXX14_DETAIL_IS_FINAL` 驱动 EBO；不对拍宿主 `std::is_final`；契约 U/S/A/B 行数保持 47 |
| B-3 | 内部计数块类非公开契约面 | `_Sp_counted_*` 的 `final`/`override` 仅锁定实现属性（负向 NEG-26…28），不承诺公开派生面；测试不引用 `CXX14_DETAIL_*`/`cxx14::detail::` |
| B-4 | 内部 final/override 与用户可派生类型无冲突 | 用户多态基类/派生类（非 final）可正常继承、虚派发、经基类指针删除；C++14 对拍与 C++98 unit 三层派生用例覆盖 |
| B-5 | 异常规范保持 1.1.5 口径 | 本轮 diff 不含任何 `noexcept`/`CXX14_DETAIL_NOEXCEPT` 增删；1.1.5 的 terminate 死亡测试（U7/U8，B-12）与 1.1.6 的 `noexcept` 声明断言继续 PASS；虚覆盖不改变异常规范 |
| B-6 | 宿主 std 对拍不绑定实现定义差异 | C++14 测试只对拍行为语义（计数、生命周期、派发、异常层级、分配钩子均衡），不绑定 `what()` 文案、控制块布局/EBO 大小、虚成员指针相等性、对象地址/哈希值等实现定义细节 |

- 其它未规定/既有边界（不变）：`shared_ptr`/`unique_ptr` 的 `tag<T>` 载体、copy-init/按值返回（1.1.6 B-1）、安全 bool、0~8 元 arity 等 1.1.6 及以前边界全部保留原文口径，未升级/降级。
- 1.1.6 `constexpr`/nullptr 族 16 站与 C++14 `unique_ptr(nullptr_t)` 三形态未动；`docs/验证/1.1.6/smart_ptr.md` 行号引用为历史快照不回改。

## 5. 测试整改与负向

### 5.1 新增 `tests/unit/smart_ptr/smart_ptr_virtual_dispatch_test.cpp`（C++98，370 行 / 5 TEST）

- `TEST(SmartPtrVirtualDispatch, SharedPtrPolymorphicDeleteAndDispatch)`（CONTRACT S2/S8/S14）：多态基类经 `shared_ptr`（raw new / `allocate_shared` / `make_shared`）虚派发与经基类指针删除（虚析构）计数正确。
- `TEST(SmartPtrVirtualDispatch, UniquePtrPolymorphicDeleteAndConvertingMove)`（CONTRACT U2/U5/U6）：多态基类经 `unique_ptr` 虚派发、经基类指针删除、派生→基转换移动。
- `TEST(SmartPtrVirtualDispatch, BadWeakPtrVirtualDestructorThroughBasePointer)`（CONTRACT S20）：`bad_weak_ptr` 派生对象经基类指针 `delete` 调派生析构；`what()` 经基类指针/引用虚派发；可按 `std::exception` 捕获。
- `TEST(SmartPtrVirtualDispatch, BadWeakPtrWhatDispatchesThroughMemberPointer)`（CONTRACT S20）：`what()` 经成员函数指针虚派发；不比较虚成员函数指针相等性，只比较调用结果。
- `TEST(SmartPtrVirtualDispatch, ExpiredWeakAndUnownedFromThisThrowBadWeakPtr)`（CONTRACT S5/S16/S19/S20）：过期 `weak_ptr` 构造 `shared_ptr` 抛 `bad_weak_ptr`；未绑定 owner 的 `shared_from_this()` 抛 `bad_weak_ptr`；均可按 `bad_weak_ptr` 与 `std::exception` 捕获。
- 仅 `#include <cxx14/smart_ptr/smart_ptr.hpp>` + C++98 兼容头 + gtest；`what()` 文本比较用本地 `SameText` 辅助（**非 `std::strcmp` oracle**，purity R10 检查通过）。

### 5.2 新增 `tests/cxx14/smart_ptr/smart_ptr_cxx14_virtual_override_final_test.cpp`（C++14，721 行 / 5 TEST / 19 `static_assert`）

- `TEST(SmartPtrCxx14Final, FinalAllocatorAndDeleterPaths)`（CONTRACT S15/S3/S14）：final 空/非空分配器驱动 `allocate_shared` 与 `shared_ptr(ptr, deleter, alloc)`，final 空删除器、final 元素、final `enable_shared_from_this` 派生类；与宿主 `std` 同路径对拍计数/生命周期/钩子均衡（P0 回归）。
- `TEST(SmartPtrCxx14Final, FinalEmptyDeleterWithUniquePtrAndEsftOwnership)`（CONTRACT S15/S19）：final 空删除器用于 `unique_ptr`、final `enable_shared_from_this` 所有权路径；`is_final` 由编译期断言锁定。
- `TEST(SmartPtrCxx14VirtualOverride, BadWeakPtrOverridesAndVirtualDestructor)`（CONTRACT S20）：`bad_weak_ptr` 合法覆盖（`override` 正例）与经基类指针派发/虚析构；与 `std::bad_weak_ptr` 对拍多态性/虚析构/可捕获性（不绑定文案）。
- `TEST(SmartPtrCxx14VirtualOverride, PolymorphicDeleteAndDispatchThroughSmartPointers)`（CONTRACT U2/U5/U6/S2/S8/S14）：多态基类经 `shared_ptr`/`unique_ptr`/`allocate_shared`/`make_shared` 虚派发与经基类指针删除（虚析构）；final 与非 final 多态层次覆盖，与 `std` 对拍。
- `TEST(SmartPtrCxx14VirtualOverride, ExpiredWeakThrowsAsExceptionHierarchy)`（CONTRACT S5/S16/S19/S20）：过期 weak 构造 `shared_ptr` 与未绑定 owner 的 `shared_from_this()` 抛 `cxx14::bad_weak_ptr`，可分别按 `bad_weak_ptr`/`std::exception` 捕获；final ESFT 已绑定 owner 成功后计数共享；与 `std::bad_weak_ptr` 对拍。
- 静态断言（19 处）：`final` 类不可派生（`is_final` 不提供 → 以 `static_assert` 锁定编译器 `final` 语义落实/`__is_final` 路径）、`noexcept` 声明、traits/转换约束；只经公开聚合头，不引用内部名；`// CONTRACT: smart_ptr:<行>` 16 处（行号见契约 §12.3）。
- 未写入宿主 std 实现定义差异断言（`sizeof`/地址/哈希值/文案/虚成员指针相等性均不断言）。

### 5.3 新增负向 4 条（`tests/negative/smart_ptr/`，均 `NEG-STD: c++14`）

| # | 文件 | 锁定 |
|---|---|---|
| NEG-25 | `neg_bad_weak_ptr_what_wrong_override.cpp` | `bad_weak_ptr::what()` 错签名（缺 `const`）标 `override` 必须被拒（`does not override\|hides virtual member function`） |
| NEG-26 | `neg_control_block_ptr_final_derive.cpp` | 派生 `_Sp_counted_ptr` 必须被拒（`cannot derive from .final.\|is marked .final.`） |
| NEG-27 | `neg_control_block_deleter_final_derive.cpp` | 派生 `_Sp_counted_deleter` 必须被拒 |
| NEG-28 | `neg_control_block_inplace_final_derive.cpp` | 派生 `_Sp_counted_ptr_inplace` 必须被拒 |

- 诊断行均以 `// NEG-LINE` 对齐（g++/clang++ 实测诊断落在同一行）；既有 NEG-01…NEG-24 未弱化/未删除；`run_negative_tests.py --module smart_ptr` g++/clang++ 均 **28/28 PASS、FAIL 0**。

### 5.4 既有测试

- `tests/unit/smart_ptr/` 15 个测试 TU / 163 TEST（+1 辅助 TU `shared_ptr_test_allocation.cpp`）——C++98 严格档全 PASS；含 1.1.5 死亡测试 `reset_throwing_deleter_terminates`、`move_assign_throwing_deleter_copy_terminates`（terminate 语义保持）。
- `tests/cxx14/smart_ptr/` 5 TU / 32 TEST（含 1.1.6 constexpr 6 TEST + 1.1.7 5 TEST）——C++14 严格档全 PASS。
- `tests/regression/smart_ptr/` 4 TU / 4 TEST——全 PASS；未删/未弱化/未跳过任何既有测试。

## 6. 真实轻量验证（2026-12-21，独立路径 `/tmp/cxx14-117-worker6`）

| # | 命令/探针 | 结果 |
|---|---|---|
| 1 | P0 修复前：`g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -I/tmp/cxx14-117-worker6/base_include -fsyntax-only p0_alloc.cpp` | 失败（预期）：`shared_ptr_base.hpp:282:9: error: cannot derive from 'final' base 'FinalAlloc<...>' ...` |
| 2 | P0 修复后：`p0_alloc.cpp`、`p0_final_empty.cpp` × g++/clang++ 严格档（C++14）编译+运行 | 均 rc=0；`p0_final_empty` 输出 `ok`；钩子计数均衡 |
| 3 | 新 TU 独立编译+运行（g++ / clang++ 严格档，gtest 1.8.1 源编译库 `gtest-all.o`/`gtest_main.o`） | C++14 TU：g++/clang++ 各 **5/5 PASS**；C++98 unit TU：g++/clang++ 各 **5/5 PASS** |
| 4 | `cmake -S . -B /tmp/cxx14-117-worker6/build -DCMAKE_BUILD_TYPE=Debug` → `make -j4 <smart_ptr 全部 26 目标>` → `ctest --test-dir /tmp/cxx14-117-worker6/build -R smart_ptr -j4 --output-on-failure` | configure rc=0；build rc=0；**24/24 PASS**（15 unit + 4 regression + 5 cxx14） |
| 5 | 负向：`python3 tools/run_negative_tests.py --repo . --module smart_ptr --jobs 4 --cxx g++`；同 `--cxx clang++` | 均 **28 项 PASS、FAIL 0** |
| 6 | `python3 tools/test_purity.py --repo . --module smart_ptr --gate` | 16 项 **FAIL 0**（R10 非 C++14 断言禁用 `std::` oracle：C++98 unit 测试用本地 `SameText` 做 `what()` 文本比较、不在断言中使用 `std::strcmp`；C++14 测试用 `std::strcmp` 对拍；R1/R7/R14 等均 0 违规） |
| 7 | `python3 tools/check_contract_refs.py --repo . --module smart_ptr`；`python3 tools/check_contract_refs.py --repo .` | 5/5 PASS（47 行、213 标记/19 文件）；全仓 **23/23 PASS、FAIL 0** |
| 8 | `python3 tools/check_test_includes.py --repo .`；`python3 tools/check_license_headers.py --repo .`；`python3 tools/platform_guard.py --repo . --gate` | includes PASS（1263 条/0 细粒度）；license total=978 derived=68 self=910 bad=0；platform_guard 10 项 **FAIL 0**（`CXX14_DETAIL_FINAL` 零引用已随 3 处 final 落地消除） |
| 9 | `git diff --check`；`git diff --stat -- include/cxx14/smart_ptr docs/test-contract/smart_ptr.md` | rc=0（修掉 `shared_ptr_base.hpp:289` 行尾空白后）；shared_ptr_base +40/−20、contract 103 行变更 |
| 10 | `-Wsuggest-override` 对比（g++ 15.2 伞头 C++14 严格档 + `-Wsuggest-override`；基线快照 `base_include` vs 当前 `include`） | 修前：**11 条**（`functional/function.hpp:105` 1 条 + `shared_ptr_base.hpp` 10 条实例化告警）；修后：**0 条**（`-Werror` 通过，rc=0；functional 的 1 条已由 functional 模块修复） |
| 11 | 依赖模块冒烟（独立 build 树，另编 6 目标 + ctest）：`cxx14_test_unit_cxx14_umbrella_order_test`、`cxx14_test_unit_memory_memory_smoke_test`、`cxx14_test_cxx14_functional_functional_cxx14_a_review_test`、`cxx14_test_unit_concurrency_future_test`、`cxx14_test_unit_concurrency_condition_variable_test`、`cxx14_test_cxx14_concurrency_concurrency_cxx14_noexcept_test` | build rc=0；**6/6 PASS** |
| 12 | 红→绿：`final_internal.cpp`/`final_internal_deleter.cpp`/`final_internal_inplace.cpp` 派生 3 计数块 × g++/clang++ 严格档（C++14，`-I base_include` vs `-I include`） | 基线 6/6 rc=0（可派生）；当前 6/6 rc=1（`cannot derive from 'final' base` / `is marked 'final'`），与 NEG-26…28 一致 |

未执行/未覆盖：GCC 6.4 实机（仅源码对照）、MSVC/多机矩阵、`-m32`、全量 CTest/全仓构建（由集成统一执行）；`p0_alloc`/`p0_final_empty` 为独立探针非仓库测试；`std` 对拍只覆盖行为语义。

## 7. 跨模块登记与残余风险

1. **memory（task-177）边界**：`detail/container/allocator.hpp` 的 `__alloc_rebind` 本身不派生 final 类（只做类型选择），本 P0 由 smart_ptr 写域内 `_Sp_alloc_rebind` 组合化修复；memory 审查需确认 `allocator_traits`/`uses_allocator` 与 final 分配器组合的边界（如 `allocator_traits<FinalAlloc<T>>::rebind_alloc`）并登记到 memory 报告；`detail/memory/**` 属 memory 写域，本模块未动。
2. **functional**：修前伞头 `-Wsuggest-override` 的 `functional/function.hpp:105`（`bad_function_call::what()`）已由 functional 模块修复，当前伞头复测 0 条；本模块未越界修改。
3. **tuple/container**：`final` 空元素/EBO 的 `CXX14_DETAIL_IS_FINAL` 分别由 tuple（`tuple.hpp:884`）/container（`hashtable_policy.hpp`）写域处理；smart_ptr 在 `shared_ptr_base.hpp:656` 使用同一 T0 入口。
4. **platform_guard `CXX14_DETAIL_FINAL` 死宏**：本模块 3 处 `final` 落地后 `platform_guard.py --gate` 已 FAIL 0（无需 lead 额外处理）；若后续需求变更移除内部 final 标定，需同步该门禁登记。
5. **契约同步**：§0/§1/§3/§6/§12 已同步（行数 5132、unit 15 TU/163 TEST、cxx14 5 TU/32 TEST、负向 28、47 行契约、213 标记/19 文件）；`docs/API分析/api-comparison/smart_ptr.md` 无行数/行号相关过期项需改（本任务未动）；`docs/验证/1.1.6/smart_ptr.md` 为历史快照不回改。
6. **残余风险**：（a）`_Sp_alloc_rebind` 组合化依赖 `_Base` 提供 `value_type`/`allocate`/`deallocate` 与默认/转换构造——与 `__allocated_ptr` 及现有最小分配器约定一致，若未来引入仅提供 `allocator_traits` 而不提供成员 `allocate` 的分配器需另行适配（当前契约要求分配器满足 allocator_traits，且 `tracking_allocator`/`failing_allocator`/`cxx14::allocator` 均满足）；（b）GCC<4.7 下 `CXX14_DETAIL_IS_FINAL` 回退 0：final 空类型会走 EBO 继承，但 GCC<4.7 不支持 `final` 语法，实际无 final 类，语义无损；（c）B-5 的 terminate 语义与 1.1.5 B-12 一致、R2-S2 外部对拍仍待外部复核（既有登记，未变）；（d）C++14 `override`/`final` 属性仅在 C++14 档生效，C++98/C++11 档依赖行为测试（B-1）；（e）GCC 6.4 未实机、全量 ctest/MSVC/-m32 由集成执行。

## 8. 整改历史

| 日期 | 项 | 内容 |
|---|---|---|
| 2026-12-21 | task-164（worker-6） | 只读审计 → P0-1 `_Sp_alloc_rebind` final 分配器修复（红→绿）→ P1 属性补齐（override 11 处/final 3 处/EBO 改走 T0 `CXX14_DETAIL_IS_FINAL`）→ 新增 C++98 unit TU（5 TEST）+ C++14 对拍 TU（5 TEST）+ 负向 4 条（NEG-25…NEG-28）→ 契约 §12 同步 + 本报告 → 独立构建/ctest 24/24、负向 28/28（g++/clang++）、门禁全绿 |
| 2026-12-21 | lead 复核 | lead 发现 `shared_ptr_base.hpp:289` 行尾空白 → worker-6 修复（`git diff --check` rc=0）；lead 复跑门禁：includes 1240 PASS、license bad=0、purity FAIL 0、contract 5/5；platform_guard 仅剩 `CXX14_DETAIL_FINAL` 零引用（由本任务 3 处 final 落盘消除） |
