# honor 免密 SSH 与矩阵执行就绪验证

> **历史证据（非当前基线，不得作为豁免依据）**：本文是 `main = 7f1853b` 时点的
> **ssh / 工具链 / dry-run 就绪记录**：未编译库、未跑 ctest、未启动矩阵。表中 PASS 均为当时的
> 环境探测结果，不是测试/矩阵通过依据；当前环境可能已变化，本文数字
> **不得引用为“已通过/可放行”依据**，也不构成 allowlist/baseline/skip 豁免口径。
> 历史快照统一索引见 [历史文档索引](历史文档索引.md)。

> 基线：`main = 7f1853b`（已含 P53 的 honor 默认参数修正）；工作树 `/tmp/platform-team/p55`（分支 `platform/p55`）。
> 范围：**只做 ssh / 工具链 / dry-run**；未编译库、未跑 ctest、未启动矩阵。
> 历史结论：honor 免密 SSH 已生效（`BatchMode=yes` 直连成功）；`drive_matrix.sh --only honor --opts "" --dry-run`
> 真实输出 **8 组**，`/tmp` 路径、`python3`、机器锁、`CMAKE_BUILD_PARALLEL_LEVEL=2`/`MAKEFLAGS=-j2`、`--jobs 1` 均正确。
> 只需 1 处环境修复（authorized_keys），**当时 main 无需再改矩阵脚本**（历史结论；当前以最新代码与实跑为准）。

## 1. 免密 SSH 配置（真实过程）

- 本机公钥：`~/.ssh/id_rsa.pub`，指纹
  `3072 SHA256:49BIPeCX5uZGJLY17d9/awsGrjfGI2XUxVyaLBARnz0 wpx@tipray (RSA)`。
- 首次用密码（`sshpass`，密码已从仓库 `core.sshCommand` 口径取得）登录 honor，将公钥经
  `scp` 传输到 honor `/tmp/p55_id_rsa.pub`，再按“去重追加”写入 `~/.ssh/authorized_keys`：
  - 原有 4 条 keys；去重后追加本机 3072 RSA key → **5 条**；
  - 无空行、无重复（`grep -c '^$'` = 0，`sort | uniq -d` = 0）；
  - 权限：`$HOME` 700、`~/.ssh` 700、`authorized_keys` 600；
  - 本机公钥指纹已出现在 honor `authorized_keys` 中（`LOCAL_KEY_PRESENT_ON_HONOR=1`）。

## 2. BatchMode 免密 SSH 真实验证

任务命令（原样）：

```bash
$ ssh -o BatchMode=yes -o ConnectTimeout=10 honor@192.168.5.30 'echo ok'
ok        # rc=0
```

驱动同款探测（`drive_matrix.sh` 的 `run_host` 使用 `ssh -o BatchMode=yes -o ConnectTimeout=10 <host> true`）：

```text
$ ssh -o BatchMode=yes -o ConnectTimeout=10 honor@192.168.5.30 true
probe_rc=0
```

BatchMode 会话内取到的 honor 事实（未编译/未跑测试）：

```text
BATCH_OK=1
WHO=honor           UNAME=Linux aarch64       NPROC=8
HOME_PERM=700  SSHDIR_PERM=700  AK_PERM=600  AK_LINES=5
TMP=452G total, 233G avail                    # /tmp 可写，磁盘充足
STAGE_DIR_OK=1                                # /tmp/cxx14-p7-matrix 可创建/可写（已 rmdir 清理）
python3 = Python 3.12.3
g++     = g++ (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0
clang++ = Ubuntu clang version 18.1.3 (1ubuntu1)
flock   = util-linux 2.39.3
```

- 本机 `known_hosts` 已有 `192.168.5.30` 的哈希化主机条目（`ssh-keygen -F 192.168.5.30` 可查到），
  因此驱动不带 `StrictHostKeyChecking` 选项的 BatchMode 直连也能通过。
- 过程中出现过一次 `Connection reset by 192.168.5.30 port 22`（重试立即成功），判定为偶发 ssh 会话抖动，
  与密钥配置无关；见 §5 风险。

## 3. honor dry-run（8 组，真实输出）

```text
$ tools/cross_matrix/drive_matrix.sh --only honor --opts "" --dry-run
== dry-run：opts=[Debug O1 O2 O3] hosts=[honor] jobs=1 lock_timeout=21600s
-- [honor] style=remote root=/tmp/cxx14-p7-matrix python=python3 combos=8
     combo: gcc64    Debug / O1 / O2 / O3
     combo: clang64  Debug / O1 / O2 / O3
== dry-run：理论 16，组表有效 8，P28 排除 0，组表未列 8（未列项须写入 P28 排除清单，不在执行器伪造 UNSUPPORTED）
```

生成脚本（dry-run 打印、未执行）关键行全部符合预期：

```text
HOST=honor
ROOT=/tmp/cxx14-p7-matrix          # honor 只写 /tmp，不写仓库
PY=python3
LOCK=/tmp/cxx14-matrix-honor.lock  # 每机锁；flock -w 21600，无 flock 退化 mkdir 原子锁
JOBS=1
export CMAKE_BUILD_PARALLEL_LEVEL=2; export MAKEFLAGS=-j2   # honor 2 核策略
"$PY" "$ROOT/tools/cross_matrix/run_group.py" --repo "$ROOT" --cxx "$cxx" \
  --label "$tag" --opt "$opt" --extra-flags="$flags" --link-flags="$lflags" \
  --jobs "$JOBS" --out "/tmp/cxx14-grp-$tag" ...
# here-doc 组表仅：gcc64|g++|  clang64|clang++|（aarch64 仅 64 位）
```

- 8 组 = `gcc64`/`clang64` × `Debug/O1/O2/O3`；“组表未列 8”即 aarch64 32 位的
  `gcc32`/`clang32` × 4 档，**属 P28 客观排除**，不生成假结果。
- 生成脚本检查：`bash -n` OK、无未替换占位符、`GROUP-START` 循环按 8 组展开、`--jobs 1` 与 `--opt` 显式传递。
- 由于 P53 已在 main 修正 `HONOR_SSH/HONOR_ROOT/HONOR_GROUPS/--opts ""` 默认值，**本任务未再改脚本**。

## 4. 就绪判定

| 检查项 | 结果 |
|---|---|
| honor 免密（BatchMode）ssh | **PASS**（`echo ok` / `true` 探测均 rc=0） |
| authorized_keys 权限/去重 | **PASS**（700/600、5 条无重复、本机指纹存在） |
| honor dry-run 组合数 | **PASS 8 组**（64 位 × 2 编译器 × 4 优化档） |
| `/tmp` 构建路径与可写 | **PASS**（`/tmp/cxx14-p7-matrix` 可创建可写，已清理） |
| python3/工具链路径 | **PASS**（`python3` 3.12.3、`g++` 13.3.0、`clang++` 18.1.3、`flock` 可用） |
| 每机锁 / 串行 / 2 核口径 | **PASS**（生成脚本含锁与 `--jobs 1`、`CMAKE_BUILD_PARALLEL_LEVEL=2/MAKEFLAGS=-j2`） |

## 5. 剩余风险（执行前须知）

1. **honor 仍保留密码登录与其它 4 条历史公钥**（`wpx@tipray` ed25519、`yxl3.14@qq.com`×2、
   `dsh-phone@localhost`）。本任务只做“追加本机 key 并验证免密”，未禁用密码/清理旧 key；
   矩阵执行不受影响（BatchMode 只用密钥），但是否收紧属安全策略，需另行决定。
2. **未验证 honor 上库测试/矩阵实际运行**：本任务按边界只做 ssh/dry-run；`run_group.py` 在
   aarch64 PRoot 下的真实编译/运行、`src/tests` 发现数量、失败日志行为需在最终矩阵首组观察
   （建议首组只跑 `honor-gcc64-Debug`，确认 `HOST-START`→`LOCK-ACQUIRED`→`GROUP-START`→`RESULT`）。
3. **2 核策略**：驱动导出 `CMAKE_BUILD_PARALLEL_LEVEL=2`/`MAKEFLAGS=-j2` 作为策略口径；
   实际矩阵走 `run_group.py` 单进程（不构建 CMake），未实测 CPU 占用；最终矩阵时建议
   honor 侧顺带记录 `uptime`/进程数。
4. **ssh 偶发抖动**：本次配置中出现一次 `Connection reset`（重试成功）。驱动只有
   `BatchMode + ConnectTimeout=10`，长矩阵无 `ServerAliveInterval`/重试；如 honor 8 组过程中出现
   连接中断，驱动会按机器失败退出（不吞错），需在总报告注明或后续增强重试。
5. **口径**：dry-run 的“理论 16 / 有效 8 / 未列 8”中，**honor 有效 8 组、32 位 8 组客观排除**；
   最终报告不得把 32 位写成 UNSUPPORTED 执行结果。

## 6. 复现命令

```bash
# 环境：本机 ~/.ssh/id_rsa.pub 已追加到 honor ~/.ssh/authorized_keys（700/600）
ssh -o BatchMode=yes -o ConnectTimeout=10 honor@192.168.5.30 'echo ok'
tools/cross_matrix/drive_matrix.sh --only honor --opts "" --dry-run
```

> 本任务未修改库代码/测试/CI 脚本；仅新增本报告（`docs/honor_ssh_readiness.md`）。
