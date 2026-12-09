# taskforge —— 多线程可观测任务编排 / 告警引擎

一个不依赖外部框架的复合业务示例项目，用来作为 `cxx14_on_cxx98` 的完整业务示例。
`cxx14_on_cxx98` 库头是**纯 C++98** 代码，本示例的**消费方标准可自选**
（C++98/11/14/17/20 均可编译本库，语义仍为 C++98）。

本目录有**两种集成方式**：作为 `cxx14_on_cxx98` 顶层构建的可选子工程
（`-DCXX14_BUILD_EXAMPLES=ON`，推荐，示例直接消费本库的 `cxx14_smart_ptr` 目标），
或独立工程（自带 `project()`，默认 C++14 + std 别名）。两种方式共覆盖
**三种构建模式 + 一种消费方标准组合**，详见 [构建方式](#构建方式) 一节。

当前阶段已完成 **V2 架构**，覆盖：

- 多线程任务提交与执行；
- 任务优先级、有界队列、取消、超时；
- DAG 任务依赖、fan-out/fan-in、失败传播；
- 有背压多阶段流水线；
- 延迟/定时任务；
- 指标采集、时间序列、滑动窗口；
- 阈值告警与冷却；
- 插件注册表；
- `shared_timed_mutex` 配置热更新；
- `unique_ptr` / `shared_ptr` / `weak_ptr` 生命周期；
- 电商交易风控业务流水线。

## 构建模式与消费方标准

同一套源码支持**三种构建模式 + 一种消费方标准组合**：

```cpp
// include/taskforge/compat.hpp
#if defined(TASKFORGE_USE_CXX14_LIB)
#include <cxx14/cxx14.hpp>
#else
#include <... standard headers ...>
namespace cxx14 = std;
#endif
```

- **模式一（顶层随主构建）**：`-DCXX14_BUILD_EXAMPLES=ON`，C++98 消费纯 C++98 库；
- **模式二（独立 std 基线）**：默认 C++14 + std 别名，作为行为基线；
- **模式三（独立 cxx14 库）**：`-DTASKFORGE_USE_CXX14_LIB=ON`，消费方标准默认
  C++98（交付标准）；
- **组合四（C++14 消费方 + 纯 C++98 库）**：`-DTASKFORGE_USE_CXX14_LIB=ON
  -DTASKFORGE_CXX_STANDARD=14`，验证「新标准编译器包含纯 C++98 库头」。

标准与库集成已解耦（R4 T10）：`TASKFORGE_CXX_STANDARD` 可取
`98/11/14/17/20`；默认 cxx14 库模式 98、std 别名模式 14（std 基线自身使用
`std::shared_timed_mutex`，要求 C++14+）。

业务代码统一使用 `cxx14::` 命名空间：

```cpp
cxx14::shared_ptr<TaskState>
cxx14::unique_ptr<T>
cxx14::weak_ptr<Cache>
cxx14::vector<Order>
cxx14::chrono::milliseconds
cxx14::thread
cxx14::shared_timed_mutex
```

源码已经 C++98 语言级化：lambda 全部改成具名 functor，`auto` / `using` /
`decltype` / 变参模板 / `= delete` 等已移除。

## 模块/能力

| 模块 | 文件 | 项目中的实际用途 |
|---|---|---|
| 线程池 | `thread_pool.hpp` | 并发处理订单 |
| 优先级队列 | `thread_pool.hpp` | 高优先级任务先执行 |
| 有界队列 | `bounded_queue.hpp` | 生产/消费背压、超时等待 |
| DAG | `task_graph.hpp` | 订单处理后的告警/报表依赖 |
| 背压流水线 | `backpressure_pipeline.hpp` | 订单审计 stage 链 |
| Scheduler | `scheduler.hpp` | 延迟心跳/定时任务 |
| future/promise | `thread_pool.hpp` | 任务结果与异步等待 |
| 指标 Counter/Gauge | `metrics.hpp` | 订单量、拒单量、风险分 |
| 时间序列 | `time_series.hpp` | 名义金额窗口、P50/P95 |
| 滑动窗口 | `time_series.hpp` | 账户级频控 |
| 告警 | `alert.hpp` | 高风险管理事件告警 |
| 配置中心 | `config_store.hpp` | 读写锁 + 热更新 + 弱引用观察者 |
| 对象池 | `resource_pool.hpp` | 订单上下文复用、自定义删除器 |
| 弱缓存 | `resource_pool.hpp` | 缓存对象生命周期管理 |
| 插件注册表 | `registry.hpp` | 风控策略/流水线阶段装配 |
| 业务流水线 | `pipeline.hpp` | 校验 → 画像 → 风险决策 → 落单 |

技术点覆盖：

- `vector`、`deque`、`map`、`unordered_map`、`priority_queue`、`bitset`、`tuple`、`pair`；
- `algorithm` 的 `sort`、`max_element`；
- `thread`、`mutex`、`condition_variable`、`shared_timed_mutex`、`shared_lock`；
- `future`、`shared_future`、`promise`、`packaged_task`、`atomic`；
- `shared_ptr`、`unique_ptr`、`weak_ptr`、`make_shared`、自定义删除器；
- `chrono`、`error_code`、`function`、`type_index`。


## 构建方式

### 方式一：作为 cxx14_on_cxx98 顶层构建的可选示例（推荐）

在 `cxx14_on_cxx98` 仓库根执行（`CXX14_BUILD_EXAMPLES` 默认 OFF，示例不污染
默认构建/测试口径）：

```bash
cmake -S . -B build-ex -DCXX14_BUILD_EXAMPLES=ON -DCXX14_ENABLE_INFRA_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-ex -j2
ctest --test-dir build-ex -N                 # 335 项 = 330 主测试 + 5 示例测试
ctest --test-dir build-ex -L cxx14_examples  # 只跑 taskforge 示例测试（5 项）

# 叠加 infra 门禁测试集（发布验收口径）：380 项 = 375 主测试 + 5 示例测试
cmake -S . -B build-ex -DCXX14_BUILD_EXAMPLES=ON \
      -DCXX14_ENABLE_INFRA_TESTS=ON -DCMAKE_BUILD_TYPE=Release
```

此模式下本目录是 `add_subdirectory(example/taskforge)` 子工程：不重复声明
`project()`/`cmake_minimum_required()`，`TASKFORGE_USE_CXX14_LIB` 默认 ON
（C++98），taskforge 直接链接父工程的 `cxx14_smart_ptr` 目标消费本库，
示例测试统一打标签 `cxx14_examples`（与主测试集 `cxx14_public` 分离）。

### 方式二：独立构建（示例工程自带 project()）

```bash
# 默认：C++14 + std 别名（行为基线）
cmake -S example/taskforge -B build-default -DCMAKE_BUILD_TYPE=Release
cmake --build build-default -j2
ctest --test-dir build-default --output-on-failure    # 5/5

# C++98 + cxx14_on_cxx98（库根默认自动取 example/taskforge/../..，
# 若把本目录拷到仓库外，用 -DTASKFORGE_CXX14_ROOT 覆盖）
cmake -S example/taskforge -B build-cxx14 \
  -DCMAKE_BUILD_TYPE=Release \
  -DTASKFORGE_USE_CXX14_LIB=ON \
  -DTASKFORGE_CXX14_ROOT=/path/to/cxx14-on-cxx98
cmake --build build-cxx14 -j2
ctest --test-dir build-cxx14 --output-on-failure      # 5/5

# 组合四：C++14 消费方 + 纯 C++98 库（新的标准档位，验证库头在 C++14 下
# 按 C++98 语义编译）；TASKFORGE_CXX_STANDARD 可取 98/11/14/17/20
cmake -S example/taskforge -B build-cxx14-std14 \
  -DCMAKE_BUILD_TYPE=Release \
  -DTASKFORGE_USE_CXX14_LIB=ON \
  -DTASKFORGE_CXX_STANDARD=14
cmake --build build-cxx14-std14 -j2
ctest --test-dir build-cxx14-std14 --output-on-failure   # 5/5
```

独立模式的 `TASKFORGE_USE_CXX14_LIB=ON` 会探测库布局：
现行布局 `<root>/include` + `<root>/src/libs.cpp`，兼容重构前旧布局
`<root>/src/include` + `<root>/src/src/libs.cpp`。

两种集成方式、三种构建模式 + 组合四均 0 warning，测试 5/5 通过。cxx14 库的
API 差异、绕过方式和上游建议见
[`docs/cxx14-api-differences.md`](docs/cxx14-api-differences.md)。

## 构建与测试（独立模式）

```bash
cd example/taskforge
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j2
ctest --test-dir build --output-on-failure
./build/taskforge_demo
```

CMake 2.8.12 老版本不支持 `-S/-B` 和 `cmake --build -j`，使用：

```bash
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j2
ctest --output-on-failure
./taskforge_demo
```

当前 5 个测试目标（标签 `cxx14_examples`）：

| 测试 | 覆盖 |
|---|---|
| `taskforge_tests` | 线程池、优先级、取消、拒绝、Scheduler、指标、告警、注册表、Pipeline |
| `taskforge_graph_pipeline_tests` | 有界队列、DAG、失败传播、取消、背压流水线、stage 异常 |
| `taskforge_lifetime_time_config_tests` | ResourcePool、weak_ptr、WeakCache、TimeSeries、滑动窗口、ConfigStore 并发读写 |
| `taskforge_stress_tests` | 5000 任务压力、future 异常、Scheduler 超时/取消、100 节点 DAG 链 |
| `taskforge_demo` | 完整电商风控业务示例 |

本机验证结果：

```text
100% tests passed, 0 tests failed out of 5
```

### CentOS 6.10 验证

CentOS 6.10 上使用 **CMake 2.8.12.2** 和两套编译器验证：

| 编译器 | 构建 | 结果 |
|---|---|---|
| GCC 4.4.7 | C++98 + cxx14 | 5/5 通过 |
| GCC 9.1.1 | C++98 + cxx14 | 5/5 通过 |
| GCC 9.1.1 | 默认 C++14 + std | 5/5 通过 |

CentOS 6 构建命令：

```bash
mkdir -p build-cxx14 && cd build-cxx14
cmake .. -DCMAKE_BUILD_TYPE=Release \
  -DTASKFORGE_USE_CXX14_LIB=ON \
  -DTASKFORGE_CXX14_ROOT=/home/wpx/cxx14_on_cxx98
make -j2
ctest --output-on-failure
./taskforge_demo
```

### Sanitizer 验证

ASan + UBSan：

```bash
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS='-fsanitize=address,undefined -fno-omit-frame-pointer' \
  -DCMAKE_EXE_LINKER_FLAGS='-fsanitize=address,undefined'
cmake --build build-asan -j
ASAN_OPTIONS=verify_asan_link_order=0:detect_leaks=1:abort_on_error=1 \
UBSAN_OPTIONS=halt_on_error=1 \
ctest --test-dir build-asan --output-on-failure
```

TSan：

```bash
cmake -S . -B build-tsan -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS='-fsanitize=thread -fno-omit-frame-pointer -g' \
  -DCMAKE_EXE_LINKER_FLAGS='-fsanitize=thread'
cmake --build build-tsan -j
TSAN_OPTIONS=halt_on_error=1 ctest --test-dir build-tsan --output-on-failure
```

> 本机环境注入了 `libtr_inject64`，ASan 需要 `verify_asan_link_order=0`；
> 普通 C++14 构建不受影响。

## 示例业务

`demo/risk_pipeline.cpp` 是一个简化的电商交易风控流水线：

```text
订单输入
  → ValidateStage      账号/标的/价格/数量校验
  → EnrichStage        按地区/名义金额计算风险分
  → RiskDecisionStage  高风险拒单 + 账户滑动窗口频控
  → SinkStage          落单 + 指标累计
  → BackpressurePipeline 订单审计
  → DagScheduler       告警评估 / 最大名义金额报表
  → AlertManager       高风险管理事件告警
```

示例还使用：

- `ResourcePool<OrderContext>` 复用订单上下文；
- `ConfigStore` 读取风险阈值；
- `TimeSeries` 记录名义金额；
- `SlidingWindowCounter` 做账户级限流；
- `DAG` 做告警和报表的依赖调度；
- `Scheduler` 做延迟心跳；
- `FeatureFlags` 的 `bitset` 做 trace 开关。

示例输出固定为：

```text
[alert] high-risk-order value=5 high risk order detected
taskforge demo: orders=200 accepted=138 rejected=62 alerts=1
max notional order id=89 account=acct-9
metric orders.accepted=138
metric orders.audited=138
metric orders.enriched=143
metric orders.high_risk=5
metric orders.invalid=57
metric orders.rejected=5
metric orders.sunk=138
metric orders.valid=143
```

## 后续移植路线

1. `TASKFORGE_USE_CXX14_LIB` 构建选项已接入；
2. C++98 语言级移植已完成，默认 C++14 和 C++98 + cxx14 均 5/5 通过；
3. 在 Win11 / Ubuntu16/22/26 / macOS / CentOS6 / honor 上做编译和运行矩阵；
4. 按 `cxx14_on_cxx98` 的 CMake 兼容层要求，最终支持 CMake 2.8.12。

## 目录

```text
include/taskforge/
  compat.hpp                 cxx14/std 别名入口
  task.hpp                   任务句柄、错误、队列项
  thread_pool.hpp            线程池
  bounded_queue.hpp          有界阻塞队列
  task_graph.hpp             DAG 任务图
  backpressure_pipeline.hpp  有背压多阶段流水线
  scheduler.hpp              延迟调度器
  metrics.hpp                指标
  alert.hpp                  告警
  time_series.hpp            时间序列/滑动窗口
  config_store.hpp           shared_mutex 配置中心
  resource_pool.hpp          对象池/弱缓存
  registry.hpp               插件注册表
  pipeline.hpp               业务流水线
src/                         实现
demo/                        电商风控业务示例入口（risk_pipeline.cpp）
tests/                       综合/压力测试
CMakeLists.txt               构建入口/标准选项描述（独立 project() / 顶层 add_subdirectory / TASKFORGE_CXX_STANDARD）
```
