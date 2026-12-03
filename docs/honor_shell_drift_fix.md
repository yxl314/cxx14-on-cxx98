# honor shell 环境单一事实源与漂移自检报告（task-133）

- 日期：2026-12-03
- 设备：honor `honor@192.168.5.30`（Ubuntu 24.04.5 LTS PRoot aarch64，默认 shell `/usr/bin/zsh`）
- 基线：task-130 honor 矩阵结束后执行；未与矩阵并发，未改系统 `/etc`，未使用 `/tmp`
- 结论：**5 个 shell 启动场景全部一致，checker rc=0；幂等性通过；用户 Qt/npm 变量值保持不变**

## 1. 修改前真实漂移（checker rc=1）

检查器：`~/.local/bin/shell-drift-check`（自 `/home/wpx/桌面/tmp/shell-drift-check.py` 安装）

```text
场景             PATH条目   PATH   命令解析       重复项      空元素
bash:-lc       3        基准     一致         无        无
bash:-ic       6        差异     差异         无        无
zsh:-lc        6        差异     差异         无        无
zsh:-ic        6        差异     差异         无        无
sh:-lc         3        一致     一致         无        无
结论: 发现 6 处漂移
```

具体差异：

- `bash:-ic` / `zsh:-lc` / `zsh:-ic` 比 `bash:-lc` 多：
  `/home/honor/.npm-global/bin`、`/opt/Qt/6.12.0/gcc_arm64/bin`、
  `/opt/Qt/6.12.0/gcc_arm64/libexec`；
- 命令解析差异：`qmake` 在 bash:-lc/sh:-lc 为 `/usr/bin/qmake`，在其余 3 场景为
  `/opt/Qt/6.12.0/gcc_arm64/bin/qmake`；
- `g++`、`clang++`、`python3` 修复前在所有场景均解析为 `/usr/bin/*`，未变化；
- PATH 无重复项/空元素，但条数与内容集合漂移。

修改前日志：`/home/honor/shell-drift-before.log`（checker rc=1）。

## 2. 修改内容

### 2.1 单一事实源

- 保留原 `~/.config/shell-env.sh` 全部用户增量（Qt 6.12.0/npm/本地 bin、PATH 去重、
  `CMAKE_PREFIX_PATH` 等），复制为 **`~/.config/shell/env.sh`**（1482 bytes，内容逐字保留）；
- 原 `~/.config/shell-env.sh` 改为兼容入口，仅两行注释 + `. "$HOME/.config/shell/env.sh"`；
- 所有 shell 启动文件统一 source `~/.config/shell/env.sh`。

### 2.2 启动文件挂钩（每文件一行）

| 文件 | 改动 | 备份 |
|---|---|---|
| `~/.zshenv` | 旧 `shell-env.sh` 行替换为 `env.sh` 一行 | `.zshenv.bak-drift-20261203154600` |
| `~/.zshrc` | 顶部统一 `env.sh` 一行（移除旧 `shell-env.sh` 行） | `.zshrc.bak-drift-20261203154600` |
| `~/.zprofile` | 新建，`env.sh` 一行 | 原本不存在 |
| `~/.profile` | 末尾统一 `env.sh` 一行（保留原有 `$HOME/bin`/`.local/bin` 逻辑） | `.profile.bak-drift-20261203154600` |
| `~/.bashrc` | 顶部统一 `env.sh` 一行（移除底部旧行） | `.bashrc.bak-drift-20261203154600` |
| `~/.bash_profile` | 新建，`[ -f "$HOME/.profile" ] && . "$HOME/.profile"` 一行桥接 | 原本不存在 |
| `~/.config/shell-env.sh` | 兼容 wrapper | `.config/shell-env.sh.bak-drift-20261203154600` |

- 备份均在 honor 用户 home，时间戳 `20261203154600`；未改 `/etc`，未写 `/tmp`。
- `~/.local/bin/shell-drift-check` 已安装并 `chmod +x`；`~/.local/bin` 本身由
  `env.sh` 加入 PATH，5 场景均可直接调用。

## 3. 修改后真实结果（checker rc=0）

```text
场景             PATH条目   PATH   命令解析       重复项      空元素
bash:-lc       6        基准     一致         无        无
bash:-ic       6        一致     一致         无        无
zsh:-lc        6        一致     一致         无        无
zsh:-ic        6        一致     一致         无        无
sh:-lc         6        一致     一致         无        无
幂等性: 通过 ✓
结论: 无漂移 ✓  (5 个启动场景的 PATH/命令解析一致, 无重复项/空元素)
```

5 场景 PATH 集合（顺序可不同，checker 按无重复集合比对）：

```text
/home/honor/.local/bin
/home/honor/.npm-global/bin
/opt/Qt/6.12.0/gcc_arm64/bin
/opt/Qt/6.12.0/gcc_arm64/libexec
/usr/bin
/bin
```

修复后命令解析（5 场景一致）：

| 命令 | 解析路径 |
|---|---|
| `g++` | `/usr/bin/g++` |
| `clang++` | `/usr/bin/clang++` |
| `python3` | `/usr/bin/python3` |
| `qmake` | `/opt/Qt/6.12.0/gcc_arm64/bin/qmake` |

修改后日志：`/home/honor/shell-drift-after-final.log`（checker rc=0）。

## 4. 复现与回滚

复现：

```bash
ssh honor@192.168.5.30 '~/.local/bin/shell-drift-check'
# rc=0，输出“结论: 无漂移 ✓”
```

回滚（任选缺失文件）：

```bash
TS=20261203154600
for f in .zshenv .zshrc .profile .bashrc .config/shell-env.sh; do
  [ -f "$HOME/$f.bak-drift-$TS" ] && cp -a "$HOME/$f.bak-drift-$TS" "$HOME/$f"
done
rm -f "$HOME/.zprofile" "$HOME/.bash_profile"   # 本次新建
# 如需保留检查器可不动 ~/.local/bin/shell-drift-check*
```

回滚后原 `~/.config/shell-env.sh` 与旧 shell 启动文件恢复，行为回到修改前。

## 5. 边界

- 仅改 honor **用户级** shell 启动文件与 `~/.config/shell/env.sh`；未改 `/etc`、未改仓库代码/测试；
- 未使用 `/tmp`；备份、日志、checker 均在 honor home 持久磁盘；
- 原 Qt/npm 变量实际值不变（`env.sh` 内容逐字复制原 `shell-env.sh`）；
- checker 通过 5 场景与幂等性双重校验，无重复/空 PATH 项。
