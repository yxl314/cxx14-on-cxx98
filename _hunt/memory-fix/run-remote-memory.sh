#!/bin/bash
# run-remote-memory.sh —— POSIX 远端跑 memory/smart_ptr 测试（M-memory 修复矩阵）。
set -u
WT=/home/wpx/桌面/tmp/main-project/_wt/fix-version-memory
OUT="$WT/_hunt/memory-fix/results"; mkdir -p "$OUT"
HOST="${1:?host}"; LABEL="${2:?label}"; CC="${3:-}"; CXX="${4:-}"
SSH="ssh -F $HOME/.ssh/config -o BatchMode=yes -o ConnectTimeout=15 -o ServerAliveInterval=20"
DST="cxx14-hunt/$LABEL"
echo "[remote] $LABEL host=$HOST cc=${CC:-default} cxx=${CXX:-default}"
rsync -a --delete --exclude .git --exclude 'build*' --exclude '_hunt' --exclude '*.o' \
      -e "$SSH" "$WT/" "$HOST:$DST/" || { echo "RESULT $LABEL rsync=FAIL"; exit 1; }
scp -q -F "$HOME/.ssh/config" "$WT/_hunt/memory-fix/remote-build-memory.sh" "$HOST:$DST/remote-build.sh" || exit 1
$SSH "$HOST" "cd $DST && chmod +x remote-build.sh && ./remote-build.sh '$CC' '$CXX' '$LABEL'" 2>&1 | tail -3 | tee "$OUT/$LABEL.txt"
