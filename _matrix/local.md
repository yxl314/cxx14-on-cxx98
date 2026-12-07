# 本机（localhost）矩阵环境说明（task-53）

## 工具链

| 项 | 版本 |
|---|---|
| 操作系统 | Ubuntu 26.04（x86_64，内核 6.x） |
| gcc / g++ | 15.2.0（默认 `gcc`/`g++`） |
| gcc / g++ 11 | 11.5.0（`gcc-11`/`g++-11`） |
| clang / clang++ | 22.1.2（默认 `clang`/`clang++`） |
| CMake | 4.2.3（新写法 `-S/-B` + `cmake --build` + `ctest --test-dir` 可用） |
| GNU Make | 4.4.1 |
| ssh | 本机 `/etc/ssh/ssh_config.d/20-systemd-ssh-proxy.conf` 权限异常（nobody 属主）导致原生 `ssh` 读配置失败；矩阵用 `_matrix/bin/ssh` 包装（`-F /dev/null` + 显式 127.0.0.1）绕过，不改系统配置 |

## 32 位（-m32）依赖

| 包 | 版本 |
|---|---|
| gcc-multilib / g++-multilib | 4:15.2.0-5ubuntu1 |
| libc6-dev-i386 | 2.43-2ubuntu2.7 |
| lib32gcc-15-dev / lib32stdc++-15-dev | 15.2.0-16ubuntu1 |
| lib32gcc-s1 / lib32stdc++6 | 16-20260322-1ubuntu1 |
| gcc -m32 冒烟 | OK（`int main(){return 0;}` 编译运行通过） |
| clang -m32 冒烟 | OK；i386 下 8 字节原子操作降级为 `__atomic_*` 库调用，**需链接 `-latomic`**（`/usr/lib32/libatomic.so.1` 已安装；与 lead 发现 L-14 一致，属 task-55 构建/CONSUMER 文档收口项） |

## Sanitizer 可用性

| Sanitizer | 编译探测 | 运行探测 | 备注 |
|---|---|---|---|
| ASan | OK（`-fsanitize=address` 编译链接通过） | 需 `ASAN_OPTIONS=verify_asan_link_order=0`（本机 runtime 顺序告警为环境问题，非工程问题） | 本任务用 `detect_leaks=1` 跑全量 |
| UBSan | OK（`-fsanitize=undefined`） | OK | `print_stacktrace=1`、`-fno-sanitize-recover=all` |
| TSan | OK（`-fsanitize=thread`） | OK（无需特殊 LD_PRELOAD；与 ASan 不能同用） | 全量 ctest 中已知不兼容用例按输出逐条登记原因（不静默跳过） |

## 矩阵执行方式

- 执行器：`_matrix/run_matrix.sh`（lead 维护），`host=localhost`；`git archive HEAD`
  快照到 `~/cxx14-matrix/<label>/`，逐配置 configure → build（`-j2`）→ ctest（`-j2`）。
- `PATH=_matrix/bin:$PATH` 提供 ssh 包装器；本机无跨机传输，快照仍走 tar-over-ssh。
- 本机矩阵共 **19 配置**：gcc15 × {dbg,O1,O2,O3} × 64 + O3-32；gcc11 × {O1,O2,O3} × 64/32；
  clang22 × {O0,O1,O2,O3} × 64/32（clang22 O2-32 待 libatomic 收口后重跑）。
- 负载控制：每批 2 配置并行，每配置 build/ctest `-j2`；sanitizer/FORTIFY 构建串行 `-j2`。
