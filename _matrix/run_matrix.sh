#!/usr/bin/env bash
# =============================================================================
# run_matrix.sh —— cxx14-on-cxx98 跨平台矩阵执行器（lead 维护，供团队任务使用）
#
# 用法：
#   ./run_matrix.sh <host> <label> <cc> <cxx> <opt> <arch> [额外 cmake 参数...]
#     host   : ssh 别名（localhost/ubuntu22/ubuntu16/centos6/macos/win11）
#     label  : 结果标签（同时作为远端工作目录名）
#     cc/cxx : 编译器（gcc/g++、clang/clang++ 等）
#     opt    : Debug | RelWithDebInfo | Release | O0 | O1 | O2 | O3
#     arch   : 64 | 32            （32 → -m32）
#
# 兼容性：
#   * 源码以 `git archive HEAD` 快照传输（只含 tracked 文件，不受并行 worktree 影响）
#   * 远端 CMake 版本自适配：< 3.13 用「源码目录 + make」老写法（2.8.12/3.5 可用），
#     >= 3.13 用 `cmake -S/-B` + `cmake --build` + `ctest --test-dir`
#   * 非 git 工作树的 workspace_guard 显式 N/A（源码分发语义）
#   * ssh：CXX14_SSH_CONFIG 可指定 `-F` 配置（如 /dev/null，绕开受限
#     ssh_config 权限问题）；CXX14_SSH_OPTS 追加其它选项（默认 BatchMode+10s 超时）
#
# 结果落盘：_matrix/results/<label>.txt（单行：RESULT label rc=... warns=... 汇总）
# 日志：远端 <DST>/{cfg,build,ctest}.log
# =============================================================================
set -uo pipefail

HOST="${1:?host}"; LABEL="${2:?label}"; CC="${3:?cc}"; CXX="${4:?cxx}"
OPT="${5:?opt}"; ARCH="${6:?arch}"; shift 6 || true
EXTRA="$*"

REPO="${CXX14_REPO:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)}"
OUT="$REPO/_matrix/results"
mkdir -p "$OUT"

REMOTE_BASE="${CXX14_REMOTE_BASE:-~/cxx14-matrix}"
DST="$REMOTE_BASE/$LABEL"
# ssh 调用：沙箱/受限环境可通过 CXX14_SSH_CONFIG 指定 `-F` 配置（如 /dev/null
# 绕过系统 ssh_config 权限问题），CXX14_SSH_OPTS 可追加其它 ssh 选项。
SSH_CONFIG="${CXX14_SSH_CONFIG:-}"
SSH_OPTS="${CXX14_SSH_OPTS:--o BatchMode=yes -o ConnectTimeout=10}"
if [ -n "$SSH_CONFIG" ]; then
  SSH="ssh -F ${SSH_CONFIG} ${SSH_OPTS}"
else
  SSH="ssh ${SSH_OPTS}"
fi

# ---- 优化等级 / 架构 ----
case "$OPT" in
  Debug)          OPTFLAGS="-O0 -g" ;;
  RelWithDebInfo) OPTFLAGS="-O2 -g" ;;
  Release)        OPTFLAGS="-O3" ;;
  O0)             OPTFLAGS="-O0" ;;
  O1)             OPTFLAGS="-O1" ;;
  O2)             OPTFLAGS="-O2" ;;
  O3)             OPTFLAGS="-O3" ;;
  *) echo "未知 opt: $OPT" >&2; exit 2 ;;
esac
case "$ARCH" in
  64) ARCHFLAGS="" ;;
  32) ARCHFLAGS="-m32" ;;
  *)  echo "未知 arch: $ARCH" >&2; exit 2 ;;
esac
CXXFLAGS="$OPTFLAGS $ARCHFLAGS"

echo "[matrix] $LABEL: host=$HOST cc=$CC opt=$OPT arch=$ARCH"

# ---- 远端 CMake 版本（决定 configure 写法） ----
CM_VER=$($SSH "$HOST" "cmake --version 2>/dev/null | head -1 | sed -E 's/.* ([0-9]+\\.[0-9]+).*/\\1/'" 2>/dev/null | tr -d "\r")
[ -z "$CM_VER" ] && CM_VER=0.0
OLD_CMAKE=0
if [ "${CM_VER%%.*}" -lt 3 ] 2>/dev/null; then OLD_CMAKE=1; fi
if [ "${CM_VER%%.*}" -eq 3 ]; then
  minor="${CM_VER#*.}"; [ "$minor" -lt 13 ] 2>/dev/null && OLD_CMAKE=1
fi

# ---- 传输快照 ----
$SSH "$HOST" "rm -rf $DST && mkdir -p $DST" 2>/dev/null || true
if ! git -C "$REPO" archive --format=tar HEAD | $SSH "$HOST" "tar -xf - -C $DST"; then
  echo "[matrix] $LABEL: 快照传输 FAIL" | tee "$OUT/$LABEL.txt"; exit 1
fi

# ---- 远端构建命令 ----
if [ "$OLD_CMAKE" = "1" ]; then
  REMOTE_CMD="cd $DST && rm -rf build && mkdir build && cd build && \
    cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER='$CC' -DCMAKE_CXX_COMPILER='$CXX' \
      -DCMAKE_CXX_FLAGS='$CXXFLAGS' -DCXX14_ENABLE_INFRA_TESTS=ON $EXTRA .. > ../cfg.log 2>&1 && \
    make -j2 > ../build.log 2>&1 && \
    ctest -j2 > ../ctest.log 2>&1; rc=\$?"
else
  REMOTE_CMD="cd $DST && rm -rf build && \
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER='$CC' -DCMAKE_CXX_COMPILER='$CXX' \
      -DCMAKE_CXX_FLAGS='$CXXFLAGS' -DCXX14_ENABLE_INFRA_TESTS=ON $EXTRA > cfg.log 2>&1 && \
    cmake --build build -j2 > build.log 2>&1 && \
    ctest --test-dir build -j2 > ctest.log 2>&1; rc=\$?"
fi

$SSH "$HOST" "$REMOTE_CMD; \
  summary=\$(grep -E 'tests passed|tests failed' $DST/ctest.log 2>/dev/null | tail -1); \
  failed=\$(grep -cE '^[[:space:]]*[0-9]+ - ' $DST/ctest.log 2>/dev/null || true); \
  warns=\$(grep -c 'warning:' $DST/build.log 2>/dev/null || true); \
  cfgerr=\$(grep -cE 'CMake Error|error:' $DST/cfg.log 2>/dev/null || true); \
  echo \"RESULT $LABEL rc=\$rc cmake=$CM_VER old=$OLD_CMAKE failed=\$failed warns=\$warns cfgerr=\$cfgerr \$summary\"" 2>&1 | tail -2 | tee "$OUT/$LABEL.txt"
