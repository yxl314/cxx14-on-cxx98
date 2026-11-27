# cxx14_on_cxx98 —— 在纯 C++98 上提供 C++14 的智能指针

把 **GCC 6.4 libstdc++ 的智能指针源码逐条改造**成纯 C++98，并配套四个自研基础模块。
目标不是"重写一个玩具"，而是尽量逐字保留 GCC 的实现结构（类名、私有成员、控制流、
注释），只替换 C++98 里根本不存在的设施，换来与原版最大的行为一致性。

## 成果

| 项 | 状态 |
|---|---|
| 命名空间 | 全部为 `cxx14::`（源自 GCC 源码的 `std` → `cxx14`） |
| 编译器要求 | 只需支持 **C++98** 的编译器（g++ / clang++ 双验证） |
| 库形态 | header-only + 一个版本标识 TU，无第三方依赖 |
| 自研模块 | 类型萃取（**不用编译器内建 trait**）、移动语义（tag/rvalue **就地存储载体** + move_traits 定制点）、可变参数（typelist + 定元数构造）、原子锁（GCC/Clang 内建 + 锁退化） |
| 智能指针 | `unique_ptr`（含数组/引用删除器）、`shared_ptr`、`weak_ptr`、`enable_shared_from_this`、别名构造、转型、`make_shared`/`allocate_shared`、原子自由函数 |
| 保真度审计 | 逐字保留率 60.5%~84.3%，结构覆盖 4/4 OK（`python3 src/tools/port_audit.py`） |
| GCC 原生测试 | 137 个测试：**PASS 68 / FAIL-LIB 0** / SKIP（测试源码 C++11）35 / SKIP（硬边界）34 |
| 本项目自测 | `ctest` **9/9 通过**（8 个模块/整体/场景测试 + GCC 测试集 gate） |
| 复杂场景 | 多态菱形继承（虚继承）+ FILE*/socketpair/池化缓冲区等复杂资源专项：`diamond_resource_test`，63 项检查 |
| 旧编译器 | **GCC 4.4.7 / CentOS 6.10** 实测：全部自测通过、valgrind 无泄漏、GCC 原生测试 66/68（2 项为测试设施依赖 C++11），见 [`docs/el6_gcc44验证.md`](docs/el6_gcc44验证.md) |

## 目录

```
.
├── src/                        库主体（唯一需要构建的工程）
│   ├── include/cxx14/          type_traits / move / variadic / atomic
│   │                           unique_ptr / shared_ptr_base / shared_ptr / shared_ptr_atomic
│   ├── src/libs.cpp            版本标识
│   ├── tests/                  自测 TU + GCC 失败复现
│   ├── tools/                  port_audit.py（保真度审计）、run_gcc_tests.py（GCC 测试运行器）
│   └── third_party/gcc-6.4/    原始基线头文件树、C++14 参考源码（reference/）、GCC 测试集
├── docs/                       设计文档（早期设计稿 + 移植说明）
└── 参考/                       外部参考项目（gitignore，不入库）
```

## 构建与测试

```bash
cmake -S src -B build
cmake --build build -j
ctest --test-dir build --output-on-failure        # 8/8
python3 src/tools/port_audit.py                   # 保真度审计
python3 src/tools/run_gcc_tests.py --profile cxx98 --jobs 8   # GCC 原生测试集
```

编译选项 `-std=c++98 -Wall -Wextra -pedantic` 由库的 INTERFACE 属性带出，
使用者只需 `target_link_libraries(app cxx14::smart_ptr)`。

## 老编译器兼容（GCC 4.4.7 / CentOS 6）

源码按 GCC 6.4 libstdc++ 改造，其中用到的 `__atomic_*`、`__is_final` 等
是 GCC 4.7 才引入的；为了在 CentOS 6 这类老环境可用，`src/include/cxx14/`
提供 `pre47_compat.hpp`：

- 缺失时补 `__ATOMIC_*` 内存序常量（0..5，与 `cxx14::memory_order` 一致），
  原子语义由 `ext_shim.hpp` 的同名 C++98 包装走自研原子模块（`__sync_*` / 自旋锁）；
- 老 GCC 上 `__is_final(T)` 退化为 0；
- `#pragma GCC diagnostic push/pop`（GCC 4.6 才有）用 `CXX14_DIAG_*` 宏退化；
- `make_shared<const T>` 的 `std::allocator<const T>` 陷阱用 `remove_cv` 规避。

实测（el6，GCC 4.4.7，`-std=c++98 -O2 -Wall -Wextra -pedantic`）：全部自测 0 警告通过，
`diamond_resource_test` 在 `-O0/-O1/-O2/-O3` 各 3 轮均通过，valgrind 0 error/0 leak。

## 工作流约定

- **唯一真实源**：`honor` 主机上的本仓库；所有代码与提交都在那里。
- **验证在本机**：编译、运行、测试在开发机（g++ 15.2 / clang++ 22.1.2 / cmake 4.2）完成，
  通过 `rsync`（排除 `.git`/`build`）同步源码到本机验证，结果汇总回 honor。

## 分支与提交

按模块分分支开发、完成后 rebase 到 `main` 再合并：

```
feat/traits       类型萃取（纯 C++98，不用内建）
feat/move         移动语义 tag/rvalue
feat/variadic     可变参数 typelist + 定元数构造
feat/atomic       原子锁（__atomic_*/__sync_* 三后端）
feat/smart-unique unique_ptr 改造（保真度 60.5%，可保留 8）
feat/smart-shared shared_ptr/weak_ptr 改造（保真度 69.2%/66.3%/84.3%）
feat/gcc-tests    GCC 6.4 测试集接入与四态运行器
```

## 溯源与许可

`src/include/cxx14/{unique_ptr,shared_ptr*}.hpp` 改造自 GCC 6.4 libstdc++
（`src/third_party/gcc-6.4/reference/`，GPLv3 + GCC Runtime Library Exception）；
原始 C++14 头文件与 `vendor.py` 生成脚本保留在 reference 目录供对照。
