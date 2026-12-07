#!/bin/bash
# =============================================================================
# ubuntu22_all.sh —— ubuntu22 全矩阵（16 配置）带 ssh 重试
#
#   gcc 11.4 / clang 14 × {Debug,O1,O2,O3} × {64,32}
#
# 背景：ubuntu22 被并行矩阵占满，sshd 经常 banner timeout（TCP 可连、认证后卡住）；
# 每个配置整体重试（含快照传输），失败原因写入日志。
#
# 用法（在冻结快照仓库根执行）：
#   PATH="$PWD/_matrix/bin:$PATH" CXX14_REPO="$PWD" bash _matrix/ubuntu22_all.sh
# =============================================================================
set -u

REPO="${CXX14_REPO:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)}"
LOG="$REPO/_matrix/logs/ubuntu22-all.log"
mkdir -p "$REPO/_matrix/logs" "$REPO/_matrix/results"
SSH_HELPER="$REPO/_matrix/bin/ssh"
[ -x "$SSH_HELPER" ] || { echo "缺少 $SSH_HELPER"; exit 1; }

log() { echo "[$(date +%H:%M:%S)] $*" | tee -a "$LOG"; }

probe() {
  local i
  for i in 1 2 3 4 5 6 7 8 9 10; do
    if timeout 60 "$SSH_HELPER" -o ConnectTimeout=20 ubuntu22 'echo OK' 2>/dev/null | grep -q OK; then
      return 0
    fi
    sleep 20
  done
  return 1
}

CONFIGS=()
for cc in gcc clang; do
  for opt in Debug O1 O2 O3; do
    for arch in 64 32; do
      CONFIGS+=("$cc $opt $arch")
    done
  done
done

FAILED=()
for cfg in "${CONFIGS[@]}"; do
  set -- $cfg
  cc="$1"; opt="$2"; arch="$3"
  if [ "$cc" = "gcc" ]; then CC=gcc; CXX=g++; else CC=clang; CXX=clang++; fi
  label="ubuntu22-$cc-$opt-$arch"
  log "=== $label 开始"

  done_ok=0
  for attempt in 1 2 3 4 5 6; do
    log "  attempt $attempt: probe ssh"
    if ! probe; then
      log "  attempt $attempt: ssh 不可达，退避 30s"
      sleep 30
      continue
    fi
    rm -f "$REPO/_matrix/results/$label.txt"
    if PATH="$REPO/_matrix/bin:$PATH" timeout 3000 bash "$REPO/_matrix/run_matrix.sh" \
         ubuntu22 "$label" "$CC" "$CXX" "$opt" "$arch" >>"$LOG" 2>&1; then
      if grep -q "RESULT" "$REPO/_matrix/results/$label.txt" 2>/dev/null; then
        log "  attempt $attempt: RESULT=$(cat "$REPO/_matrix/results/$label.txt")"
        done_ok=1
        break
      fi
    fi
    log "  attempt $attempt: 失败（见 $LOG），退避 30s"
    sleep 30
  done

  if [ "$done_ok" != 1 ]; then
    FAILED+=("$label")
    log "=== $label 重试耗尽，记 FAILED"
  fi
done

log "=== 矩阵结束；FAILED=${FAILED[*]:-无}"
