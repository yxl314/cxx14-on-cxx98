#!/usr/bin/env bash
# install.sh —— 把 cxx_tools 包装脚本安装到共享 bin 目录。
#
# 用法：bash scripts/tools/install.sh [目标目录]
#   默认目标目录：$CXX14_WORK/bin（$CXX14_WORK 缺省为 ~/桌面/cxx14-work）
# 安装内容：cxx-ci / cxx-audit / cxx-standardize / cxx-tools（复制，非软链接，
#           worktree 删除后仍可用；更新包装脚本后重新执行本脚本）。
set -eu
script_dir="$(cd "$(dirname "$0")" && pwd)"
target="${1:-${CXX14_WORK:-$HOME/桌面/cxx14-work}/bin}"
mkdir -p "$target"
for name in cxx-ci cxx-audit cxx-standardize cxx-tools; do
  cp "$script_dir/$name" "$target/$name"
  chmod 755 "$target/$name"
done
echo "已安装到 $target："
ls -l "$target"/cxx-*
