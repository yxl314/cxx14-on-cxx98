# cxx14/detail/platform/os/posix/ —— POSIX OS 后端（P2a）

平台层差异优化方案 P2a 产物。P1 已把旧 `detail/concurrency/gthread.hpp` 的
pthread 分支原样迁到 `gthread.hpp`；P2a 在**本目录内**补齐 OS 原语并做后端内
清理，保持 `__gthread_*` C API 与既有语义/超时/错误码行为不变。

接口约定（P2a/P2b/P5 共用，lead 整理）：`/tmp/platform-team/INTERFACE.md`。
Win32/SINGLE 后端（P2b）提供同名文件与同名结构；P5（或 P6b）在
`select/backend.hpp` 统一补 `platform_backend<id>::{clock,wait_address}` typedef，
P2a 不改该文件。

## 文件

| 文件 | 内容 |
|---|---|
| `gthread.hpp` | POSIX/pthread gthread 原语（GCC 6.4 `bits/gthr-posix.h` 的 C++98 改造）：mutex / recursive_mutex（含 timedlock，macOS 缺失时按绝对 deadline 轮询回退）/ condition_variable（timedwait）/ thread（create/join/detach/equal/self）/ once / TLS / yield / rwlock（含 timed 变体）。P2a 把 macOS 的 timedlock/rwlock timed 回退中的 `clock_gettime` 比较改为复用本目录 `clock` 原语（同一口径、去重）。 |
| `wait_address.hpp` | `posix::wait_address`：Linux futex 路径（`FUTEX_WAIT_BITSET\|FUTEX_CLOCK_REALTIME\|FUTEX_PRIVATE_FLAG`，绝对 CLOCK_REALTIME 超时；`-DCXX14_ATOMIC_FUTEX_NO_LINUX` 可强制关闭以验证回退路径）+ 其它 POSIX 的地址哈希桶 pthread mutex/cond 回退（32 桶，静态 `PTHREAD_*_INITIALIZER` 初始化，无运行期构造/析构）。 |
| `clock.hpp` | `posix::clock`：`has_monotonic`、`now_realtime_ns()`（等待超时口径）、`now_monotonic_ns()`（有单调时钟时）、`now_wall_ns()`（chrono system_clock 口径，维持 gettimeofday 既有语义）。三种时钟源路径：Linux `syscall(__NR_clock_gettime)`（避免 el6 librt 链接）> libc `clock_gettime` > 仅 `gettimeofday`（坦诚降级：`has_monotonic=0`）。 |

## 语义要点

- **单序/超时口径**：`wait_address::wait(addr, expected, has_timeout, abs_sec,
  abs_nsec)` 的 `expected` 是**完整 32 位字**（含 atomic_futex 的 waiter bit），
  超时是**绝对 CLOCK_REALTIME**；返回 `false` 当且仅当「截止时间到且值仍等于
  expected」，值已变 / `EAGAIN` / `EINTR` / 伪唤醒返回 `true`（调用方重读值）——
  与 GCC 6.4 `atomic_futex::_M_futex_wait_until` 完全同口径，P5 接线时零语义损失。
- **notify 不 deref 地址**：futex 路径由内核按地址唤醒；回退路径只把地址当哈希
  键。因此允许对象销毁后 notify（atomic_futex 明确依赖这一点）。
- **回退实现的 notify_one = 桶级 broadcast**：比 `notify_one` 更强的合法实现；
  同桶异地址的等待者只会被伪唤醒并重查谓词，不会丢唤醒（经典 condvar 谓词
  握手，notify 与等待在同一桶锁内完成）。代价是回退路径的唤醒更"吵"，仅用于
  无 futex 的 POSIX 平台。
- **has_monotonic 诚实降级**：无 `CLOCK_MONOTONIC` 源时为 0 且不提供
  `now_monotonic_ns()`（编译期由上层选择是否提供 steady_clock），不拿墙钟冒充。

## 测试钩子（测试用，生产构建不要定义）

- `CXX14_ATOMIC_FUTEX_NO_LINUX`：detect.hpp 既有开关，令 `CXX14_PLATFORM_HAS_FUTEX=0`
  → 强制 wait_address 回退路径（本任务在 Linux 上用它验证回退实现）。
- `CXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY`：把 clock 强制到
  「只有 gettimeofday」模式（`has_monotonic=0`），用于验证无 clock_gettime 平台
  的兼容路径。

## P2a 验证（真实结果，详见完成报告）

- Linux 64/32：GCC 15.2 / Clang 22.1 × {futex, 强制回退}；
- macOS 15 x86_64：Apple clang 17（回退路径）、Homebrew GNU GCC 14.4；
- 用例：`wait_address_test`（两条路径各 31 checks）、`clock_test`（20 checks；
  强制 gettimeofday 17 checks）、原有并发用例（gthread 78 / mutex 46 /
  condition_variable / thread 48 / shared_mutex 63 / future / atomic_futex 78 /
  atomic 257 checks）；
- 本机 `ctest` 85/85（std_deps_guard 需隔离 `/tmp/cxx14_std_deps_probe` 后跑，
  否则会与并行 agent 的 ctest 互相覆盖临时 TU 造成假失败）。

## 未覆盖 / 交接

- 本目录只提供后端原语；`platform_backend<id_posix>::clock/wait_address` 的
  typedef、atomic_futex/chrono 的上层接线由 P5/P6b 完成，本任务不改这些文件。
- 未实机验证的 POSIX 变体：FreeBSD、Cygwin、MinGW（winpthreads）。其中
  MinGW 走「无 futex → pthread 回退」；代码路径与 macOS 相同，但本任务矩阵
  未包含 Windows MinGW 实跑（P7 全矩阵覆盖）。
