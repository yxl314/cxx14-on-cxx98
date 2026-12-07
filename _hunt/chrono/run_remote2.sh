#!/bin/bash
# =============================================================================
# run_remote2.sh <host> <label> <cc> <cxx> [arch]
# 跨平台 chrono 狩猎执行器 v2：rsync 工作树 + 远端 bash 脚本文件（避免长命令
# ssh 引号问题）。结果写 _hunt/chrono/results/<label>.txt。
# =============================================================================
set -uo pipefail
HOST="${1:?host}"; LABEL="${2:?label}"; CC="${3:?cc}"; CXX="${4:?cxx}"; ARCH="${5:-64}"
WT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
OUT="$WT/_hunt/chrono/results"; mkdir -p "$OUT"
LOG="$OUT/$LABEL.txt"
REMOTE_DIR="cxx14-chrono-hunt/$LABEL"
SSH="ssh -F $HOME/.ssh/config -o BatchMode=yes -o ConnectTimeout=15 -o ServerAliveInterval=30"
ARCH_FLAG=""; [ "$ARCH" = "32" ] && ARCH_FLAG="-m32"
: > "$LOG"
log() { echo "$@" | tee -a "$LOG"; }

log "=== $LABEL host=$HOST cc=$CC cxx=$CXX arch=$ARCH ($(date -Is)) ==="
$SSH "$HOST" "mkdir -p ~/$REMOTE_DIR" >/dev/null 2>&1
rsync -a --delete -e "ssh -F /home/wpx/.ssh/config -o BatchMode=yes -o ConnectTimeout=15" \
  --exclude .git --exclude 'build*' --exclude '_hunt/chrono/bin' \
  --exclude '_hunt/chrono/results' --exclude '*.o' --exclude '*.a' \
  "$WT/" "$HOST:~/$REMOTE_DIR/" >/dev/null 2>&1
rc=$?; log "RSYNC_RC=$rc"; [ $rc -eq 0 ] || exit 1

timeout 1500 $SSH "$HOST" "cd ~/$REMOTE_DIR && bash _hunt/chrono/remote_chrono.sh '$CC' '$CXX' '$ARCH_FLAG' '$LABEL'" 2>&1 \
  | grep -vE "WARNING|post-quantum|store now|upgraded|hostfile_replace|update_known_hosts|Read-only file system" \
  | tee -a "$LOG"
log "=== $LABEL end ($(date -Is)) ==="
