# taskforge 适配 cxx14_on_cxx98 的差异报告

适配对象：

```text
/home/honor/桌面/code/cxx14_on_cxx98
branch: main
HEAD:   594b0d694 (v7.7.1)
```

## 结论

taskforge 已完成 C++98 语言级移植，当前一个源码树同时支持：

| 构建 | 标准 | 依赖 | 结果 |
|---|---|---|---|
| 默认 | C++14 | 标准库（`namespace cxx14 = std`） | 5/5 通过 |
| cxx14 | C++98 | 最新 cxx14_on_cxx98 | 5/5 通过 |

C++98 移植的主要工作不是替换 include，而是把 taskforge 自身的 C++14 语言
构造改成 C++98：

- lambda → 具名 functor；
- `auto` / trailing return / `decltype` → 显式类型 / `result_type`；
- `using` 别名 → `typedef`；
- 变参 `submit` → 固定 `result_type` 的可调用对象；
- `= delete` → 私有拷贝构造/赋值声明；
- `nullptr` → `NULL`；
- `std::to_string` / `std::stoll` → `taskforge::to_string` / `taskforge::stoll`。

## cxx14 API / 行为差异

以下差异在移植过程中被 taskforge 的兼容层绕过，未修改 cxx14 库本身。

### 1. `cxx14::function` / `packaged_task` 使用 C++98 weak result type

`cxx14::function` 和 `cxx14::packaged_task` 依赖可调用体的 `result_type`。
C++14 lambda 没有 `result_type`，标准库可以接受，这里不能：

```cpp
cxx14::function<int(int)> f = [](int x) { return x + 1; }; // 编译失败
```

taskforge 处理：所有回调改为具有 `result_type` 的 functor；线程池
`submit` 使用 `Fn::result_type`，不再使用 `decltype`。

### 2. `cxx14::result_of` 不是公开名

实际入口是内部契约 `cxx14::functional_contract::result_of`，而标准库提供
`std::result_of`。taskforge 不依赖该非公开名。

### 3. `cxx14::vector` 没有标准 move-aware `push_back`

`cxx14::vector<T>::push_back` 只有 `const T&`。对 move-only 的
`cxx14::thread`、`cxx14::future`、`cxx14::unique_ptr` 不能使用标准写法：

```cpp
cxx14::vector<cxx14::thread> threads;
threads.push_back(cxx14::thread(...)); // 失败
```

taskforge 处理：

- `thread` 容器使用 `emplace_back(...)`；
- `future` 容器使用 `shared_future` + `.share()`；
- 部分 move-only 成员改为 `shared_ptr` 管理。

这些是实际 API 差异，不只是编译写法差异。

### 4. `cxx14::make_shared` 不能转发非 const 左值引用

```cpp
struct S { S(Metrics&); };
cxx14::make_shared<S>(metrics); // 不能绑定 Metrics&
```

标准库 `make_shared` 会转发非 const 左值。taskforge 在 example 中使用：

```cpp
cxx14::shared_ptr<S>(new S(metrics));
```

### 5. 字符串相关（`string` / `to_string` / `stoll`）：库不纳入范围，taskforge 侧自补

**不是缺口，是既定边界**：字符串与字符串处理（含数值↔字符串转换）不属于
cxx14_on_cxx98 的范围——C++98 的 `<string>` / `<sstream>` / `strtol` 族已足够，
库不再单独提供 string 模块（上游 `未来改进清单.md` §3「明确不做」已登记）。

taskforge 侧自行补齐：`compat.hpp` 补 `cxx14::string` 别名，并提供项目内
`taskforge::to_string` / `stoll`。这是消费方约定，不向上游提需求。

### 6. 缺少 stdexcept 家族别名

`cxx14::invalid_argument` / `logic_error` / `runtime_error` / `out_of_range`
不存在；C++98 标准库已有这些类型。taskforge 统一使用 `std::` 版本，
`compat.hpp` 只做别名。

### 7. `cxx14::atomic` 只有 seq_cst

cxx14 文档明确只提供单一 seq_cst 语义，去除了 `memory_order` /
`*_explicit` / fence 等标准接口。taskforge 只使用默认 seq_cst，但这是与
标准库的 API 差异。

### 8. `cxx14::function` 无 SBO

cxx14 文档说明 function 的 `__stored_locally` 恒为 false，所有可调用体堆分配。
调用/拷贝/空态语义一致，性能/内存与标准库不同。

## 验证

```bash
# 默认 C++14 + std 别名
cmake -S . -B build-default -DCMAKE_BUILD_TYPE=Release
cmake --build build-default -j
ctest --test-dir build-default --output-on-failure

# C++98 + 最新 cxx14_on_cxx98
cmake -S . -B build-cxx14 \
  -DCMAKE_BUILD_TYPE=Release \
  -DTASKFORGE_USE_CXX14_LIB=ON \
  -DTASKFORGE_CXX14_ROOT=/home/honor/桌面/code/cxx14_on_cxx98
cmake --build build-cxx14 -j
ctest --test-dir build-cxx14 --output-on-failure
```

两套构建的 demo 输出一致：

```text
taskforge demo: orders=200 accepted=138 rejected=62 alerts=1
max notional order id=89 account=acct-9
```

CentOS 6.10 + CMake 2.8.12.2 额外验证：

```text
GCC 4.4.7  + C++98 + cxx14：5/5 通过
GCC 9.1.1  + C++98 + cxx14：5/5 通过
GCC 9.1.1  + 默认 C++14：   5/5 通过
```

## 建议

如果希望 cxx14 与标准库 API 完全一致，建议上游优先处理：

1. `function` / `packaged_task` 支持无 `result_type` 的可调用体（C++14 lambda）；
2. `vector` 增加标准 move-aware `push_back`/`emplace_back` 语义；
3. `make_shared` 正确转发左值/右值引用；
4. 公开 `result_of` 或明确文档化缺口；
5. 明确 `atomic` 仅 seq_cst 的 API 契约。

> 字符串与字符串处理（`string` / `to_string` / `stoll`）**不在此列**：库已明确
> 不纳入范围，由 taskforge 侧自补（见 §5），不再作为上游建议。

taskforge 侧当前通过兼容层保持可移植，不修改 cxx14 库。
