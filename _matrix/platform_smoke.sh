#!/usr/bin/env bash
# 6 平台矩阵冒烟（lead 基础设施验证）：每平台先跑 1 个代表配置，暴露平台级问题
set -uo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$REPO"
OUT="$REPO/_matrix/results"; mkdir -p "$OUT" "$REPO/_matrix/logs"

smoke() { # host label cc cxx opt arch
  echo "########## $1 / $2 ##########"
  bash _matrix/run_matrix.sh "$@" 2>&1 | tail -2
  echo
}

smoke centos6  smoke-centos6-gcc447-o2-64   gcc   g++     O2 64
smoke ubuntu16 smoke-ubuntu16-gcc54-o2-64   gcc   g++     O2 64
smoke macos    smoke-macos-clang-o2-64      clang clang++ O2 64
echo "########## 冒烟完成 ##########"
