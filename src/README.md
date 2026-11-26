# cxx14::smart_ptr —— 纯 C++98 的 C++14 智能指针

把 GCC 6.4 libstdc++ 的智能指针实现**逐条改造**成纯 C++98，并配套四个自研基础模块。
构建与运行只需要一个支持 C++98 的编译器，不需要 C++11 及以上标准，也不依赖
libstdc++ 内部头文件。

## 结构

```
src/
├── include/cxx14/
│   ├── type_traits.hpp        纯 C++98 类型萃取（不用编译器内建 trait）
│   ├── move.hpp               移动语义：tag<T> / rvalue<T> / move()
│   ├── variadic.hpp           可变参数模拟：typelist + 固定元数 construct
│   ├── atomic.hpp             原子与锁：__atomic_* / __sync_* / 自旋锁三档后端
│   ├── unique_ptr.hpp         改造自 GCC bits/unique_ptr.h
│   ├── shared_ptr_base.hpp    改造自 GCC bits/shared_ptr_base.h（控制块）
│   ├── shared_ptr.hpp         改造自 GCC bits/shared_ptr.h
│   ├── shared_ptr_atomic.hpp  改造自 GCC bits/shared_ptr_atomic.h
│   └── smart_ptr.h            伞头
├── src/libs.cpp               版本标识（库本体 header-only）
├── tests/                     各模块与整体的测试（ctest）
├── tools/                     GCC 测试集运行器（若已接入）
└── third_party/gcc-6.4/
    ├── include/               随库分发的 GCC 6.4 头文件树（原始基线用）
    ├── reference/             C++14 原始源码（改造前的 bits/*.h 与 vendor.py）
    └── testsuite/             GCC 6.4 自带智能指针测试（20_util 子集 + util）
```

## 基础模块

| 模块 | 内容 | 关键约束 |
|---|---|---|
| `type_traits.hpp` | 常量/逻辑/分类/变换/关系 trait、`declval`、静态断言 | **不使用** `__is_class`/`__is_base_of`/`__is_convertible` 等编译器内建；`is_empty` 为 `sizeof==1` 近似 |
| `move.hpp` | `tag<T>`（调用点标记）、`rvalue<T>`（工厂载体）、`move()` 幂等 | 移动 = `T(const tag<T>&)`；对 const 左值 move 是编译错误；载体必须直接初始化 |
| `variadic.hpp` | `typelist` 算法、`variadic::construct<T, TL>`（0~8 元，含 `in_place`） | 实参按 `const&` 转发；移动实参写 `cxx14::move(x)` |
| `atomic.hpp` | `atomic<T>`/`atomic_flag`/`memory_order`/`spinlock`/`lock_guard`/`refcount_ops` | 后端按 `__atomic_*` → `__sync_*` → 自旋锁自动降级；32 位 8 字节原子自动避开 |

## 智能指针

```cpp
#include <cxx14/smart_ptr.h>

cxx14::unique_ptr<int> p(new int(1));
cxx14::unique_ptr<int> q(cxx14::move(p));                       // 移动（tag 入口）
cxx14::unique_ptr<int> r(cxx14::make_unique<int>(2));           // 工厂：直接初始化
cxx14::unique_ptr<int[]> a(new int[3]);                         // 数组形制

cxx14::shared_ptr<int> s(cxx14::make_shared<int>(3));
cxx14::weak_ptr<int>   w = s;
cxx14::shared_ptr<int> l = w.lock();
```

由 GCC 6.4 源码改造保留的核心设计：

- `default_delete` 主/数组两形制，`unique_ptr<T,D>` + `unique_ptr<T[],D>` 偏特化、转换移动、六个比较；
- `_Sp_counted_base` 强/弱计数分离、`dispose`/`destroy` 两段式、`_Sp_counted_ptr` /
  `_Sp_counted_deleter` / `_Sp_counted_ptr_inplace`（make_shared 单次分配 + 就地构造）、
  `_Sp_make_shared_tag`、`__shared_count` / `__weak_count` / `__shared_ptr`；
- aliasing 构造、`enable_shared_from_this`、`owner_before`/`owner_less`、
  `static/dynamic/const_pointer_cast`、`get_deleter`、`bad_weak_ptr`；
- `shared_ptr_atomic.hpp` 的 `atomic_load/store/exchange/compare_exchange_*` 自由函数。

## 与 C++14 `std` 的差异（C++98 降级，均已在头文件注释中标注）

| 项 | 说明 |
|---|---|
| 右值引用 | `cxx14::move(x)` 返回 `tag<X>`；移动构造/赋值以 `const tag<X>&` 入口表达 |
| 工厂返回值 | `make_unique` / `make_shared` 返回 `rvalue<...>` 载体，**必须直接初始化** |
| `nullptr_t` | 不提供；空指针用默认构造 / `(T*)0` / `reset()` |
| 可变参数 | make_unique 支持 0~8 元，make_shared/allocate_shared 0~4 元 |
| 哈希/流输出 | 不提供 `std::hash` 特化与 `operator<<`（C++98 无 std::hash 主模板） |
| `atomic_*` 锁策略 | GCC 的三档 `_Lock_policy` 折叠为原子一档（正确性不变，单线程略慢） |
| 分配器 | 不调用 `allocator_traits::construct/destroy`，改用 placement new/显式析构 |
| 删除器移动 | 移动构造/赋值中删除器按拷贝处理（C++98 无删除器移动构造） |

## 构建与测试

```bash
cmake -S src -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
```

编译选项 `-std=c++98 -Wall -Wextra -pedantic` 由库的 INTERFACE 属性带出，
使用者只需 `target_link_libraries(app cxx14::smart_ptr)`。

GCC 6.4 原生测试集（若 `tools/run_gcc_tests.py` 存在）：

```bash
python3 src/tools/run_gcc_tests.py --profile cxx98
```

## 溯源与许可

`include/cxx14/unique_ptr.hpp`、`shared_ptr*.hpp` 由
`third_party/gcc-6.4/reference/bits/*.h`（GCC 6.4 libstdc++，C++14）逐条改造而来，
保留 GCC 的版权头与 Runtime Library Exception；原始源码与 `vendor.py` 生成脚本
保存在 `third_party/gcc-6.4/reference/` 供对照。

## GCC 6.4 原生测试集

`src/third_party/gcc-6.4/testsuite/` 是 GCC 6.4 libstdc++ 的智能指针测试
（`20_util/{shared_ptr,weak_ptr,unique_ptr,enable_shared_from_this,owner_less,default_delete}`
共 137 个 `.cc`，外加 `testsuite/util/` 辅助头与实现）。运行器：

```bash
python3 src/tools/run_gcc_tests.py --profile cxx98 --list      # 列出测试
python3 src/tools/run_gcc_tests.py --profile cxx98             # 全量
python3 src/tools/run_gcc_tests.py --profile cxx98 --filter shared_ptr/ --jobs 8
python3 src/tools/run_gcc_tests.py --profile cxx98 --tap       # TAP 输出
```

- `profile=cxx98`：用 `-std=c++98` 编译被测库（纯 C++98 版本用这个）；
- `profile=baseline`：用 `-std=c++14 -nostdinc++` + GCC 6.4 头文件树（对照基线用）；
- 三态：PASS / FAIL / SKIP（SKIP 必须带原因）；退出码 0=无 FAIL，1=有 FAIL。

也可以 `cmake --build build --target gcc_tests` 或 `ctest -R gcc_tests`（-R gcc_tests）运行。
