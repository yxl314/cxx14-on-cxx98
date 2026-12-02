# MSVC / Win32 线程后端独立自测

本目录是 **MSVC 专属**的独立测试（`src/tests/` 根目录的自动发现只 glob
`tests/*.cpp`，不会编译本目录；Linux/GCC 门禁不受影响）。

被测头：`src/include/cxx14/detail/platform/os/win32/gthread.hpp`（P6b 起；
经 `detail/concurrency/gthread.hpp` 转发层包含，公开面为 `<cxx14/concurrency/concurrency.hpp>`）
（Win32 真实线程后端：**普通 mutex = SRWLOCK（非递归）** /
**recursive_mutex = CRITICAL_SECTION** / `CONDITION_VARIABLE` /
`_beginthreadex` / 自管 once 三态机 / FLS TLS / 自实现读写锁），
由 `detail/platform/detect.hpp` 的 `CXX14_GTHREAD_WIN32` 在 MSVC 上选择。

测试只包含该 detail 头，不依赖 cxx14 其它模块（core 头文件的 MSVC 适配
由其它任务负责；公共 `<cxx14/concurrency/*.hpp>` 的完整用例在 core 合入后
由门禁统一验证）。

## 运行

在 Windows 11 + VS2022 MSVC 19.51（`cl`）上：

```bat
rem 64 位
src\tests\win32\run_win32_thread_test.bat x64

rem 32 位
src\tests\win32\run_win32_thread_test.bat x86
```

脚本在仓库内可直接跑：若本目录没有 `include\cxx14\cxx14.hpp` 拷贝，会自动回退
到仓库的 `src\include`（`%~dp0..\..\include`）。
`vcvarsall.bat` 默认按本机 VS2022 安装位置（`D:\Program Files\Microsoft
Visual Studio\VC\Auxiliary\Build\vcvarsall.bat`）查找；其它机器用环境变量
`VCVARSALL` 指定。

手工等价命令：

```bat
call "%VCVARSALL%" amd64          rem x86 用 %VCVARSALL% x86
cl /nologo /std:c++14 /EHsc /utf-8 /W4 /WX /I<repo>\src\include ^
   win32_thread_test.cpp /Fe:win32_thread_test_x64.exe
win32_thread_test_x64.exe
```

退出码 = 失败断言数（0 = 全通过）；输出形如
`checks=NN failures=0`。

## 覆盖

| 用例 | 验证点 |
|---|---|
| mutex / recursive_mutex | 普通 mutex 非递归（同线程 trylock=EBUSY，pthread 默认语义）、静态初始化器 `CXX14_GTHREAD_MUTEX_INIT`；跨线程 trylock=EBUSY；recursive_mutex 递归加锁 |
| condition_variable | 两线程 mutex+condvar 握手 2000 轮（不 sleep 猜时序）；timedwait 超时=ETIMEDOUT；被 signal 唤醒=0 |
| once | callable 抛异常后重试（C++14 call_once 语义）；并发 8 线程只执行一次 |
| thread | create/join 返回值（含 x64 完整 `void*` 指针回传）；join 自死锁=EDEADLK；detach；self/equal 身份 |
| TLS key | setspecific/getspecific；线程退出析构器恰好一次 |
| timedlock | 绝对 CLOCK_REALTIME deadline → 剩余毫秒换算 |
| rwlock | 并发读者同时持有；写者互斥；trylock=EBUSY；timed 读锁超时 |
| this_thread | yield；sleep_for 下界（不设墙钟上界，机器卡顿不判失败） |

## 已知边界（详见头文件注释）

- 普通 `mutex` 基于 `SRWLOCK`（非递归），与 pthread 默认 mutex 语义一致；
  `recursive_mutex` 基于 `CRITICAL_SECTION`（可重入，无静态初始化器）；
- `join` 的 `void*` 返回值经线程记录结构回传（完整 x64 指针）；Win32 的原生
  线程退出码本身只有 32 位，直接用 native handle 的调用方看到的是低 32 位；
- `once` 用进程级 SRWLOCK+CONDITION_VARIABLE 自管三态机（异常可重试），
  不同 `once_flag` 共享同一把内部锁；
- 读写锁自实现，写者优先；无自死锁检测（`EDEADLK` 不返回）；
- 超时接口是"绝对 deadline + 轮询"，语义为"不早于 deadline 放弃、可能晚于
  deadline 返回"（与 `CLOCK_REALTIME` 的 pthread timed 接口同口径）。
