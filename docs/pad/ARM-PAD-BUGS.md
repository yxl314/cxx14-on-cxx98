# pad（aarch64）严格档验证 · 问题清单

- 机器：pad —— aarch64 / Ubuntu 24.04 (PRoot)，8 核；**每条指令 ≤2 核、严格串行**
- 工具链：gcc/g++ 13.3.0、clang/clang++ 18.1.3、cmake 3.28.3、ninja 1.11.1
- 严格旗标：`-std=c++98 -pedantic-errors -Wall -Wextra -Werror`
- 配置矩阵：{gcc,clang} × {Debug,O1,O2,O3} + ASan/UBSan/TSan（进行中）
- 约束：修复必须保持跨平台（不得破坏其他机器已通过项）

## 问题列表

| # | 配置 | 现象 | 定位 | 修复 | 状态 |
|---|---|---|---|---|---|
| PAD-001 | gcc13 Debug | `function_objects_test.cpp:153` `-Werror=dangling-reference`：在临时 `identity<int>()` 上取返回引用 | 测试侧误报：`identity<int>::operator()(const T&)` 返回**实参**引用（非临时对象），GCC 13 启发式误判与临时对象关联 | 改为具名函数对象 `identity_functor(number)`，语义与断言不变 | 已修，待重跑 |
| PAD-002 | gcc13 Debug | `iterator.hpp:1854-1880` 8 处 `'this' pointer is null [-Werror=nonnull]`：`CXX14_TYPEOF((*(_U *)0).begin())` 在 `__typeof__` 内空指针解引用 | 库侧：GCC 13 起 `-Wnonnull` 对不取值上下文中的空指针解引用报错；原写法是为 C++98 模拟 declval | 在 `iterator_detail` 增加仅声明的 `template <typename _U> _U &__range_declval();`，8 个成员探针 + 8 个返回类型推导全部改为 `__range_declval<_V>()`；全平台语义等价、SFINAE 行为不变 | 已修，待重跑 |
| PAD-003 | clang18 Debug | `type_traits.hpp` 5 处（is_pointer/is_void/is_arithmetic/is_signed/is_scalar）报 `'T' does not refer to a value` / `expected '('` | 库侧：clang 的 `__is_*` 为**上下文敏感关键字**；旧 libstdc++（GCC 13 `<bits/cpp_type_traits.h>`）在 `std` 声明了同名类模板，若 TU 先包含 libstdc++ 头、后包含本库头，clang 将关键字降级为标识符（`-Wkeyword-compat`）→ `__is_void(T)` 变函数调用 | `type_traits_probe.hpp` 增加 `CXX14_TT_CLANG_BUILTIN_KEYWORDS_OK`：clang 且 `__GLIBCXX__` 已定义（libstdc++ 在包含链前列）时，全部 `CXX14_TT_BUILTIN_*` 走可移植回退；其余平台/包含顺序保持内建（语义等价，GCC 档现用回退证明其精确性） | 已修，待重跑 |
