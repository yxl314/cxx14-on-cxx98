#!/bin/bash
# run-remote.sh —— 5 个 POSIX 平台跑 concurrency 测试（M-concurrency 狩猎）。
# 用法：./run-remote.sh <ssh-host> <label> <cc> <cxx>
set -u
WT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="$WT/_hunt/concurrency/results"; mkdir -p "$OUT"
HOST="${1:?host}"; LABEL="${2:?label}"; CC="${3:-}"; CXX="${4:-}"
SSH="ssh -F $HOME/.ssh/config -o BatchMode=yes -o ConnectTimeout=15 -o ServerAliveInterval=20"
DST="cxx14-hunt/$LABEL"
echo "[remote] $LABEL host=$HOST cc=${CC:-default} cxx=${CXX:-default}"
rsync -a --delete --exclude .git --exclude 'build*' --exclude '_hunt' --exclude '*.o' \
      -e "$SSH" "$WT/" "$HOST:$DST/" || { echo "RESULT $LABEL rsync=FAIL"; exit 1; }
scp -q -F "$HOME/.ssh/config" "$WT/_hunt/concurrency/remote-build.sh" "$HOST:$DST/remote-build.sh" || exit 1
$SSH "$HOST" "cd $DST && chmod +x remote-build.sh && ./remote-build.sh '$CC' '$CXX' '$LABEL'" 2>&1 | tail -3 | tee "$OUT/$LABEL.txt"
