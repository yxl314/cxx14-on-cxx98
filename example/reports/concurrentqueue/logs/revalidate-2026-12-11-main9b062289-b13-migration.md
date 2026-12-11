# ConcurrentQueue B13 迁移 + 最终复验证据（main `9b062289`，2026-12-11）

- worktree：`/home/wpx/桌面/tmp/main-project/cxx14-ex-cq`（分支 `example/concurrentqueue`）
- 库基线：**`9b062289`**（B13 公开头 `bf85b955` 已合并；另含 type-traits builtins A1–A4/B5、N1 `19702b9f`、iterator B6/B9、emplace B8）
- 合并：`git merge main` 无冲突，合并提交 **`3ae0d135`**
- 迁移前核对：`git diff eaa82dc4 9b062289 -- example/concurrentqueue` = **空**（CQ 代码自初次移植后未改）
- 工具链：g++ 15.2.0、clang++ 22.1.2；构建/日志目录（仓库外）：`/home/wpx/桌面/tmp/.comment-clean/ex-cq/`
- 约束：≤3 核、严格串行、未用系统 `/tmp`

## 1. 迁移内容（M1/M2/M5）

- **M1**：4 个宿主 include 替换（`concurrentqueue.h` `<cstdint>`；`lightweightsemaphore.h` `<cstddef>`+`<cstdint>`；`tests/common/systemtime.h` `<cstdint>`）；显式 `std::`→`cxx14::` **106 处**（concurrentqueue.h 38、blocking 5、lightweightsemaphore 12、unittests 48、systemtime.h 1、systemtime.cpp 2）。
- **M2**：unittests.cpp 裸定宽用点 **13 处**（uint16_t 3 / uint8_t 2 / uintptr_t 3 / uint64_t 1 / uint32_t 4）。
- **M3 例外（保留宿主）**：`max_align_t` **2 处**（concurrentqueue.h `std_max_align_t` 二选一 typedef、unittests.cpp 对齐 shim），加 B 类例外注释；宿主 `<cstddef>` 显式保留。
- **M5**：`lightweightsemaphore.h` 补 `<cxx14/atomic/atomic.hpp>`、`<cxx14/type_traits/type_traits.hpp>`、`<cxx14/cstddef.hpp>`、`<cxx14/cstdint.hpp>`、`"internal/cxx14_compat.hpp"`（`portstd::fence`）。
- 迁移合计 **119 站点**；`git diff --stat` = 7 文件，**+175/−128**（含注释/断言/自足 include）。

## 2. 类型同一性证据（unittests.cpp 新增 12 条 static_assert，四组合编译通过）

```cpp
static_assert(cxx14::is_same<cxx14::uint8_t,  std::uint8_t >::value);  // 同理 uint16/32/64
static_assert(cxx14::is_same<cxx14::int8_t,   std::int8_t  >::value);  // 同理 int16/32/64
static_assert(cxx14::is_same<cxx14::uintptr_t, std::uintptr_t>::value);
static_assert(cxx14::is_same<cxx14::intptr_t,  std::intptr_t >::value);
static_assert(cxx14::is_same<cxx14::size_t,    std::size_t   >::value);
static_assert(cxx14::is_same<cxx14::ptrdiff_t, std::ptrdiff_t>::value);
```

（该断言块按设计保留 `std::` 拼写，不属迁移面；`max_align_t` 不在此列——M3 B 类例外。）

## 3. 构建矩阵（4/4，`-O1 -pthread`）

```
g++ c++11     BUILD rc=0   unittests 45/45
g++ c++14     BUILD rc=0   unittests 45/45
clang++ c++11 BUILD rc=0   unittests 45/45
clang++ c++14 BUILD rc=0   unittests 45/45
```

```
Running 1 iteration of all unit tests for moodycamel::ConcurrentQueue.
...
All tests passed.
```

## 4. 压力 / 严格档 / TSan / m32 / 自足

```
压力: g++ c++11 -O1 x8 = 45x8 全过 (8s)
      g++ c++11 -O2 x8 = 45x8 全过 (4s)
      clang++ c++14 -O2 x3 = 45x3 全过 (2s)
严格档(3 公开头, -Wall -Wextra -Wpedantic -Wconversion): g++ c++11/c++14、clang++ c++11/c++14 全 0 warning
unittests -Wall -Wextra: 2 条（基线自带 -Wself-move: ProducerToken / BlockingConcurrentQueue<int,MallocTrackingTraits>）
TSan (clang++ c++11): build 0 warning; run rc=66, 45/45 passed, reported 3 warnings
   访问点: unittests.cpp:4852 core_thread_local / 4919 core_free_list / 4976 core_spmc_hash
   （行号较迁移前 4825/4892/4949 整体 +27，因顶部新增 B13 断言块；归因仍为 std::vector<bool> 脚手架位写，队列/cxx14/portstd 0 条）
-m32: g++ -m32 c++11 -O2 build 0 warning; ELF 32-bit; run 45/45
自足性（M5 前后）:
   迁移前 standalone lightweightsemaphore.h = 13 error（'cxx14' in namespace '::' does not name a type / portstd 未声明）
   迁移后 concurrentqueue.h / blockingconcurrentqueue.h / lightweightsemaphore.h 单独 include（g++/clang++ c++11）= 全部 rc=0
```

## 5. include 闭包

```
host-concurrency-headers=0
cxx14-headers=145     # 较迁移前 140 +5：cstdint.hpp / cstddef.hpp / detail/stddef.hpp / detail/stdint_limits.hpp / detail/.../type_traits_language.hpp
```

## 6. 迁移面 grep（最终）

正则 `std::(u?)int(8|16|32|64)_t|std::size_t|std::max_align_t|std::uintptr_t|std::intptr_t|std::ptrdiff_t`：

```
concurrentqueue.h: 1        # M3 std::max_align_t 例外
其他生产头/内部头/tests.common/c_api: 0
unittests.cpp: 14           # 12 条同型 static_assert + 1 条 M3 注释 + 1 处 M3 代码
```
宿主 include 残留：`concurrentqueue.h:<cstddef>`（M3）、`unittests.cpp:<cstddef>/<cstdint>`（M3+断言）、`c_api:<stddef.h>`（C ABI）。

## 7. 最小复现状态（迁移后）

```
R01 rc=0  已修复（type-traits builtins：is_move_constructible 精确）
R02 rc=1  仍存在（tag 模型 opt-in）
R03 rc=1  仍存在（atomic 单一 seq_cst）
R04 rc=0  已修复 + 已迁移（公开头）
R05 rc=0  已修复（type-traits builtins：is_rvalue_reference 精确）
R06 rc=1  仍存在（move 不接受临时量）
```

## 8. 性能（迁移后抽样不可用）

迁移后 2 对 `-O2` 8 轮抽样：baseline 5205/7638 ms vs port 8253/8239 ms，构建机多 agent 高负载，方向不可用。
迁移仅类型别名拼写替换（同型 static_assert 保证），不改变生成代码；性能结论沿用一轮静载 8 对（+9.6%）。

## 9. 其它

- 迁移前后四组合/45×4/压力/TSan 结果一致（无回归）；`-m32` 仍 45/45。
- `max_align_t` 2 处保留宿主并注释登记 B 类例外（对齐阈值语义，`cxx14::max_align_t` 契约“对齐不更小”，不可 1:1 替换）。
