# smart_ptr 模块 1.1.9 审查报告（声明与链接）

> 轮次：1.1.9（声明/链接/ODR）；任务：**task-218**（owner: `w118b-2`）；工作区 `/home/wpx/桌面/tmp/cxx14-111-base`，分支 `ver119/integration`（1.1.8 基线 `1df01f22`，1.1.9 基线提交 `966ce70c`/工作区重建后当前 HEAD 以 `git log -1` 为准）；本报告所有结果为本机 2026-12-23 真实执行。
> 唯一参考基准：`third_party/gcc-6.4`（`include/c++/6/bits/` 与 `libstdc++-v3/include/bits/`，下称 GCC 6.4）；宿主 std（libstdc++ 15 / clang libstdc++）仅作标准强制可观察语义补充；实现定义项锁 GCC 6.4。
> 结论：**P0 = 3（已修）、P1 = 0（B 类新增/复核 5 项）、P2 = 4（已落地）+ F3 发布前复核修复 1 项（`__sp_unique_ptr_tag` 默认构造私有化）**；库头 3 文件 +62/-16 行（公开头 5211 行；F3 后 `shared_ptr_base.hpp` 2413）；契约 47→53 行（A 13 / B 40 / C 0 / D 0；正文 412→501 行），标记 288 个 / 21 文件；负向 32→35（含 NEG-35）；新增 2-TU 链接/ODR 用例 3 文件 / 5 TEST / 6 标记；g++ 15.2.0 / clang++ 22.1.2 严格档全量 26/26、负向 35/35、契约 5/5、纯度 16/16 全 PASS。

## 0. 结论摘要

- **范围**：`include/cxx14/smart_ptr/{shared_ptr.hpp,shared_ptr_base.hpp,unique_ptr.hpp,shared_ptr_atomic.hpp,smart_ptr.hpp}` + `include/cxx14/detail/smart_ptr/**`；公开头行数 36/1014/329/2413/1419＝**5211**（1.1.8：36/1017/329/2363/1420＝5165；task-218 主体 +35/-15，F3 追加 +27/-1，本轮合计 +62/-16 行，净 +46；F3 后 `shared_ptr_base.hpp` 第 337 行起整体下移 26 行）。对照 GCC 6.4 `bits/shared_ptr.h`、`bits/shared_ptr_base.h`、`bits/unique_ptr.h`、`bits/shared_ptr_atomic.h`、`ext/concurrence.h`。
- **P0-1（已修）`hash<unique_ptr<T,D>>` 缺 `__hash_base` 继承**：C++14 Hash 要求的 `argument_type`/`result_type` 缺失（GCC 6.4 `bits/unique_ptr.h:760-761` 继承 `__hash_base<size_t, unique_ptr<_Tp,_Dp>>`）。修前探针报 `'argument_type' in 'struct cxx14::hash<cxx14::unique_ptr<int> >' does not name a type`；修为继承 `detail::container::__hash_base<size_t, unique_ptr<_Tp,_Dp>>`（`unique_ptr.hpp:1163-1164`）。
- **P0-2（已修）`shared_ptr::owner_before` 显式转发器遮蔽基类重载**：修前 `shared_ptr.hpp` 自带两个模板转发（`shared_ptr<_Tp1>`/`weak_ptr<_Tp1>`），GCC 6.4 的 `shared_ptr` **不声明**自己的 `owner_before`，直接继承 `__shared_ptr` 的 `const __shared_ptr<_Tp1,_Lp>&` / `const __weak_ptr<_Tp1,_Lp>&` 两重载（`bits/shared_ptr_base.h:1447/1452`）。标准 `shared_ptr`/`weak_ptr` 实参修前经转发器可调用（标准强制语义未破坏），但公开头重载集与 GCC 6.4 不一致、`__shared_ptr`/`__weak_ptr` 实参（B1 组公开头内部类型）可观察不可用；按 1.1.9 P0（公开声明/重载集与 GCC 6.4 对齐）修复：删除转发器、恢复继承（`shared_ptr.hpp:213-218`）。
- **P0-3（已修）`unique_ptr`→`shared_ptr`/`__shared_ptr` 接管构造未约束（LWG 2399）**：修前 `is_constructible` 误报 true，且不匹配类型为硬错（`cannot convert 'const int*' to 'int*'`、`double*`→`int*`）而非 SFINAE；GCC 6.4 以 `_Convertible<typename unique_ptr<_Tp1,_Del>::pointer>` 约束（`bits/shared_ptr.h:96/261-264`、`bits/shared_ptr_base.h:957-966`）。修复：新增 `__sp_unique_ptr_tag`/`__sp_unique_ptr_convertible_enable`（`shared_ptr_base.hpp:337-367`，F3 后行号）并给两构造追加默认标签形参（`shared_ptr.hpp:393-399`、`shared_ptr_base.hpp:1503-1510`）；数组按 `remove_extent<_Tp>::type*` 保留本库既有 `shared_ptr<T[]>` 接受 `unique_ptr<T[]>`（B 边界）。
- **F3（发布前复核修复，非新增 P0 编号）`__sp_unique_ptr_tag` 默认构造私有化**：修前 `struct __sp_unique_ptr_tag { };` 为空聚合、默认构造 public，调用方 `shared_ptr<Base> sp(cxx14::move(u), {})`（及 `__shared_ptr` 同形态）把 `{}` 当第二实参接受；旧 1.1.8、GCC 6.4 与宿主 std 均拒绝。修复：`shared_ptr_base.hpp:337-341` 前置声明 `shared_ptr`/`__shared_ptr`（不带默认实参，后置声明补默认）；`:344-358` 标签默认构造 private、拷贝构造 public（AppleClang 严格 C++98 默认实参按值传参需要可拷贝），friend `cxx14::shared_ptr<_Tp>`/`cxx14::__shared_ptr<_Tp,_Lp>`；`shared_ptr<Base>` 与 `__shared_ptr<Base>` 的 `{}` 两编译器均报 private 构造，合法单实参与数组形态不变；新增负向 NEG-35。
- **P1 = 0**：无新增 P1 缺陷；B 类登记 5 项（数组接管扩展、数组哈希对象、`binary_function` 基类、锁池内部形态/`atomic_is_lock_free` 既有 A1、C++98 默认实参载体）。
- **P2 = 4**：2-TU 链接/ODR 用例（3 文件/5 TEST/6 标记 L1–L6）、负向 3 条（NEG-33/NEG-34/NEG-35，32→35）、契约 §0/§1 L 组/§3/§6/§7/§14 同步、本报告。F3 为发布前复核修复，单列于 P0 段（未新增 P0 编号）。
- **验证**：新 2-TU 两编译器 5/5；全量 26/26（cxx14 7 TU/43 TEST + unit 15 TU/163 TEST + 回归 4 TU/4 TEST）两编译器；负向 35/35 两编译器；契约 5/5；纯度 16/16；`git diff --check` rc=0；未做三机与独立 CMake/Ninja 全量 ctest（见 §8）。

## 1. 范围、口径与基线

- **轮次口径**：`接口属性审查范围.md` §6（1.1.9 专章：A 声明修饰/可见性；B 链接/ODR/跨 TU 地址一致/头文件非 inline 强符号；C 边界登记；P 级定义）；`docs/1.1.9计划书.md`；`docs/铁面测试规范.md`；`tests/cxx14/README.md`。
- **写域**：`include/cxx14/smart_ptr/**`、`tests/{unit,cxx14,negative}/smart_ptr/**`、`docs/test-contract/smart_ptr.md`、`docs/验证/1.1.9/smart_ptr.md`。未改 `include/cxx14/detail/platform/**`（只读引用 `attributes.hpp`/`aligned_buffer.hpp` 等）、未改其它模块、未改 `tests/CMakeLists.txt`（GLOB 自动收拢 `<stem>_test_*.cpp`）、未改 `tools/**`、未 commit/切分支/触远程。
- **基准口径**：GCC 6.4 为唯一统一参考；宿主 std 仅用于标准强制可观察语义对拍；实现定义项锁 GCC 6.4。
- **基线（改动前实测）**：`bash /home/wpx/桌面/tmp/cxx14-119-build-w118b-2/run_tests.sh` → 25/25 PASS（cxx14 6 TU/38 TEST + unit 15 TU/163 TEST + 回归 4 TU/4 TEST，g++ C++14/C++98）；负向 32/32；契约 47 行（A8/B39/C0/D0）、412 行。
- **工作区事故说明**：2026-12-23 早工作区被外部清空并由 lead 从 1.1.8 重建后重放；本模块三处头文件改动曾丢失，已按原 diff 精确重放（`shared_ptr.hpp` +9/-12、`shared_ptr_base.hpp` +25/-1、`unique_ptr.hpp` +1/-2），重建后全部验证重新执行；本报告仅记录重建后实测。2026-12-23 午间发布前复核发现 F3（`__sp_unique_ptr_tag` 默认构造公开致 `{}` 被接受），修复后公开头由 5185 增至 5211 行（`shared_ptr_base.hpp` +27/-1），正/负向与门禁全部重新执行。
- **测试基础设施**：gtest 静态库位于 `/home/wpx/桌面/tmp/cxx14-119-build-w118b-2/`（`libgtest.a`、`gtest_main.o`）；既有 25 目标基线由 `run_tests.sh` 驱动（严格档：`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include -isystem third_party/googletest`）。新 2-TU 以同一严格档直编/链接到 `/tmp/w118b2-sp-new/`，不覆盖共享构建目录。

## 2. 审计：声明 / 链接 / ODR

### 2.1 方法与原始证据（全部本机真实执行）

1. **头文件扫描**（`include/cxx14/smart_ptr/**` + `include/cxx14/detail/smart_ptr/**`）：
   - `extern` 0、`extern "C"` 0、`extern template` 0、显式实例化 0、匿名命名空间 `namespace {` 0、`using namespace` 0、`thread_local`/`__thread` 0。
   - 无命名空间级非 inline 数据定义；唯一非 inline 自由函数 `__throw_bad_weak_ptr` 为 `inline`（`shared_ptr_base.hpp`，1.1.8 `CXX14_NORETURN` 修复保持）。
   - `static` 非 const 命中均为类内静态成员函数与 `_Sp_lock_pool_impl::_Sp_lock` 内函数局部 `static spinlock _S_locks[_S_count]`（`shared_ptr_atomic.hpp:83`，`_S_count=64`）；`static const _Lock_policy __default_lock_policy = _S_atomic`（`shared_ptr_base.hpp:250`）与 GCC 6.4 `ext/concurrence.h:49-53` 同形（内部链接、每 TU 一份、无 ODR 问题）。默认模板实参 `= __default_lock_policy` 位于 `shared_ptr_base.hpp:424/645/648/651/666/669`、`:180` 等（F3 在 337 行起插入 26 行后行号；F3 前为 398/619/622/625/640/643）。
   - `friend` 29 处（原 27 处：`__shared_count`/`__weak_count`/`__shared_ptr`/`__weak_ptr` 间互访，对应 GCC 6.4 `shared_ptr_base.h` 的 friend 声明；另我方 `__shared_ptr`/`shared_ptr`/`__weak_ptr`/`weak_ptr` 跨类型友元，公开头可见，属既有设计；F3 新增 `__sp_unique_ptr_tag` 内两个 friend 类声明）；`inline` 144 处；`= default` 13 处。
   - `using` 声明：`shared_ptr_base.hpp:252-257`（`detail::container::{allocator,__alloc_rebind,__allocated_ptr,__allocate_guarded,__hash_base}`、`detail::memory::allocator_traits`）；`detail/default_delete.hpp:129/133`（`default_delete`）；`unique_ptr.hpp:289-292`（`__and_/__or_/__not_/_Is_null_pointer_const`，固定 6 元上限）、`:305`（`std::size_t`）、`:1407`（`memory::make_unique`）；`shared_ptr_base.hpp` 内 `detail::smart_ptr` 名空间 helper 全部 `detail` 内。未新增公开命名空间名。
   - 编译产物：同一头文件在两 TU 内联/模板特化全部为弱/合并符号；未发现库级强符号（无类外定义/无命名空间级对象）。
2. **GCC 6.4 逐项对照**（`third_party/gcc-6.4/include/c++/6/bits/`）：
   - `shared_ptr.h:96` `_Convertible`（`enable_if<is_convertible<_Ptr,_Tp*>::value>`）；`:261-264` unique_ptr 接管构造受 `_Convertible<typename unique_ptr<_Tp1,_Del>::pointer>`；`:297-302` 赋值构造。
   - `shared_ptr_base.h:957-966` `__shared_ptr` unique_ptr 接管构造同样受约束；`:1447/1452` `__shared_ptr::owner_before(const __shared_ptr<_Tp1,_Lp>&)` / `(const __weak_ptr<_Tp1,_Lp>&)`；GCC 6.4 的 `shared_ptr`（`shared_ptr.h`）不声明自己的 `owner_before`。
   - `shared_ptr_base.h:1284/1494` `_Sp_less`/`_Sp_owner_less` 继承 `std::binary_function`。
   - `unique_ptr.h:760-761` `hash<unique_ptr<_Tp,_Dp>> : public __hash_base<size_t, unique_ptr<_Tp,_Dp>>`。
   - `shared_ptr_atomic.h:46-68` `_Sp_locker` 声明（实现于库 `.cc`，`__gnu_cxx::__mutex` 池）；`atomic_is_lock_free` 由 `__gthread_active_p()` 决定。
3. **修前/修后探针**（`/tmp/w118b-2-sp119/`，两编译器严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests`）：
   - `hb.cpp`：`hash<unique_ptr<int>>::argument_type` 修前报 `'argument_type' in 'struct cxx14::hash<cxx14::unique_ptr<int> >' does not name a type`；`hb2.cpp` 以显式继承 `detail::container::__hash_base` 验证修复方向（含 `unique_ptr<int[]>`）。
   - `up.cpp` / `up2.cpp` / `conv.cpp` / `mvchk.cpp`：修前 `is_constructible<shared_ptr<int>, tag<unique_ptr<double>>>` 误报 true、`shared_ptr<int>` 从 `unique_ptr<const int>`/`unique_ptr<double>` 为硬错（`cannot convert 'const int*' to 'int*'`、`cannot convert 'double*' to 'int*'`，`up2` 报于 `shared_ptr_base.hpp:1459`，F3 后为 `:1485`）；`convBase` 约束缺失。
   - `p0b.cpp`（C++14 两编译器全 PASS）与 `/tmp/w118b2_probe_p03.cpp`（两编译器 rc=0）：覆盖 `is_constructible` 正反（`double*`/`const int*`/`long*`/`void*`/派生→基类/基类→派生/数组 `T[]`/`double[]`）、`is_convertible`、`__shared_ptr` 构造与运行时 `__shared_ptr<int> b(cxx14::move(u))`。
   - 修后运行期验证并入 `smart_ptr_cxx14_linkage_test.cpp` 的 `UniquePtrConversionConstraintsMatchLwg2399`。
   - F3 探针：`/tmp/f3probe.cpp`（合法单实参 `shared_ptr<base> sp(cxx14::move(u))`）两编译器严格档 rc=0；`/tmp/f3probe_bad.cpp`（`shared_ptr<base> sp(cxx14::move(u), {})`）两编译器 rc=1——g++ 报 `'cxx14::detail::smart_ptr::__sp_unique_ptr_tag::__sp_unique_ptr_tag()' is private within this context`，clang++ 报 `calling a private constructor of class 'cxx14::detail::smart_ptr::__sp_unique_ptr_tag'`；`/tmp/f3probe_internal.cpp`（`__shared_ptr<base>` `{}`）两编译器 rc=1 同因。
4. **2-TU 证据**（`tests/cxx14/smart_ptr/smart_ptr_cxx14_linkage_{shared.hpp,test.cpp,test_tu2.cpp}`，GLOB 自动链接，不改 CMake）：
   - 共享 `AddressTable` 24 个精确函数/成员指针字段：工厂 `make_shared` 0 元/1 元、`make_unique` 0 元/1 元/数组（5）；转换 `static_pointer_cast`/`const_pointer_cast`（2）；`atomic_is_lock_free`（1）；`swap` 非成员（shared/weak/unique，3）；非成员比较 `operator==`/`<`（shared、unique，4）；`owner_before` 基类成员重载（shared/weak 各 1，2）；`hash<shared_ptr>`/`hash<unique_ptr>`/`less<shared_ptr>` 的 `operator()`（3）；成员 `shared_ptr::get`/`use_count`、`unique_ptr::get`/`release`（4）；主 TU 逐项 `EXPECT_EQ(host_addr, tu2_addr)`。
   - 跨 TU 调用/行为：`tu2_make_shared_int`/`tu2_share_from_unique`/`tu2_share_array_from_unique`/`tu2_transfer_unique`/`tu2_swap_shared`/`tu2_owner_before` 及调用方传入/返回值语义一致；默认实参/模板默认实参（`make_shared<int>()`、`make_unique<int>()`、`make_unique<int[]>(3)`、`shared_ptr<int>` 默认删除器、`__shared_ptr<int>` 默认锁策略、`unique_ptr<int>::reset()`、`memory::make_unique` using）跨 TU 工作。
   - `static_assert`：`hash<unique_ptr<int>>`/`<int[]>`/显式删除器 的 `argument_type`/`result_type`；`shared_ptr<int>::owner_before` 取址类型为 `bool (__shared_ptr<int>::*)(const __shared_ptr<int>&) const`（而非自带转发签名）、`!is_convertible<...>` 到 `__shared_ptr`/`__weak_ptr` 自由函数指针；P0-3 全部正反 `is_constructible`/`is_convertible`（含 `__shared_ptr`）；`is_base_of<__shared_ptr<int>, shared_ptr<int>>`。
5. **符号/ODR 约束**：所有公开模板/成员为头内定义、无库级强符号或命名空间级数据；`static const __default_lock_policy` 内部链接（两库同形）；`_S_locks` 函数局部静态每程序一份（GCC 6.4 亦单池，定义在 `.cc`）；2-TU 取址相等 + 运行语义一致锁定 ODR。

### 2.2 逐项结论（A–D 对照 §6）

| 审查项 | 结果 | 证据/说明 |
|---|---|---|
| 公开模板/成员 inline 与跨 TU 实体同一 | 通过 | 24 项精确函数指针/成员指针跨 TU 地址相等；`nm` 无公开强符号 |
| `extern`/`extern "C"`/`extern template`/显式实例化 | 通过（无） | 扫描 0 命中；无类外定义/命名空间级对象 |
| 匿名命名空间/内部链接副本 | 通过（无） | 0 匿名命名空间；`__default_lock_policy` 与 GCC 6.4 同为内部链接常量，不构成可变共享状态 |
| `using` 声明/命名空间泄漏 | 通过 | 仅 4 组指定 using；`__and_/_Is_null_pointer_const` 等固定名进入 `cxx14` 为既有 1.1.x 设计（B 登记，未新增） |
| 默认实参/模板默认实参跨 TU | 通过 | `unique_ptr`/`__shared_ptr`/`make_shared`/`make_unique`/`reset` 默认实参、默认删除器/锁策略跨 TU 一致；C++98 载体手法 B 登记 |
| 隐藏友元/ADL | 通过（无隐藏友元依赖） | 比较/swap 走公开命名空间模板与 using 声明；friend 仅类间互访 |
| `hash<unique_ptr>` 标准嵌套类型（1.1.9） | **P0-1 已修** | 继承 `__hash_base`；C++14 `[unord.hash]`、GCC 6.4 `unique_ptr.h:760-761`；L2 |
| `shared_ptr::owner_before` 声明/重载集（1.1.9） | **P0-2 已修** | 删转发器、继承基类两重载；GCC 6.4 `shared_ptr_base.h:1447/1452`；L3 |
| `unique_ptr`→`shared_ptr` 可转换性约束（1.1.9） | **P0-3 已修** | `enable_if` 标签形参；GCC 6.4 `shared_ptr.h:96/261-264`、`shared_ptr_base.h:957-966`；L4 |
| `__sp_unique_ptr_tag` 默认构造/`{}` 拒绝（F3） | **已修** | 前置声明 + 默认构造 private + 拷贝 public + 两 friend；两编译器 `{}` 均报 private 构造；NEG-35 |
| 既有结论保持（1.1.5–1.1.8） | 通过 | 25/25 基线目标原样 PASS；属性/对齐/TLS/异常规范/虚派发/A1–A5/S/U 结论不回退 |

### 2.3 与 GCC 6.4 的差异登记（B 类，不修）

- **数组接管扩展**：本库约束按 `remove_extent<_Tp>::type*`（`element_type*`），保留 `shared_ptr<T[]>` 接受 `unique_ptr<T[]>`；GCC 6.4 用 `_Tp*`，数组形态 `_Tp=T[]` 时 `T(*)[]` 不可转 `T*` 因而拒绝。
- **`hash<unique_ptr<T[]>>` 哈希对象**：本库按 `element_type*`（`T*`），GCC 6.4 按 `_Tp*`（`T(*)[]`）；均为存储指针整数值哈希，具体值实现定义。
- **`_Sp_less`/`_Sp_owner_less` 基类**：本库继承 `cxx14::binary_function`（`shared_ptr_base.hpp` 自定义 B 兼容设施），GCC 6.4 继承 `std::binary_function`；不增删 `first_argument_type`/`second_argument_type`。
- **锁池内部形态**：`_Sp_lock_pool_impl` 位于 `cxx14`（GCC 6.4 `__gnu_cxx`）；`_Sp_lock` 用函数局部静态 `spinlock _S_locks[64]`（GCC 6.4 `__mutex` 池在 `.cc`）；`atomic_is_lock_free` 维持本库 A1 口径（恒 `false`，GCC 6.4 由 `__gthread_active_p()` 决定，1.1.8 A1 已登记）。
- **C++98 默认实参/默认模板实参载体**：以 tag/默认形参/`enable_if` 标签模拟（不依赖 C++11 默认模板实参）；两标准档行为一致。

## 3. P0 判定与修复

### P0-1 `hash<unique_ptr<T,D>>` 缺 C++14 Hash 嵌套类型（`unique_ptr.hpp`）

- **判定依据**：C++14 `[unord.hash]` 要求 `hash<Key>` 提供 `argument_type`/`result_type`（1.1.9 公开声明/类型成员对齐项）；GCC 6.4 `bits/unique_ptr.h:760-761` 继承 `__hash_base<size_t, unique_ptr<_Tp,_Dp>>`；本库修前注释声称「不依赖基类成员 typedef」而未继承，实测 `argument_type`/`result_type` 缺失 → 消费方 `typename hash<unique_ptr<T>>::argument_type` 硬失败。
- **修复**（`unique_ptr.hpp:1161-1164`，+1/-2 行）：
  ```cpp
  template<typename _Tp, typename _Dp>
    struct hash<unique_ptr<_Tp, _Dp> >
    : public detail::container::__hash_base<size_t, unique_ptr<_Tp, _Dp> >
  ```
  哈希函数体不变（仍 `cxx14::hash<typename _UP::pointer>()(__u.get())`）。
- **验证**：修前 `hb.cpp` 报错；修后 `SmartPtrCxx14Linkage.HashUniquePtrExposesCxx14HashTypedefs` 严格档两编译器 PASS（`unique_ptr<int>`、`unique_ptr<int[]>`、显式默认删除器、`hash<shared_ptr>` 对照、哈希值一致、默认删除器 `get_deleter` 安全）。

### P0-2 `shared_ptr::owner_before` 显式转发器与 GCC 6.4 重载集不一致（`shared_ptr.hpp`）

- **判定依据**：GCC 6.4 `shared_ptr` 不声明自己的 `owner_before`，直接继承 `__shared_ptr` 两重载（`bits/shared_ptr_base.h:1447/1452`）；修前本库 `shared_ptr.hpp:214-226` 定义两模板转发（`shared_ptr<_Tp1>`/`weak_ptr<_Tp1>`），公开头声明的重载集偏离 GCC 6.4，且基类重载被隐藏（`__shared_ptr`/`__weak_ptr` 实参不可调用，B1 组实现细节但公开头可观察）。标准 `shared_ptr`/`weak_ptr` 实参经转发器语义正确，故非「标准语义不可用」，按 1.1.9 P0 的「公开声明/重载集与 GCC 6.4 对齐」判定修复。
- **修复**（`shared_ptr.hpp:213-218`，删除转发器，保留说明注释；+9/-12 行中含 P0-3）：`shared_ptr` 不再声明 `owner_before`，继承 `__shared_ptr` 的 `const __shared_ptr<_Tp1,_Lp>&` 与 `const __weak_ptr<_Tp1,_Lp>&` 两重载。
- **验证**：`SharedPtrOwnerBeforeInheritsBaseOverloads`：`static_assert` 取址类型为 `bool (__shared_ptr<int>::*)(const __shared_ptr<int>&) const`；标准 `shared_ptr`/`weak_ptr` 实参（同/异类型）与 `__shared_ptr`/`__weak_ptr` 基类实参均可调用；空控制块仅断言反对称（空 vs 非空次序实现定义，已实测 `_M_less` 下为空指针序）；`less`/`owner_less` 别名与跨 TU 调用一致。

### P0-3 `unique_ptr`→`shared_ptr`/`__shared_ptr` 接管构造未约束（LWG 2399）

- **判定依据**：标准 `[util.smartptr.shared.const]` 与 LWG 2399 要求仅当 `unique_ptr<Y,D>::pointer` 可转 `T*` 时参与重载；GCC 6.4 以 `_Convertible<typename unique_ptr<_Tp1,_Del>::pointer>` 约束接管构造（`bits/shared_ptr.h:96/261-264`、`bits/shared_ptr_base.h:957-966`）。修前本库两构造无约束：`is_constructible<shared_ptr<int>, tag<unique_ptr<double>>>` 误报 true；不匹配实参在构造体内硬错（`const int*`→`int*`、`double*`→`int*`），无法 SFINAE 探测，`is_convertible` 亦不正确。
- **修复**：
  - `shared_ptr_base.hpp:331-341`（`detail::smart_ptr` 命名空间，`unique_ptr` 前向声明后）：
    ```cpp
    struct __sp_unique_ptr_tag { };
    template<typename _Up, typename _Del, typename _Tp>
    struct __sp_unique_ptr_convertible_enable
      : ::cxx14::enable_if<
          ::cxx14::is_convertible<
            typename unique_ptr<_Up, _Del>::pointer,
            typename remove_extent<_Tp>::type*>::value,
          __sp_unique_ptr_tag> { };
    ```
  - `shared_ptr.hpp:393-399` 与 `shared_ptr_base.hpp:1479-1482`：接管构造追加默认标签形参
    `typename ...::__sp_unique_ptr_convertible_enable<_Tp1,_Del,_Tp>::type = ...::__sp_unique_ptr_tag()`；
    C++98 无默认模板实参，沿用 `__sp_convertible_enable` 既有手法（B 类）；形参类型为标签，原有 `tag<unique_ptr<...>>` 唯一实参调用形态不变（`shared_ptr` 类内可省略默认实参，保持 2 参数重载签名兼容）。
  - C++98/C++14 均生效；`shared_ptr` 与 `__shared_ptr` 两处一致。
- **验证**：`UniquePtrConversionConstraintsMatchLwg2399`：PASS 正例（`unique_ptr<int>`、`<const int>`→`shared_ptr<const int>`、派生→基类、`unique_ptr<int[]>`→`shared_ptr<int[]>`、`<int>` 赋值提示→`shared_ptr<int>` 运行接管/析构）；SFINAE 反例（`double*`、`const int*`→`int*`、`long*`/`void*` 删除器 pointer、基类→派生、`unique_ptr<double[]>`→`shared_ptr<int[]>`）`is_constructible`/`is_convertible` 均 false 且无硬错；`__shared_ptr` 对应断言与运行构造通过。

### F3 `__sp_unique_ptr_tag` 默认构造私有化（发布前复核修复，2026-12-23 午间）

- **问题**：`struct __sp_unique_ptr_tag { };` 为空聚合、默认构造 public；`shared_ptr`/`__shared_ptr` 接管构造的第二形参（C++98 无默认模板实参的默认标签实参载体）可被调用方用 `{}` 显式填充，`shared_ptr<Base> sp(cxx14::move(u), {})` 因而被接受。旧 1.1.8、GCC 6.4 与宿主 std 均拒绝该调用；该第二形参本不应是公开可填参数。
- **修复**：`shared_ptr_base.hpp:337-341` 增加不带默认实参的前置声明 `shared_ptr`/`__shared_ptr`（后置声明补默认，C++98/C++14 两编译器实测合法）；`:344-358` 将 `__sp_unique_ptr_tag` 默认构造改为 private、拷贝构造保持 public（AppleClang 严格 C++98 默认实参按值传参需要可拷贝），friend `cxx14::shared_ptr<_Tp>` 与 `cxx14::__shared_ptr<_Tp,_Lp>`；`shared_ptr.hpp:393-399` 构造签名不变，`shared_ptr_base.hpp:1503-1510` 为 F3 后 ctor 位置（+26 行）。
- **验证**：见 §2.1 探针；两编译器 `{}` 均报 private 构造且合法单实参/数组形态仍通过；新增 `tests/negative/smart_ptr/neg_cxx14_shared_ptr_unique_ptr_brace.cpp`（`NEG-STD: c++14`；`NEG-EXPECT` 含 `private|no matching function|...`；`NEG-LINE` 于 `{}` 构造语句行；覆盖直接构造表达式、`shared_ptr(base(move(u), {}))` 与 `shared_ptr<int[]>` 数组形态，只用公开 API）；负向运行器 g++/clang++ 均 **35/35 PASS**。

### 非 P0 的声明边界（已锁定，不改实现）

- 数组 `shared_ptr<T[]>` 接受 `unique_ptr<T[]>` 为本库 1.1.x 既有扩展（S6 既有测试 `unit/smart_ptr/shared_ptr_test.cpp:TEST(SharedPtr, unique_ptr_array_interop)`），本轮约束按其 `element_type*` 保留，不放宽非数组形态；负向 NEG-33/NEG-34 锁定不匹配指针形态。
- `atomic_is_lock_free` 维持 1.1.8 A1 口径（恒 `false`），本轮不改；锁池/`_Sp_lock_pool_impl` 命名空间为既有实现边界，不改。
- `__and_/__or_/__not_/_Is_null_pointer_const` 仍经 `using` 声明引入 `cxx14`（固定元数）；不改动。
- `hash<shared_ptr>`/`hash<__shared_ptr>` 已有 `__hash_base` 继承，`less`/`owner_less` 已有基类，与 GCC 6.4 对齐；不新增其它别名或函数。

## 4. 测试变更

### 4.1 新增正向 2-TU 用例（`tests/cxx14/smart_ptr/`，7 TU / 43 TEST）

| 文件 | 行数 | 内容 |
|---|---|---|
| `smart_ptr_cxx14_linkage_shared.hpp` | 102 | `AddressTable` 24 个精确函数/成员指针字段；`main_addresses()`/`tu2_addresses()`；跨 TU 行为函数声明 |
| `smart_ptr_cxx14_linkage_test_tu2.cpp` | 95 | 第二 TU 定义 24 项表（函数局部静态）及 6 个 `tu2_*` 行为函数 |
| `smart_ptr_cxx14_linkage_test.cpp` | 518 | 5 TEST / 6 `// CONTRACT:` 标记（L1–L6）+ 文件级 `static_assert`：`InlineTemplatesAndMembersShareOneAddressAcrossTUs`、`HashUniquePtrExposesCxx14HashTypedefs`、`SharedPtrOwnerBeforeInheritsBaseOverloads`、`UniquePtrConversionConstraintsMatchLwg2399`、`DefaultArgumentsAndTemplateDefaultsAcrossTUs` |

- 仅 include 公开聚合头 `<cxx14/smart_ptr/smart_ptr.hpp>`、gtest 与本地 helper 头；无 detail include、无条件编译、无内部宏/平台宏（纯度 R1–R16 全 PASS）。
- 无自写 `main()`（`gtest_main.o`）；无运行时跳过/恒真断言；文件无 `using namespace std`。

### 4.2 新增负向（`tests/negative/smart_ptr/`，35 例）

| 编号 | 文件 | 内容 |
|---|---|---|
| NEG-33 | `neg_cxx14_shared_ptr_from_unique_ptr_pointer_mismatch.cpp` | `unique_ptr<double>`→`shared_ptr<int>`：`double*`→`int*` 不可转，须无匹配构造（`NEG-STD: c++14`、`NEG-EXPECT`、`NEG-LINE` 于构造行） |
| NEG-34 | `neg_cxx14_shared_ptr_from_unique_ptr_const_mismatch.cpp` | `unique_ptr<const int>`→`shared_ptr<int>`：`const int*`→`int*` 不可转，须无匹配构造 |
| NEG-35 | `neg_cxx14_shared_ptr_unique_ptr_brace.cpp` | F3：`shared_ptr<base> sp(cxx14::move(u), {})`（及数组/表达式形态）不得以 `{}` 填充默认标签形参，须无匹配/private 拒绝 |

### 4.3 契约标记映射（§1 L 组 6 行）

| 契约行 | 测试锚点 | 覆盖 |
|---|---|---|
| L1 | `InlineTemplatesAndMembersShareOneAddressAcrossTUs` | 24 项跨 TU 地址相等 + 跨 TU 调用语义 |
| L2 | `HashUniquePtrExposesCxx14HashTypedefs` | P0-1 `argument_type`/`result_type` + 哈希值/删除器 |
| L3 | `SharedPtrOwnerBeforeInheritsBaseOverloads` | P0-2 基类重载、标准/内部实参、别名、空控制块、跨 TU |
| L4 | `UniquePtrConversionConstraintsMatchLwg2399` | P0-3 正反可转换性、SFINAE 不硬错、数组/删除器、运行时接管 |
| L5 | `DefaultArgumentsAndTemplateDefaultsAcrossTUs` | 默认实参/默认模板实参跨 TU |
| L6 | `DefaultArgumentsAndTemplateDefaultsAcrossTUs` | `using`/ADL/限定调用、无隐藏友元 |

### 4.4 计数

- `tests/unit/smart_ptr/` 15 TU / 163 TEST（+1 辅助 TU，未改）；`tests/cxx14/smart_ptr/` 6→7 TU、38→43 TEST；`tests/regression/smart_ptr/` 4 TU / 4 TEST（未改）；负向 32→35（NEG-33/NEG-34/NEG-35）；契约 47→53 行（A13/B40/C0/D0；正文 412→501 行，F3 追加 §14 细目但未增契约行），契约标记 288 个 / 21 文件。

## 5. P1 / B / C 登记

- **P1 = 0**：未发现新的「C++98 无法等价/仅实现定义差异/跨标准边界可观察缺陷」；B 类 5 项已在 §2.3 与契约 §7 B-9 登记（不修、不承诺可移植性）：
  1. 数组接管扩展（`element_type*` vs GCC `_Tp*`）；
  2. `hash<unique_ptr<T[]>>` 哈希对象（`T*` vs `T(*)[]`，具体值实现定义）；
  3. `_Sp_less`/`_Sp_owner_less` 自定义 `cxx14::binary_function` vs `std::binary_function`（C++17 移除，本库 C++98/C++14 保留）；
  4. 锁池内部形态/`atomic_is_lock_free` 既有 A1 口径；
  5. C++98 默认实参/默认模板实参载体手法（`tag`/默认形参/`enable_if` 标签）。
- **C 类 = 0**：无「未验证」项；契约无新增 C 行。
- **D 类 = 0**：无新增公开面之外的隐藏契约。

## 6. P2 与契约同步

- `docs/test-contract/smart_ptr.md`（412→501 行）：
  - §0 头行数与总计更新为 36/1014/329/2413/1419＝5211（并修正 1.1.8 遗留的 2330/5165 stale 值；F3 追加 +27/-1），测试计数更新为 unit 15/163、cxx14 7/43、回归 4、负向 35，完成状态与行计数更新为 53 行（A13/B40/C0/D0），维护注记加入 1.1.9/F3；
  - §1 新增 `### L 组：1.1.9 声明 / 链接 / ODR` 6 行（L1–L6）；
  - §3 标题与清单更新 35 例，新增 NEG-33/NEG-34/NEG-35 行与 1.1.9 复核证据（含 F3 双编译器诊断）；
  - §6 完成检查清单计数/1.1.9 条目/契约行同步；
  - §7 新增 B-9（1.1.9 复核边界 5 项）；
  - 新增 §14（14.1 审计结论含 F3、14.2 改动清单、14.3 测试与契约行映射、14.4 真实验证含 F3、14.5 残留风险与交接）；§13 历史保留。
- 报告：本文件（9 节）；`docs/验证/1.1.9/README.md` 由 lead/T1 维护，本模块不改。

## 7. 验证命令与结果（2026-12-23，本机真实执行）

```sh
ROOT=/home/wpx/桌面/tmp/cxx14-111-base
BUILD=/home/wpx/桌面/tmp/cxx14-119-build-w118b-2
# 1) 新 2-TU（g++ 15.2.0 / clang++ 22.1.2，严格档；独立输出 /tmp/w118b2-sp-new/）
g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread \
  -I$ROOT/include -I$ROOT/tests \
  -isystem $ROOT/third_party/googletest/include -isystem $ROOT/third_party/googletest \
  $ROOT/tests/cxx14/smart_ptr/smart_ptr_cxx14_linkage_test.cpp \
  $ROOT/tests/cxx14/smart_ptr/smart_ptr_cxx14_linkage_test_tu2.cpp \
  $BUILD/libgtest.a $BUILD/gtest_main.o -o /tmp/w118b2-sp-new/main_gxx
/tmp/w118b2-sp-new/main_gxx   # → 5/5 PASS；clang++ 同 → 5/5 PASS
# 2) 全量（g++ 驱动既有 run_tests.sh）：
bash $BUILD/run_tests.sh   # → TOTAL pass=26 fail=0（cxx14 7 TU/43 TEST + unit 15/163 + regression 4/4）
# clang++ 同三目录循环编译运行（/tmp/w118b2-sp-new/clang）→ TOTAL pass=26 fail=0
# 3) 负向：
python3 tools/run_negative_tests.py --repo . --module smart_ptr --cxx g++     # → PASS 35/35（FAIL 0）
python3 tools/run_negative_tests.py --repo . --module smart_ptr --cxx clang++ # → PASS 35/35（FAIL 0）
# 4) 契约 / 纯度 / 格式：
python3 tools/check_contract_refs.py --repo . --module smart_ptr
# → A/B 契约行 53 条；标记 288 个（21 文件）；5 项全 PASS（FAIL 0）
python3 tools/test_purity.py --repo . --module smart_ptr --gate
# → 16 项 PASS（FAIL 0）；gtest TU 26、辅助 TU 2、负向 35、helper 头 4、合计 67 个测试源文件
git diff --check   # → rc=0
```

- 关键结果：新 2-TU 两编译器 **5/5 PASS**；全量两编译器 **26/26 PASS**；负向两编译器 **35/35 PASS**（NEG-33/NEG-34 诊断命中 `no matching function`/`no matching constructor` 且恰好命中构造行；NEG-35 诊断命中 private 构造且恰好命中 `{}` 构造语句行）；契约 **5/5 PASS**（无幽灵标记）；纯度 **16/16 PASS**；`git diff --check` rc=0。
- F3 补充实测：`bash /home/wpx/桌面/tmp/cxx14-119-build-w118b-2/run_tests.sh` → 26/26 PASS（g++）；clang++ 逐目标全量 26/26 PASS（cxx14 7/7 + unit 15/15，其中 `shared_ptr_test` 19 tests 链接 `shared_ptr_test_allocation.cpp`；回归 4/4）；`/tmp/w118b-2-f3`（g++）/`/tmp/w118b-2-f3clang`（clang++）2-TU 5/5 PASS；负向 35/35（两编译器）。
- 修前/修后关键探针：`hb.cpp` 修前失败 → 修后 L2 PASS；`up2.cpp` 修前硬错 → 修后 L4 PASS；`p0b.cpp`/`probe_p03.cpp` 两编译器 rc=0。

## 8. 跨模块风险、遗留与未执行声明

- **MSVC 测试可移植性（非库 P0）**：2-TU 用例原用 `&cxx14::operator==<int,int>` / `&cxx14::operator< <int,int>` 及 unique_ptr 4 参形态取址；MSVC 下显式模板实参同时匹配 `queue<_Tp,_Seq>::operator==`，实例化 `queue<int,int>` 触发 `queue.hpp:103` C2825 等硬错（GCC/Clang 容忍）。改为 `&cxx14::operator==` / `&cxx14::operator<`，由 `AddressTable` 字段函数指针类型消歧；库 `smart_ptr/**` 不改。

- **未执行**：未做三机（三个编译环境）复测；未做独立 CMake/Ninja 全量 ctest（本机以等价严格档直编 + gtest 静态库链接运行覆盖全部 26 个既有/新增目标；1.1.8 基线 25/25 与构建系统未改）；未做 `-m32`/i386 探针（smart_ptr 1.1.9 声明/链接项无 32 位特有面，1.1.8 已有 `-m32` 对齐探针结论不回退）；未做覆盖率/变异（非本轮门禁）。
- **跨模块**：未改 `detail/platform/**`、`tools/**`、`tests/CMakeLists.txt`、其它模块；GLOB 自动收拢新 2-TU 文件符合既有约定。未发现需 lead 处理的共享/跨模块问题。
- **残留风险**：数组接管扩展与哈希对象是已登记 B 边界；`shared_ptr<T[]>` 接受 `unique_ptr<T[]>` 行为由 S6 既有测试 + 新 L4 负向/正向锁定；`_Sp_less` 自定义 `binary_function` 与锁池形态为既有实现边界，本轮不扩面。
- **遗留**：无未决 P0/P1；P2 全部落地。task-218 主体（`shared_ptr.hpp`、`unique_ptr.hpp`、`shared_ptr_base.hpp` 的 P0-1/2/3，3 个 cxx14 测试文件、NEG-33/NEG-34、契约/报告初版）已由 lead 在 `db0279bd` 提交；当前未提交改动为本轮 F3 增量：`include/cxx14/smart_ptr/shared_ptr_base.hpp`（+27/-1）、`tests/negative/smart_ptr/neg_cxx14_shared_ptr_unique_ptr_brace.cpp`（新）、`docs/test-contract/smart_ptr.md`、`docs/验证/1.1.9/smart_ptr.md`。未 commit/切分支，与其它 worker 并发改动分离。

## 9. 结论

1. 1.1.9 声明/链接/ODR 审计完成：3 项 P0（`hash<unique_ptr>` 缺 `__hash_base`；`shared_ptr::owner_before` 显式转发遮基类重载；`unique_ptr`→`shared_ptr` 接管构造缺 LWG 2399 约束）已修复并经两编译器严格档正/负向与 2-TU 锁定；发布前复核另修复 F3（`__sp_unique_ptr_tag` 默认构造公开致 `{}` 被接受），两编译器诊断与 NEG-35 锁定。
2. 公开头无 `extern`/`extern "C"`/`extern template`/匿名命名空间/公开强符号；默认实参、模板默认实参、`using` 声明与既有 1.1.5–1.1.8 结论全部保持。
3. 契约（53 行 A13/B40/C0/D0；正文 501 行；288 标记/21 文件）、负向 35、2-TU 用例与报告同步完成；契约/纯度/格式门禁全 PASS；B 类 5 项登记不修。
4. `docs/验证/1.1.9/smart_ptr.md`（本文件）如实记录本机执行结果；三机与覆盖率/变异未执行已在 §8 声明。
